#pragma GCC optimize("O3")
#include "screen_bound.hpp"
#include <deque>
#include <iostream>
#include <numeric>
#include <optional>
#include <tuple>

namespace bt=boundtest;
using bt::ensure;

namespace oracle {
using Pose=std::tuple<int,int,int>;
Pose start_at(const bt::Scene&s,int cell,int dir){return {cell/s.w,cell%s.w,dir};}
int cell_at(const bt::Scene&s,Pose p) {
    const auto [y,x,d]=p;(void)d;return y*s.w+x;
}
Pose walk(const bt::Scene& s,Pose pose,std::string_view code) {
    auto [y,x,d]=pose;
    for(const char c:code){
        if(c=='L')d=d==0?3:d-1;
        else if(c=='R')d=d==3?0:d+1;
        else {
            ensure(c=='F',"ref FRL arguments");
            int a=y,b=x;
            if(d==0)++b;
            else if(d==1)++a;
            else if(d==2)--b;
            else --a;
            if(a<0||b<0||a>=s.h||b>=s.w)continue;
            int u=y*s.w+x,v=a*s.w+b;
            if(u>v)std::swap(u,v);
            if(!s.walls.contains({u,v})){y=a;x=b;}
        }
    }
    return {y,x,d};
}
struct Sensor {
    Pose p;
    int stage,mode,progress;
    std::string buttons;
    auto key() const {return std::tuple{p,stage,mode,progress};}
};
std::string raw_shortest(const bt::Scene&s,const std::vector<int>& order,
                         std::optional<std::string_view> literal) {
    const int end=static_cast<int>(order.size()*2);
    Sensor a{{0,0,0},0,0,0,{}};
    std::deque<Sensor> q{a};
    std::set<decltype(a.key())> seen{a.key()};
    const auto push=[&](Sensor b,char key) {
        if(seen.insert(b.key()).second){b.buttons.push_back(key);q.push_back(std::move(b));}
    };
    while(!q.empty()){
        const auto x=q.front();q.pop_front();
        if(x.stage==end&&x.mode==(literal?2:0))return x.buttons;
        if(x.mode==1){
            ensure(literal.has_value(),"ref recording state");
            auto y=x;
            if(static_cast<std::size_t>(x.progress)==literal->size()) {
                y.mode=2;y.progress=0;push(std::move(y),'M');
            }else{
                const char cmd=(*literal)[static_cast<std::size_t>(y.progress)];
                y.p=walk(s,y.p,std::string_view(&cmd,1));++y.progress;push(std::move(y),cmd);
            }
            continue;
        }
        for(const char cmd:std::string_view("FLR")){
            auto y=x;y.p=walk(s,y.p,std::string_view(&cmd,1));push(std::move(y),cmd);
        }
        if(x.stage<end){
            const auto id=static_cast<std::size_t>(order[static_cast<std::size_t>(x.stage/2)]);
            const int expect=x.stage%2==0?s.pickup[id]:s.basket[id];
            if(cell_at(s,x.p)==expect){
                auto y=x;++y.stage;push(std::move(y),'S');
            }
        }
        if(literal&&x.mode==0){auto y=x;y.mode=1;push(std::move(y),'M');}
        if(literal&&x.mode==2&&!literal->empty()){
            auto y=x;y.p=walk(s,y.p,*literal);push(std::move(y),'P');
        }
    }
    throw std::logic_error("never found exact order in independent BFS");
}
struct Playback {int basics=0,registers=0;std::string literal;};
Playback validate(const bt::Scene&s,const std::vector<int>& order,std::string_view program,
                  std::optional<std::string_view> literal) {
    Playback out;
    Pose p{0,0,0};
    int held=-1;
    std::size_t placement=0;
    std::optional<std::string> recording;
    std::map<int,int> balls;
    for(std::size_t i=0;i<s.pickup.size();++i)balls.emplace(s.pickup[i],static_cast<int>(i));
    const auto basic=[&](std::string_view sequence){
        for(const char cmd:sequence){
            if(cmd=='S'){
                ensure(placement<2*order.size(),"extra S");
                const int cell=cell_at(s,p);
                const int id=order[placement/2];
                const auto idu=static_cast<std::size_t>(id);
                const auto it=balls.find(cell);
                int incoming=-1;
                if(it!=balls.end()){incoming=it->second;balls.erase(it);}
                if(placement%2==0)
                    ensure(cell==s.pickup[idu]&&held==-1&&incoming==id,"incorrect pickup");
                else
                    ensure(cell==s.basket[idu]&&held==id&&incoming==-1,"incorrect direct delivery");
                if(held>=0)balls.emplace(cell,held);
                held=incoming;++placement;
            }else p=walk(s,p,std::string_view(&cmd,1));
            if(recording)recording->push_back(cmd);
            ++out.basics;
        }
    };
    for(const char raw:program){
        if(raw=='M'){
            if(!recording)recording.emplace();
            else {
                out.literal=*recording; recording.reset(); ++out.registers;
            }
        }else if(raw=='P')basic(out.literal);
        else basic(std::string_view(&raw,1));
    }
    ensure(placement==2*order.size()&&held==-1&&!recording,"incomplete playback");
    ensure(out.registers==(literal?1:0),"unmatched registration count");
    if(literal)ensure(out.literal==*literal,"configured literal differs");
    for(std::size_t i=0;i<s.basket.size();++i)ensure(balls.at(s.basket[i])==static_cast<int>(i),"final basket");
    return out;
}
int carry_one(const bt::Scene&s,std::string_view word,int pick,int bin) {
    int best=bt::inf;
    for(int dir=0;dir<4;++dir) {
        const auto p=start_at(s,pick,dir);
        std::set<Pose> seen{p};std::deque<std::pair<Pose,int>> q{{p,0}};
        while(!q.empty()){
            const auto [at,cost]=q.front();q.pop_front();
            if(cell_at(s,at)==bin){best=std::min(best,cost);break;}
            for(std::string_view a:{"F","L","R","P"}) {
                const auto z=walk(s,at,a=="P"?word:a);
                if(seen.insert(z).second)q.emplace_back(z,cost+1);
            }
        }
    }
    return best;
}
int assignment(const bt::Matrix& matrix) {
    std::vector<int> order(matrix.size());
    std::iota(order.begin(),order.end(),0);
    int best=bt::inf;
    do {
        int total=0;
        for(std::size_t i=0;i<order.size();++i)
            total+=matrix[i][static_cast<std::size_t>(order[i])];
        best=std::min(total,best);
    } while(std::next_permutation(order.begin(),order.end()));
    return best;
}
} // namespace oracle

