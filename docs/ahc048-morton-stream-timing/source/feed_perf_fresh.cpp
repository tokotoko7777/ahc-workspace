#pragma GCC optimize("O3")
// Separate synthetic-only timing TU. Not the solver, generic header or fixed QA.
#include <bits/stdc++.h>
#include <time.h>
#include "pinned/unchanged-morton-nearest-3d.hpp"
#include "morton-feed-probe.hpp"
using C64=ahc::MortonNearest3D<5,32,ahc::Morton3DChecked64>;
using W128=ahc::MortonNearest3D<5,32,ahc::Morton3DFullInt32>;
#include "pinned/q16-prelude.inc"
#include "pinned/unchanged-v-and-sampling.inc"

namespace feed_perf {
using namespace bench;
namespace p=ahc_feed_probe;
using Mode=p::MortonFeedMode;
using Bounds=p::MortonFeedBounds;
using Index=p::MortonNearest3D<5,32,p::Morton3DChecked64>;
using Status=p::Morton3DStatus;
using Event=p::MortonFeedEvent;
using Visit=p::MortonFeedVisit;
using V=New<C64,true,true>; // unchanged materialized native path and old query wrapper
constexpr auto MMode=Mode::materialized_vector_shadow;
constexpr auto SMode=Mode::separate_tmp_shadow;
constexpr auto FMode=Mode::fused_tmp_shadow;

std::size_t approved_synthetic_tube_count(std::string_view f) {
    const auto off=f.find_last_of('/');
    const auto file=off==f.npos?f:f.substr(off+1);
    if(file=="q16-k15-cloud.m3t") return 15;
    if(file=="q16-k17-corners.m3t") return 17;
    if(file=="q16-k20-cloud.m3t" || file=="q16-k20-slim.m3t" ||
       file=="q16-k20-hot.m3t" || file=="q16-k20-same.m3t") return 20;
    throw std::runtime_error("input outside frozen six-tape scope");
}

Bounds certify_pure(const Tape& t) {
    require(!t.tube.empty(),"q16 pure bounds require a tube");
    Bounds b{t.tube.front(),t.tube.front()};
    for(const P& z:t.tube) for(int ax=0;ax<3;++ax) {
        require(0<=z[ax]&&z[ax]<=100000,"tube outside q16 domain");
        b.lo[ax]=std::min(b.lo[ax],z[ax]);
        b.hi[ax]=std::max(b.hi[ax],z[ax]);
    }
    b.lo=scale(b.lo);b.hi=scale(b.hi);
    return b;
}

// This enumerator keeps V's make_recipe, pack rank and exact loop order.
// It merely passes the same value to the internal sink, without creating
// a second external vector. The probe charges generation in the sink.
template<class Sink>
bool emit_native_order(const std::vector<P>& tube,Sink& offer) {
    const int n=static_cast<int>(tube.size());
    require(1<=n&&n<=20,"native producer palette");
    auto add=[&](std::initializer_list<std::pair<int,int>> wh) {
        const auto r=make_recipe(tube,wh);
        return offer(Index::Entry{r.p,pack_rank(r)});
    };
    for(int i=0;i<n;++i) if(!add({{i,Q}})) return false;
    for(int i=0;i<n;++i) for(int j=i+1;j<n;++j) for(int a=1;a<Q;++a)
        if(!add({{i,a},{j,Q-a}})) return false;
    for(int i=0;i<n;++i) for(int j=i+1;j<n;++j) for(int k=j+1;k<n;++k)
        for(int a=1;a+1<Q;++a) for(int b=1;a+b<Q;++b)
            if(!add({{i,a},{j,b},{k,Q-a-b}})) return false;
    return true;
}
struct ProbeLiveStop {
    Clock::time_point cut;
    bool operator()(p::Morton3DProgress) const noexcept {return Clock::now()>=cut;}
};
template<Mode A> struct Feed {
    Clock::time_point cut;
    Index grid;
    explicit Feed(const Tape& t,Clock::time_point limit):cut(limit) {build(t,p::MortonFeedNoAudit{});}
    template<class Trace>
    Feed(const Tape& t,Clock::time_point limit,Trace observer):cut(limit) {build(t,observer);}
    template<class Trace>
    void build(const Tape& t,Trace observer) {
        const auto hull=certify_pure(t); // counted in all three feed build routes
        auto source=[&](auto& sink) {return emit_native_order(t.tube,sink);};
        const p::Morton3DOptions warm{t.warm};
        require(grid.template rebuild_generated<A>(t.points.size(),hull,source,warm,ProbeLiveStop{cut},observer)
                ==Status::ok,"feed build status");
    }
    Wire get(const Query& q) const {
        auto h=grid.nearest(scale(q.raw),ProbeLiveStop{cut});
        require(h.status==Status::ok&&h.hit.has_value(),"feed query status");
        const auto& x=*h.hit;
        const auto r=recover(x.p,x.rank);
        return {r.p,pack_rank(r),x.ordinal,static_cast<U>(x.d2)};
    }
};
using M=Feed<MMode>;
using S=Feed<SMode>;
using F=Feed<FMode>;

void verify_native_points(const Tape& t) {
    const auto test=native_points(t.tube); // V realization, no measurable work here
    require(test.size()==t.points.size(),"native generated point count");
    for(std::size_t i=0;i<test.size();++i)
        require(t.points[i].p==test[i].p && t.points[i].rank==test[i].rank,"native point sequence differs");
    for(std::size_t i=0;i<t.warm.size();++i)
        require(t.warm[i]==i && t.points[i].p==scale(t.tube[i]) &&
                t.points[i].rank==((1U<<30)|(Rank(i)<<25)|(Rank(Q)<<20)),
                "warm identity/order differs");
    const auto b=certify_pure(t);
    P lo=t.points[0].p,hi=lo;
    for(const auto& e:t.points) for(int j=0;j<3;++j) {
        lo[j]=std::min(lo[j],e.p[j]);hi[j]=std::max(hi[j],e.p[j]);
    }
    require(b.lo==lo && b.hi==hi,"pure hull differs from full tape reduction");
}
Id bin_by_division(P point,const Bounds& b) {
    Id morton=0;
    for(int ax=0;ax<3;++ax) {
        const auto d=std::int64_t(b.hi[ax])-std::int64_t(b.lo[ax]);
        std::int64_t step=1;
        while(d/step>=32) step*=2;
        const auto v=(std::int64_t(point[ax])-std::int64_t(b.lo[ax]))/step;
        require(0<=v&&v<32,"oracle bin in scope");
        for(int bit=0;bit<5;++bit)
            if((v/(1<<bit))%2) morton|=1U<<(3*bit+ax);
    }
    return morton;
}
struct OracleLayout {
    std::vector<Id> bins,output;
    explicit OracleLayout(const Tape& t) {
        bins.resize(t.points.size());output.resize(t.points.size());
        std::vector<Id> pos(t.points.size());
        std::iota(pos.begin(),pos.end(),Id{});
        const auto b=certify_pure(t);
        for(Id i=0;i<t.points.size();++i) bins[i]=bin_by_division(t.points[i].p,b);
        std::sort(pos.begin(),pos.end(),[&](Id a,Id b0){return std::pair{bins[a],a}<std::pair{bins[b0],b0};});
        for(Id i=0;i<pos.size();++i) output[pos[i]]=i;
    }
};
struct TraceState {
    const Tape* exact;
    const OracleLayout* layout;
    bool fusion;
    bool invalid=false;
    std::size_t seen=0;
    void record(Event e) noexcept {
        const auto n=exact->points.size(),a=seen++;
        if(a>=4*n) {invalid=true;return;}
        const Id absent=std::numeric_limits<Id>::max();
        Id i=absent;
        Visit phase=Visit::staged;
        if(a<2*n) {
            if(fusion) {i=static_cast<Id>(a/2);phase=(a%2)?Visit::counted:Visit::staged;}
            else if(a<n) {i=static_cast<Id>(a);phase=Visit::staged;}
            else {i=static_cast<Id>(a-n);phase=Visit::counted;}
        } else if(a<3*n) {i=static_cast<Id>(a-2*n);phase=Visit::shadowed;}
        else {i=static_cast<Id>(a-3*n);phase=Visit::scattered;}
        const auto& y=exact->points[i];
        const Id bin=phase==Visit::staged ? absent : layout->bins[i];
        const Id out=phase==Visit::scattered ? layout->output[i] : absent;
        if(e!=Event{phase,i,y.p,y.rank,bin,out}) invalid=true;
    }
};
struct VerifyTrace {
    TraceState* s;
    void operator()(Event e) const noexcept { s->record(e); }
};
void verify_exact(const Tape& t,std::optional<std::array<U,3>> previous) {
    verify_native_points(t);
    const OracleLayout layout(t);
    constexpr auto far=Clock::time_point::max();
    TraceState om{&t,&layout,false},os{&t,&layout,false},of{&t,&layout,true};
    M m(t,far,VerifyTrace{&om});
    S s(t,far,VerifyTrace{&os});
    F f(t,far,VerifyTrace{&of});
    V v(t,far);
    require(!om.invalid&&!os.invalid&&!of.invalid && om.seen==4*t.points.size() &&
            om.seen==os.seen && os.seen==of.seen,"feed full point/slot trace not exact");
    std::vector<Wire> answers;
    answers.reserve(t.queries.size());
    for(const auto& q:t.queries) {
        const auto e=brute(t,q);
        equal_hit(m.get(q),e);equal_hit(s.get(q),e);equal_hit(f.get(q),e);equal_hit(v.get(q),e);
        answers.push_back(e);
    }
    const U first=digest(HS,answers.front()), fwd=oracle_digest(answers,false), rev=oracle_digest(answers,true);
    if(previous) require(*previous==std::array<U,3>{first,fwd,rev},"prior exact digests changed");
    std::cout<<"exact-feed\t"<<t.points.size()<<'\t'<<t.queries.size()<<'\t'<<4<<'\t'
             <<om.seen+os.seen+of.seen<<'\t'<<std::hex<<first<<'\t'<<fwd<<'\t'<<rev<<std::dec<<'\n';
}
template<class Callback>
void execute_one_arm(std::string_view arm,Callback&& cb) {
    if(arm=="M") cb.template operator()<M>();
    else if(arm=="S") cb.template operator()<S>();
    else if(arm=="F") cb.template operator()<F>();
    else if(arm=="V") cb.template operator()<V>();
    else throw std::runtime_error("unsupported feed arm");
}
} // namespace feed_perf

