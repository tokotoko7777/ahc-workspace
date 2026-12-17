#pragma GCC optimize("O3")
#include "recourse_observer.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <functional>
#include <map>
#include <numeric>
#include <ostream>
#include <set>
#include <sstream>
#include <tuple>

namespace ahc045_probe {
namespace {
std::optional<Seam> saved;
bool capture_error=false;
using Mask=unsigned;
constexpr int KMax=8;
constexpr int LMax=15;
constexpr int QMax=400;
constexpr int NMax=800;

int pop(Mask g) {return std::popcount(g);}
bool has(Mask g,int i) {return (g>>i)&1u;}
bool part_of(Mask g,Mask s) {return (g&s)==g;}

bool valid_box(const PublicBox& b){
    return 0<=b.lx&&b.lx<=b.rx&&b.rx<=10000&&0<=b.ly&&b.ly<=b.ry&&b.ry<=10000;
}
int floor_distance(int dx,int dy) {
    const auto square=std::int64_t{dx}*dx+std::int64_t{dy}*dy;
    int lo=0,hi=20001;
    while(hi-lo>1){
        const int mid=(lo+hi)/2;
        (std::int64_t{mid}*mid<=square?lo:hi)=mid;
    }
    return lo;
}
int lower(const PublicBox& a,const PublicBox& b) {
    return floor_distance(std::max({0,a.lx-b.rx,b.lx-a.rx}),
                          std::max({0,a.ly-b.ry,b.ly-a.ry}));
}
int upper(const PublicBox& a,const PublicBox& b) {
    return floor_distance(std::max(a.rx-b.lx,b.rx-a.lx),
                          std::max(a.ry-b.ly,b.ry-a.ly));
}
using Point=std::pair<int,int>;
Point center(const PublicBox& b){return {(b.lx+b.rx)/2,(b.ly+b.ry)/2};}
std::int64_t d2(Point a,Point b){
    const std::int64_t x=a.first-b.first,y=a.second-b.second;
    return x*x+y*y;
}
// Same 14-bit order as the pinned stock's hilbert_order_2d (own repository library).
std::uint64_t spatial_order(unsigned x,unsigned y){
    constexpr unsigned side_mask=(1u<<14)-1;
    std::uint64_t z=0;
    for(unsigned s=1u<<13;s;s>>=1){
        const unsigned a=(x&s)!=0,b=(y&s)!=0;
        z+=std::uint64_t{s}*s*((3u*a)^b);
        if(!b){
            if(a){x=side_mask-x;y=side_mask-y;}
            std::swap(x,y);
        }
    }
    return z;
}
bool ordered_unique(const std::vector<int>& g){
    return std::adjacent_find(g.begin(),g.end(),std::greater_equal<int>{})==g.end();
}
bool is_valid_tree(const Edges& e,const std::vector<int>& q){
    if(q.empty()||q.size()>LMax||e.size()+1!=q.size())return false;
    std::array<int,LMax> p{};
    std::iota(p.begin(),p.end(),0);
    auto root=[&](int i){while(i!=p[i])i=p[i];return i;};
    for(auto [a,b]:e){
        auto x=std::lower_bound(q.begin(),q.end(),a),y=std::lower_bound(q.begin(),q.end(),b);
        if(x==q.end()||y==q.end()||*x!=a||*y!=b)return false;
        const int u=root(static_cast<int>(x-q.begin())),v=root(static_cast<int>(y-q.begin()));
        if(u==v)return false;
        p[u]=v;
    }
    return true;
}
struct LocalReply { Mask touched; Edges projected; }; // endpoints local, outside edges omitted
using Part=std::array<Mask,2>;
using SmallPending=std::vector<Mask>;
int union_count(const SmallPending& a,const SmallPending& b){
    int r=static_cast<int>(a.size());
    for(Mask g:b) if(std::find(a.begin(),a.end(),g)==a.end())++r;
    return r;
}
template<class Predicate>
SmallPending pending_for(Part p,Predicate cover){
    SmallPending out;
    for(Mask g:p) if(!cover(g))out.push_back(g);
    return out;
}
bool same_partition(Part a,Part b) {
    return a==b||(a[0]==b[1]&&a[1]==b[0]);
}
} // namespace

void store(Seam&& s) noexcept {
    try {
        if(saved||capture_error){capture_failed();return;}
        saved.emplace(std::move(s));
    } catch (...) {capture_failed();}
}
void capture_failed() noexcept {capture_error=true;saved.reset();}
bool failed() noexcept {return capture_error;}
std::optional<Seam> take() noexcept {
    std::optional<Seam> s;
    s.swap(saved);
    return s;
}
void emit_error(std::ostream& sink,const char* error) noexcept {
    try {sink<<"AHC045OBS {\"version\":1,\"status\":\""<<error<<"\"}\n";} catch (...) {}
}

Analysis analyze(const Seam& s,std::span<const PublicBox> boxes,std::span<const PastReply> tape){
    Analysis a;
    a.Q=s.Q;a.u=s.used;a.missing=s.missing;
    const int m=static_cast<int>(s.groups.size());
    if(s.n<1||s.n>NMax||m<1||m>s.n||s.L<3||s.L>LMax||s.L>s.n||
       s.Q<0||s.Q>QMax||s.used<0||s.used>s.Q||s.missing<0||s.missing>m||
       boxes.size()!=static_cast<std::size_t>(s.n)||s.quotas.size()!=s.groups.size()||
       s.known_edges.size()!=s.groups.size()||tape.size()!=s.tape_prefix||
       tape.size()>static_cast<std::size_t>(s.used)||
       !std::all_of(boxes.begin(),boxes.end(),valid_box))return a;
    std::vector<int> owner(s.n,-1);
    std::vector<Point> centers(m);
    std::vector<unsigned char> is_missing(m,0);
    std::vector<std::pair<std::uint64_t,int>> order;
    int missing=0;
    for(int h=0;h<m;++h){
        const auto& g=s.groups[h];
        const int k=static_cast<int>(g.size());
        if(!k||k!=s.quotas[h]||!ordered_unique(g)||
           (s.known_edges[h]!=0&&s.known_edges[h]!=k-1))return a;
        int x=0,y=0;
        for(int v:g){
            if(v<0||v>=s.n||owner[v]!=-1)return a;
            owner[v]=h;
            auto [cx,cy]=center(boxes[v]); x+=cx;y+=cy;
        }
        centers[h]={x/k,y/k};
        const bool exact_needed=3<=k&&k<=s.L;
        is_missing[h]=exact_needed&&s.known_edges[h]==0;
        missing+=is_missing[h];
        if(k<=s.L&&k<KMax)
            order.emplace_back(spatial_order(centers[h].first,centers[h].second),h);
    }
    if(std::find(owner.begin(),owner.end(),-1)!=owner.end())return a;
    a.recomputed_missing=missing;
    a.global_slack=s.Q-s.used-missing;
    if(missing!=s.missing||a.global_slack<0){
        a.status="global_reserve_mismatch";
        return a;
    }

    // Validate actual prior responses structurally. No hidden coordinates or scoring data.
    std::map<std::vector<int>,Edges> old_replies;
    int last_serial=0;
    for(const PastReply& r:tape){
        auto q=r.cities;auto tree=r.tree;
        std::sort(q.begin(),q.end());
        if(r.serial<=last_serial||r.serial>s.used||q.size()<3||
           q.size()>static_cast<std::size_t>(s.L)||!ordered_unique(q)||q.front()<0||q.back()>=s.n||
           !is_valid_tree(tree,q)){
            a.status="invalid_prior_tape";
            return a;
        }
        last_serial=r.serial;
        for(auto& [x,y]:tree)if(x>y)std::swap(x,y);
        std::sort(tree.begin(),tree.end());
        auto [it,fresh]=old_replies.emplace(q,tree);
        if(!fresh&&it->second!=tree){
            a.status="inconsistent_prior_tape";
            return a;
        }
    }
    std::sort(order.begin(),order.end());
    // One fixed *pair* for this diagnostic. No substitute after observing its history.
    std::optional<std::tuple<std::int64_t,int,int>> best;
    for(std::size_t i=0;i<order.size();++i)
        for(std::size_t j=i+1;j<order.size()&&j<=i+4;++j){
            int x=order[i].second,y=order[j].second;
            if(x>y)std::swap(x,y);
            if(s.quotas[x]+s.quotas[y]>KMax||!(is_missing[x]||is_missing[y]))continue;
            ++a.shape_pairs;
            auto key=std::tuple{d2(centers[x],centers[y]),x,y};
            if(!best||key<*best)best=key;
        }
    if(!best){a.status="no_fixed_pair";return a;}
    const auto [gap,A,B]=*best;
    (void)gap;
    a.group_a=A;a.group_b=B;
    a.b=is_missing[A]+is_missing[B];a.rout=missing-a.b;
    a.old_slot_guard=(a.b>0&&s.used+a.rout+a.b<=s.Q);
    a.q0_group=is_missing[A]?A:B;
    a.q0_size=s.quotas[a.q0_group];
    a.local_cities=s.groups[A];
    a.local_cities.insert(a.local_cities.end(),s.groups[B].begin(),s.groups[B].end());
    std::sort(a.local_cities.begin(),a.local_cities.end());
    const int n=static_cast<int>(a.local_cities.size());
    const Mask all=(1u<<n)-1;
    a.n_block=n;
    std::vector<int> local(s.n,-1);
    for(int i=0;i<n;++i)local[a.local_cities[i]]=i;
    auto project=[&](const std::vector<int>& g){
        Mask x=0;
        for(int v:g)if(local[v]!=-1)x|=1u<<local[v];
        return x;
    };
    const Part old{project(s.groups[A]),project(s.groups[B])};
    a.q0=project(s.groups[a.q0_group]);
    if(!a.old_slot_guard||pop(a.q0)!=a.q0_size){a.status="old_slot_invalid";return a;}

    std::set<Mask> asked_inside;
    std::vector<LocalReply> visible;
    for(const PastReply& r:tape){
        const Mask q=project(r.cities);
        if(!q)continue;
        if(pop(q)==static_cast<int>(r.cities.size())) {
            ++a.internal_events;asked_inside.insert(q);
        } else {
            ++a.crossing_events;
        }
        LocalReply here{q,{}};
        for(auto [x,y]:r.tree)
            if(local[x]!=-1&&local[y]!=-1)here.projected.emplace_back(local[x],local[y]);
        visible.push_back(std::move(here));
    }
    a.internal_distinct=static_cast<int>(asked_inside.size());
    a.history=a.crossing_events>0?"open":
        a.internal_distinct==0?"untouched":a.internal_distinct<=2?"closed_bounded":"closed_exceeds_two";
    a.closed_supported=a.crossing_events==0&&a.internal_distinct<=2;
    std::array<unsigned char,1<<KMax> proven{};
    for(Mask g=1;g<=all;++g){
        const int k=pop(g);
        if(k<=2){proven[g]=true;continue;}
        for(const auto& r:visible)if(part_of(g,r.touched)){
            int count=0;
            for(auto [x,y]:r.projected)count+=has(g,x)&&has(g,y);
            // Induced edges of one real tree form a forest. |G|-1 proves connectivity.
            if(count==k-1){proven[g]=true;break;}
        }
    }
    const auto historical_old_match=[&](int h,Mask g){
        return pop(g)<=2||(bool(proven[g])==(s.known_edges[h]>0));
    };
    a.current_proof_flags_ok=historical_old_match(A,old[0])&&historical_old_match(B,old[1]);
    if(!a.current_proof_flags_ok||asked_inside.contains(a.q0)){
        a.status="old_evidence_mismatch";
        return a;
    }

    std::array<std::array<int,KMax>,KMax> lo{},hi{};
    std::array<Point,KMax> local_centers{};
    for(int i=0;i<n;++i){
        local_centers[i]=center(boxes[a.local_cities[i]]);
        for(int j=0;j<i;++j){
            lo[i][j]=lo[j][i]=lower(boxes[a.local_cities[i]],boxes[a.local_cities[j]]);
            hi[i][j]=hi[j][i]=upper(boxes[a.local_cities[i]],boxes[a.local_cities[j]]);
        }
    }
    std::array<int,1<<KMax> bott{};
    for(Mask g=1;g<=all;++g){
        std::array<int,KMax> key{};
        key.fill(20001);
        key[std::countr_zero(g)]=0;
        Mask used=0;
        for(int left=pop(g);left>0;--left){
            int t=-1;
            for(int j=0;j<n;++j)if(has(g&~used,j)&&(t<0||key[j]<key[t]))t=j;
            if(t<0){a.status="subset_work_error";return a;}
            used|=1u<<t;
            bott[g]=std::max(bott[g],key[t]);
            for(int j=0;j<n;++j)if(has(g&~used,j))key[j]=std::min(key[j],hi[t][j]);
        }
    }
    auto guaranteed=[&](Mask g,Mask q){
        if(proven[g])return true;
        if(!part_of(g,q))return false;
        if(g==q)return true;
        for(int x=0;x<n;++x)if(has(g,x))
            for(int y=0;y<n;++y)if(has(q&~g,y)&&lo[x][y]<=bott[g])
                return false;
        return true;
    };
    auto optimistic=[&](Mask g,Mask q){return proven[g]||part_of(g,q);};
    auto old_guard=[&](Mask q){return 1+static_cast<int>(pending_for(old,[&](Mask g){
        return guaranteed(g,q);
    }).size())<=a.b;};
    a.old_q0_guard=old_guard(a.q0);
    if(!a.old_q0_guard){a.status="old_direct_guard_failed";return a;}

    std::vector<Part> alternatives;
    for(Mask x=1;x<all;++x)if(pop(x)==s.quotas[A]){
        const Mask y=all^x;
        if(s.quotas[A]==s.quotas[B]&&x>y)continue; // pure same-size relabel isn't a change
        if(!same_partition({x,y},old))alternatives.push_back({x,y});
    }
    a.alt_partitions=static_cast<int>(alternatives.size());

    struct Option {Mask q; int lo_count=0,sure_count=0,kind=0; std::int64_t diameter=0;};
    auto audit_mask=[&](Mask q)->Option{
        Option out;out.q=q;
        const auto miss_optimistic=[&](Mask g){return optimistic(g,q);};
        const auto miss_guarantee=[&](Mask g){return guaranteed(g,q);};
        const auto lower_old=pending_for(old,miss_optimistic);
        const auto upper_old=pending_for(old,miss_guarantee);
        for(Part p:alternatives){
            // These are sets of GROUP masks, not a union of their city bits.
            const int lo_need=1+union_count(lower_old,pending_for(p,miss_optimistic));
            const int hi_need=1+union_count(upper_old,pending_for(p,miss_guarantee));
            out.lo_count+=lo_need<=a.b;
            out.sure_count+=hi_need<=a.b;
        }
        out.kind=(q==old[0]&&is_missing[A])||(q==old[1]&&is_missing[B])?0:1;
        for(int x=0;x<n;++x)if(has(q,x))
            for(int y=0;y<x;++y)if(has(q,y))
                out.diameter=std::max(out.diameter,d2(local_centers[x],local_centers[y]));
        return out;
    };
    const Option old_first=audit_mask(a.q0);
    a.old_query_necessary_pairs=old_first.lo_count;
    a.old_query_guaranteed_pairs=old_first.sure_count;
    std::vector<Option> eligible;
    for(Mask q=1;q<=all;++q){
        if(pop(q)!=a.q0_size||q==a.q0)continue;
        ++a.same_size_alternatives;
        if(asked_inside.contains(q)){++a.already_asked_alternatives;continue;}
        ++a.unasked_alternatives;
        if(!old_guard(q))continue;
        ++a.old_guard_alternatives;
        Option t=audit_mask(q);
        if(t.sure_count>t.lo_count){a.status="bound_order_error";return a;}
        a.needed_possible_pairs_raw+=t.lo_count;
        eligible.push_back(t);
    }
    std::sort(eligible.begin(),eligible.end(),[](const auto& x,const auto& y){
        return std::tie(x.kind,x.diameter,x.q)<std::tie(y.kind,y.diameter,y.q);
    });
    if(eligible.size()>7)eligible.resize(7);
    a.guarded_distinct_top8=static_cast<int>(eligible.size());
    a.guarded_candidates_top8=1+a.guarded_distinct_top8; // plus the stock first direct set
    for(const Option& q:eligible){
        a.needed_possible_pairs_top8+=q.lo_count;
        a.guaranteed_pairs_top8+=q.sure_count;
        if(a.closed_supported){
            a.eligible_distinct_necessary_pairs+=q.lo_count;
            a.eligible_distinct_guaranteed_pairs+=q.sure_count;
            a.eligible_distinct_candidate_sets+=q.lo_count>0;
        }
    }
    a.status="ok_observation_only";
    return a;
}

void emit(const Analysis& a,std::ostream& sink){
    std::ostringstream z;
    z<<"AHC045OBS {\"version\":1,\"status\":\""<<a.status<<"\",\"history\":\""<<a.history<<'"';
    auto f=[&](const char* name,auto value){z<<",\""<<name<<"\":"<<value;};
    f("Q",a.Q);f("u",a.u);f("missing",a.missing);f("recomputed_missing",a.recomputed_missing);
    f("global_slack",a.global_slack);f("shape_pairs",a.shape_pairs);f("group_a",a.group_a);f("group_b",a.group_b);
    f("n_block",a.n_block);f("b",a.b);f("rout",a.rout);f("q0_group",a.q0_group);f("q0_size",a.q0_size);f("q0_mask",a.q0);
    f("internal_events",a.internal_events);f("internal_distinct",a.internal_distinct);f("crossing_events",a.crossing_events);
    f("closed_supported",a.closed_supported);f("current_proof_flags_ok",a.current_proof_flags_ok);
    f("old_slot_guard",a.old_slot_guard);f("old_q0_guard",a.old_q0_guard);f("alt_partitions",a.alt_partitions);
    f("same_size_alternatives",a.same_size_alternatives);f("already_asked_alternatives",a.already_asked_alternatives);
    f("unasked_alternatives",a.unasked_alternatives);f("old_guard_alternatives",a.old_guard_alternatives);
    f("guarded_candidates_top8",a.guarded_candidates_top8);f("guarded_distinct_top8",a.guarded_distinct_top8);
    f("needed_possible_pairs_raw",a.needed_possible_pairs_raw);f("needed_possible_pairs_top8",a.needed_possible_pairs_top8);
    f("guaranteed_pairs_top8",a.guaranteed_pairs_top8);f("eligible_distinct_necessary_pairs",a.eligible_distinct_necessary_pairs);
    f("eligible_distinct_guaranteed_pairs",a.eligible_distinct_guaranteed_pairs);
    f("eligible_distinct_candidate_sets",a.eligible_distinct_candidate_sets);
    f("old_query_necessary_pairs",a.old_query_necessary_pairs);f("old_query_guaranteed_pairs",a.old_query_guaranteed_pairs);
    z<<",\"local_cities\":[";
    for(std::size_t i=0;i<a.local_cities.size();++i){if(i)z<<',';z<<a.local_cities[i];}
    z<<"]}\n";
    sink<<z.str();
}
}