void word_enum(std::size_t length,std::string prefix,std::vector<std::string>& dst){
    if(prefix.size()==length){dst.push_back(std::move(prefix));return;}
    for(const char c:bt::flr)word_enum(length,prefix+c,dst);
}
using Orders=std::vector<std::vector<int>>;
Orders orders(std::size_t n) {
    std::vector<int> p(n);std::iota(p.begin(),p.end(),0);
    Orders out;
    do {out.push_back(p);}while(std::next_permutation(p.begin(),p.end()));
    return out;
}
int mincost(const bt::Scene&s,const Orders&o,std::optional<std::string_view> q) {
    int best=bt::inf;
    for(const auto& t:o){
        const auto proof=oracle::raw_shortest(s,t,q);
        (void)oracle::validate(s,t,proof,q);
        best=std::min(best,static_cast<int>(proof.size()));
    }
    return best;
}
struct Counts{
    std::size_t neither=0,equivalence=0,lower=0,both=0,
                cheap_prune=0,refined_prune=0,bfs_slots=0,full_bfs_slots=0,
                exact_assign=0,exact_legs=0,exact_orders=0,checked_words=0;
    void merge(const Counts& a){
        neither+=a.neither;equivalence+=a.equivalence;lower+=a.lower;both+=a.both;
        cheap_prune+=a.cheap_prune;refined_prune+=a.refined_prune;bfs_slots+=a.bfs_slots;full_bfs_slots+=a.full_bfs_slots;
        exact_assign+=a.exact_assign;exact_legs+=a.exact_legs;exact_orders+=a.exact_orders;checked_words+=a.checked_words;
    }
};
Counts check(const bt::Scene&s,const std::vector<std::string>& words,std::size_t board_id) {
    bt::Screen gate(s);
    const auto all=orders(s.pickup.size());
    int incumbent=mincost(s,all,{});
    for(const auto literal : {"F","FF","RFL","LFR"})
        incumbent=std::min(incumbent,mincost(s,all,std::string_view(literal)));
    ensure(incumbent<bt::inf,"no held reference optimum");
    std::map<std::vector<int>,std::string> atlas;
    Counts cnt;
    for(const auto& q:words){
        const auto witness=gate.scoped({true,true,1},q,incumbent);
        ensure(witness.has_value(),"eligible fixture");
        const auto& a=*witness;
        for(int p=0;p<4*s.h*s.w;++p) {
            const auto v=oracle::walk(s,oracle::start_at(s,p/4,p%4),q);
            const auto wanted=4*oracle::cell_at(s,v)+std::get<2>(v);
            ensure(a.global[static_cast<std::size_t>(p)]==wanted,"wrong exact pose map");
        }
        const bool duplicate=!atlas.emplace(a.global,q).second;
        const int exact=mincost(s,all,std::string_view(q));cnt.exact_orders+=all.size();
        ensure(a.coarse<=a.full&&a.full<=exact,"lower overestimated independent optimal keys");
        ensure(a.reject==(a.full>incumbent),"strict rejection / same-score handling");
        if(a.reject)ensure(exact>incumbent&&a.first_reject_bound>incumbent,"false prune");
        else ensure(a.bfs_to_certify==s.pickup.size(),"accepted before mandatory checks");
        const int travel=oracle::assignment(a.assignment);++cnt.exact_assign;
        ensure(travel==a.empty,"assignment optimum differs");
        for(const auto& path:all){
            std::size_t last=0;int empty=0;
            for(const auto qid:path) {
                const auto x=static_cast<std::size_t>(qid);
                empty+=a.assignment[last][x];
                last=x+1;
            }
            ensure(travel<=empty,"order not in empty travel relaxation");
        }
        for(std::size_t i=0;i<s.pickup.size();++i){
            const int val=oracle::carry_one(s,q,s.pickup[i],s.basket[i]);++cnt.exact_legs;
            ensure(a.c_exact[i]==val&&a.c_simple[i]<=a.c_exact[i],"independent carry minimum differs");
        }
        if(duplicate) {
            if(a.reject)++cnt.both;else ++cnt.equivalence;
        }else {
            if(a.reject)++cnt.lower;else ++cnt.neither;
        }
        if(a.reject) {
            if(a.coarse>incumbent)++cnt.cheap_prune;else ++cnt.refined_prune;
        }
        if(!duplicate){
            cnt.bfs_slots+=a.bfs_to_certify;cnt.full_bfs_slots+=s.pickup.size();
        }
        if(board_id==1&&q=="LFFL") {
            ensure(!duplicate&&incumbent==5&&a.coarse==9&&a.reject,"LFFL independent pruning witness");
            std::cout<<"LFFL distinct full map remains after equivalence: lower 9 > A0 5, exact "<<exact<<"\n";
        }
        ++cnt.checked_words;
    }
    ensure(cnt.checked_words==cnt.neither+cnt.equivalence+cnt.lower+cnt.both,"partition coverage");
    std::cout<<"board "<<board_id<<" A0="<<incumbent<<" neither="<<cnt.neither<<" eq_only="<<cnt.equivalence
             <<" lb_only="<<cnt.lower<<" both="<<cnt.both<<"; coarse/later="<<cnt.cheap_prune<<"/"<<cnt.refined_prune
             <<"; carry reverse BFS after equivalence "<<cnt.full_bfs_slots<<" -> "<<cnt.bfs_slots<<"\n";
    return cnt;
}