int main(int argc,char** argv) {
    using namespace feed_perf;
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    try {
        require(argc>=3,"usage: verify/build/query frozen-file [parameters]");
        const auto k=approved_synthetic_tube_count(argv[2]);
        const auto t=read_tape(argv[2]);
        require(t.tube.size()==k&&t.queries.size()==1000&&t.warm.size()==k,"not fixed q16 work");
        const std::string_view operation=argv[1];
        if(operation=="verify"&&(argc==3||argc==6)) {
            std::optional<std::array<U,3>> previous;
            if(argc==6) previous=std::array<U,3>{number(argv[3],16),number(argv[4],16),number(argv[5],16)};
            verify_exact(t,previous);
        } else if(operation=="build"&&argc==6) {
            require(number(argv[4],10)==16,"fixed build repetitions");
            execute_one_arm(argv[3],[&]<class A> {build_samples<A>(t,16,number(argv[5],16));});
        } else if(operation=="query"&&argc==7) {
            require(number(argv[4],10)==24,"fixed query repetitions");
            const std::string_view dir=argv[5];
            require(dir=="forward"||dir=="reverse","fixed query direction");
            execute_one_arm(argv[3],[&]<class A> {query_samples<A>(t,24,number(argv[6],16),dir=="reverse");});
        } else {
            throw std::runtime_error("invalid or unsupported command");
        }
        return 0;
    } catch(const q16medium48::Stop& e) {
        std::cerr<<"unchanged V or q16 construction failed: "<<e.why<<'\n';
        return 1;
    } catch(const std::exception& e) {
        std::cerr<<"feed benchmark failed: "<<e.what()<<'\n';
        return 1;
    }
}