int main(){
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    try {
        const std::vector<bt::Scene> cases{
            {1,6,{}, {1},{3}},
            {1,4,{}, {2},{3}},
            {2,3,{{1,2}}, {1,3},{5,2}},
            {2,3,{{3,4}}, {2,3},{4,1}},
            {3,3,{{0,1},{4,5}}, {1,6,3},{7,2,8}}
        };
        bt::Screen probe(cases[1]);
        const auto exact=oracle::validate(cases[1],{0},"MFFMSFS",std::string_view("FF"));
        const auto tie=probe.scoped({true,true,1},"FF",7);
        ensure(exact.basics==5&&tie&&tie->full==7&&!tie->reject,"registration travel +q+1, not q+2");
        std::cout<<"registration moves: MFFMSFS A7 vs abstract PSFS A4, add q+1=3; A0=7 tie retained\n";
        for(const auto s:{bt::Scope{true,true,0},bt::Scope{true,true,2},bt::Scope{false,true,1},bt::Scope{true,false,1}})
            ensure(!probe.scoped(s,"FS",5),"out-of-scope accidentally evaluated");
        std::cout<<"out of scope omitted: no registration, multiple, not direct, not FRL\n";
        std::vector<std::string> words;
        for(std::size_t len=0;len<=4;++len)word_enum(len,{},words);
        ensure(words.size()==121,"frozen word roster");
        Counts all;
        for(std::size_t i=0;i<cases.size();++i)all.merge(check(cases[i],words,i+1));
        ensure(all.checked_words==605&&all.exact_orders==1452&&all.exact_assign==605&&all.exact_legs==1089,
               "frozen whole denominators");
        std::cout<<"total words="<<all.checked_words<<" exact raw orders="<<all.exact_orders<<" exact assignments="
                 <<all.exact_assign<<" exact carry legs="<<all.exact_legs<<" neither="<<all.neither
                 <<" eq_only="<<all.equivalence<<" lb_only="<<all.lower<<" both="<<all.both<<"\n";
        std::cout<<"coarse/later="<<all.cheap_prune<<"/"<<all.refined_prune<<"; after equivalence carry reverse BFS "
                 <<all.full_bfs_slots<<" -> "<<all.bfs_slots<<"; false pruning 0\n";
    }catch(const std::exception& x){std::cerr<<x.what()<<'\n';return 1;}
}

