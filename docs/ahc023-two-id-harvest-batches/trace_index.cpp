#pragma GCC optimize("O3")
#define AHC023_GATE_TEST_ONLY
#include "incumbent.cpp"
#include "two_gate_atlas.hpp"
using namespace std;
using namespace gate_lns;
using ahc_two_gate::Atlas;
using ahc_two_gate::IdPair;
struct State{
    int T,H,W,root;
    vector<vector<int>> g;
    vector<Crop> crops;
    vector<Task> used;
    int value(int k)const{return crops[k].end-crops[k].start+1;}
    int area(const vector<Task>& a)const{
        int v=0;for(auto x:a)v+=value(x.crop);return v;
    }
};
State read(const char* input,const char* output){
    ifstream in(input),out(output);
    State a;
    int p;in>>a.T>>a.H>>a.W>>p;a.root=p*a.W;
    const int N=a.H*a.W;a.g.resize(N);
    auto e=[&](int x,int y){a.g[x].push_back(y);a.g[y].push_back(x);};
    for(int y=0;y<a.H-1;++y){
        string q;in>>q;
        for(int x=0;x<a.W;++x)if(q[x]=='0')e(y*a.W+x,(y+1)*a.W+x);
    }
    for(int y=0;y<a.H;++y){
        string q;in>>q;
        for(int x=0;x<a.W-1;++x)if(q[x]=='0')e(y*a.W+x,y*a.W+x+1);
    }
    int K;in>>K;a.crops.resize(K);
    for(auto& [s,d]:a.crops)in>>s>>d;
    int m;out>>m;a.used.resize(m);
    for(auto& [i,v,s]:a.used){
        int y,x;out>>i>>y>>x>>s;--i;v=y*a.W+x;
    }
    assert(!in.fail()&&!out.fail());return a;
}
void save(const State& s,const vector<Task>& a,string path){
    ofstream w(path);w<<a.size()<<'\n';
    for(auto [i,v,p]:a)w<<i+1<<' '<<v/s.W<<' '<<v%s.W<<' '<<p<<'\n';
}
struct Offer{
    int v,id,loss;
    IdPair remove{-1,-1};
    int count()const{return (remove.first>=0)+(remove.second>=0);}
};
struct BoardIndex{
    const State& a;
    vector<int> idCell;
    vector<vector<int>> owner;
    vector<vector<Task>> lane;
    vector<vector<pair<int,int>>> types;
    vector<Atlas> phases;
    vector<Mask> critical,change;
    explicit BoardIndex(const State& a)
        :a(a),idCell(a.crops.size(),-1),owner(a.T+1,vector<int>(a.g.size(),-1)),
         lane(a.g.size()),types(a.T+1),critical(a.g.size()),change(a.crops.size()) {
        vector<vector<char>> demand(a.T+1,vector<char>(a.g.size()));
        for(auto t:a.used){
            const auto [i,v,p]=t;idCell[i]=v;
            lane[v].push_back(t);
            for(int d=p;d<a.crops[i].end;++d)owner[d][v]=i;
            for(int d=p-1;d<=a.crops[i].end;++d)change[i].set(d);
            demand[p-1][v]=demand[a.crops[i].end][v]=1;
        }
        for(int i=0;i<int(a.crops.size());++i)if(idCell[i]<0){
            const auto [s,e]=a.crops[i];types[e].emplace_back(s,i);
        }
        for(auto& row:types){
            sort(row.begin(),row.end());
            row.erase(unique(row.begin(),row.end(),[](auto x,auto y){return x.first==y.first;}),row.end());
        }
        phases.reserve(a.T+1);
        for(int d=0;d<=a.T;++d){
            phases.emplace_back(a.g,a.root,owner[d]);
            // Exact cut blocker for all old work at this phase. If neither
            // deleted crop occurs in this phase, no deletion can repair it.
            int order[400]{},low[400]{},count=0;
            const auto& off=owner[d];
            const auto& need=demand[d];
            if(off[a.root]>=0)continue;
            auto dfs=[&](auto&& self,int v,int parent)->int{
                order[v]=low[v]=++count;
                bool block=need[v];int jobs=need[v];
                for(int w:a.g[v])if(w!=parent&&off[w]<0){
                    if(order[w]){low[v]=min(low[v],order[w]);continue;}
                    const int extra=self(self,w,v);
                    jobs+=extra;
                    low[v]=min(low[v],low[w]);
                    if(low[w]>=order[v]&&extra>0)block=true;
                }
                if(block)critical[v].set(d);
                return jobs;
            };
            dfs(dfs,a.root,-1);
        }
    }
    Mask unsafeAt(int v,int s,int e)const{
        auto bit=[](int k)->uint64_t{return k<=0?0:k>=64?~uint64_t(0):((uint64_t(1)<<k)-1);};
        const auto& x=critical[v];
        return {x.a&(bit(e)^bit(s)),x.b&(bit(e-64)^bit(s-64))};
    }
    int screen(Mask danger,int x,int y)const{
        Mask grant{}; if(x>=0)grant.merge(change[x]);if(y>=0)grant.merge(change[y]);
        return std::popcount(danger.a&~grant.a)+std::popcount(danger.b&~grant.b);
    }
    bool bfs(int v,int d,int x,int y)const {
        bool mark[400]{};int q[400],n=0;
        auto open=[&](int k){const int z=owner[d][k];return z<0||z==x||z==y;};
        if(open(a.root))q[n++]=a.root,mark[a.root]=true;
        for(int i=0;i<n;++i){
            if(q[i]==v)return true;
            for(int z:a.g[q[i]])if(!mark[z]&&open(z))mark[z]=true,q[n++]=z;
        }
        return false;
    }
};
struct Stats{
    int64_t scanned=0,tooMany=0,single=0,pair=0,pairRoute=0,pairGross=0,offered=0,compressed=0,single_screened=0,pair_screened=0,screened_count=0;
    int64_t qcheck=0;
};
struct Ranked {
    using Q=tuple<int,int,int,int,int>;
    priority_queue<Q,vector<Q>,greater<Q>> best;
    void add(int priority,Offer o,int capacity){
        const auto [x,y]=o.remove;
        Q t{priority,o.v,o.id,x,y};
        if(int(best.size())<capacity)best.push(t);
        else if(t>best.top())best.pop(),best.push(t);
    }
    vector<Offer> popAll(const State&a){
        vector<Offer> out;
        while(!best.empty()){
            const auto [p,v,i,x,y]=best.top();best.pop();
            const int loss=(x<0?0:a.value(x))+(y<0?0:a.value(y));
            out.push_back({v,i,loss,{x,y}});
        }
        reverse(out.begin(),out.end());return out;
    }
};
struct RankedOffers {vector<Offer> single,pair;};
RankedOffers makeOffers(const BoardIndex& b,Stats& c,int cap){
    const auto& a=b.a;
    Ranked S,P,plainP;vector<IdPair> all;all.reserve(256);
    for(int v=0;v<int(b.lane.size());++v)if(v!=a.root){
        for(int e=2;e<=a.T;++e){
            const auto& post=b.phases[e];const auto& r=post.route(v);
            if(!r.free&&r.single.empty()&&r.chain.empty())continue;
            for(auto [s,id]:b.types[e]){
                const auto& pre=b.phases[s-1];const auto& l=pre.route(v);
                if(!l.free&&l.single.empty()&&l.chain.empty())continue;
                ++c.scanned;
                int mand[2],n=0;
                for(auto t:b.lane[v])if(t.start<=e&&a.crops[t.crop].end>=s){
                    if(n==2){++n;break;}
                    mand[n++]=t.crop;
                }
                if(n>2){++c.tooMany;continue;}
                if(!n&&l.free&&r.free)continue;
                auto test=[&](int x,int y){
                    c.compressed+=2;
                    return pre.reaches(v,x,y,b.idCell)&&post.reaches(v,x,y,b.idCell);
                };
                int one=-1;
                if(n<=1){
                    if(n==1){
                        if(test(mand[0],-1))one=mand[0];
                    }else{
                        const auto& check=l.free?r.single:l.single;
                        const auto& other=l.free?l.single:r.single;
                        for(int id1:check)if(r.free||l.free||binary_search(other.begin(),other.end(),id1)){
                            if(one<0||a.value(id1)<a.value(one))one=id1;
                        }
                    }
                }
                const Mask danger=b.unsafeAt(v,s,e);
                const int dangerCount=std::popcount(danger.a)+std::popcount(danger.b);
                if(one>=0){
                    ++c.single;
                    if(!b.screen(danger,one,-1)){
                        ++c.single_screened;
                        S.add(12*a.value(id)-9*a.value(one)-10*dangerCount,{v,id,a.value(one),{-1,one}},cap*2);
                    }
                    continue;
                }
                all.clear();
                auto put=[&](int x,int y){
                    if(x==y)return;
                    if(x>y)swap(x,y);
                    for(int k=0;k<n;++k)if(mand[k]!=x&&mand[k]!=y)return;
                    all.emplace_back(x,y);
                };
                if(n==2)put(mand[0],mand[1]);
                else{
                    for(auto [x,y]:l.chain)put(x,y);
                    for(auto [x,y]:r.chain)put(x,y);
                    if(n==1){
                        for(int x:l.single)put(x,mand[0]);
                        for(int x:r.single)put(x,mand[0]);
                    }else if(!l.free&&!r.free){
                        for(int x:l.single)for(int y:r.single)put(x,y);
                    }
                }
                if(all.empty())continue;
                sort(all.begin(),all.end());
                all.erase(unique(all.begin(),all.end()),all.end());
                int q=0;bool gross=false;
                for(auto [x,y]:all)if(test(x,y)){
                    ++q;++c.offered;
                    const int lose=a.value(x)+a.value(y);
                    const int value=a.value(id);
                    gross|=value>lose;
                    if(!b.screen(danger,x,y)){
                        ++c.screened_count;
                        P.add(14*value-9*lose-9*dangerCount,{v,id,lose,{x,y}},cap);
                        plainP.add(25*(value-lose)+value-7*dangerCount,{v,id,lose,{x,y}},cap);
                    }
                }
                if(q){++c.pair;if(!l.free||!r.free)++c.pairRoute;if(gross)++c.pairGross;}
            }
        }
    }
    auto p=P.popAll(a);
    for(auto o:plainP.popAll(a))
        if(none_of(p.begin(),p.end(),[&](Offer x){return x.id==o.id&&x.v==o.v&&x.remove==o.remove;}))p.push_back(o);
    return {S.popAll(a),move(p)};
}
struct Eval{
    int tried=0,legal=0,positive=0,rescued=0,best=0,rawBest=INT_MIN,quick=0;
    long long validUs=0,rescueUs=0;
    vector<Task> answer;
};
Eval rankExact(const State& a,const vector<Offer>& offers,int maxOffer,bool rescue){
    Eval ev;ev.answer=a.used;const int before=a.area(a.used);
    for(int j=0;j<int(offers.size())&&j<maxOffer;++j){
        const auto o=offers[j];
        ++ev.tried;
        vector<Task> ans;ans.reserve(a.used.size()+1);
        for(auto t:a.used)if(t.crop!=o.remove.first&&t.crop!=o.remove.second)ans.push_back(t);
        ans.push_back({o.id,o.v,a.crops[o.id].start});
        auto start=Clock::now();
        bool ok=exact_valid(a.root,a.T,a.crops,a.g,ans);
        ev.validUs+=chrono::duration_cast<chrono::microseconds>(Clock::now()-start).count();
        if(!ok)continue;
        ++ev.legal;int score=a.value(o.id)-o.loss;
        ev.rawBest=max(ev.rawBest,score);
        if(score>0)++ev.quick;
        if(rescue){
            start=Clock::now();
            vector<int> todo;
            if(o.remove.first>=0)todo.push_back(o.remove.first);
            if(o.remove.second>=0)todo.push_back(o.remove.second);
            sort(todo.begin(),todo.end(),[&](auto x,auto y){return a.value(x)>a.value(y);});
            PhaseAccess state(a.T,a.root,a.crops,a.g,ans);
            for(int id:todo){
                int vbest=-1,bestP=-1,rank=INT_MIN;
                for(int v=0;v<int(a.g.size());++v)if(v!=a.root){
                    if(int p=state.bestDate(v,id);p>0){
                        const int del=(abs(v/a.W-o.v/a.W)+abs(v%a.W-o.v%a.W));
                        const int w=p*24-int(a.g[v].size())*7+min(18,del);
                        if(w>rank)rank=w,vbest=v,bestP=p;
                    }
                }
                if(vbest>=0){
                    state.apply(vbest,{{id,bestP}},ans);score+=a.value(id);++ev.rescued;
                }
            }
            ev.rescueUs+=chrono::duration_cast<chrono::microseconds>(Clock::now()-start).count();
        }
        if(score>0)++ev.positive;
        if(score>ev.best){
            assert(a.area(ans)==before+score&&exact_valid(a.root,a.T,a.crops,a.g,ans));
            ev.best=score;ev.answer=move(ans);
        }
    }
    return ev;
}
int main(int argc,char**argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    if(argc!=4)return 2;
    auto a=read(argv[1],argv[2]);assert(exact_valid(a.root,a.T,a.crops,a.g,a.used));
    const auto start=Clock::now();BoardIndex b(a);
    const auto build=Clock::now();
    Stats st;const int cap=20;const auto candidates=makeOffers(b,st,cap);
    const auto offerAt=Clock::now();
    auto e0=rankExact(a,candidates.single,cap*2,true);
    const auto singleAt=Clock::now();
    auto e1=rankExact(a,candidates.pair,cap*2,true);
    const auto pairAt=Clock::now();
    Rng random;const int expected=9000;
    vector<array<int,4>> queries;
    for(int j=0;j<expected;++j)
        queries.push_back({int(random.index(a.g.size())),int(random.index(a.T+1)),
                           a.used[random.index(a.used.size())].crop,a.used[random.index(a.used.size())].crop});
    for(auto o:candidates.pair){
        queries.push_back({o.v,a.crops[o.id].start-1,o.remove.first,o.remove.second});
        queries.push_back({o.v,a.crops[o.id].end,o.remove.first,o.remove.second});
    }
    vector<uint8_t> got;
    auto verifyAt=Clock::now();
    for(auto [v,d,x,y]:queries)got.push_back(b.phases[d].reaches(v,x,y,b.idCell));
    auto fastAt=Clock::now();
    for(int i=0;i<int(got.size());++i){
        auto [v,d,x,y]=queries[i];assert(got[i]==b.bfs(v,d,x,y));
    }
    auto slowAt=Clock::now();
    save(a,e0.answer,string(argv[3])+".single");
    save(a,e1.answer,string(argv[3])+".pair");
    auto us=[](auto to,auto from){return chrono::duration_cast<chrono::microseconds>(to-from).count();};
    cout<<"base="<<25*a.area(a.used)<<" scan="<<st.scanned<<" too_many="<<st.tooMany<<" singles="<<st.single
        <<" pairs="<<st.pair<<" pair_routes="<<st.pairRoute<<" pair_gross_positive="<<st.pairGross
        <<" pair_screened="<<st.screened_count<<" single_screened="<<st.single_screened<<" emitted_pairs="<<st.offered<<" queries="<<st.compressed<<" checked="<<got.size()
        <<" build_us="<<us(build,start)<<" offers_us="<<us(offerAt,build)<<" indexed_query_us="<<us(fastAt,verifyAt)
        <<" bfs_query_us="<<us(slowAt,fastAt);
    auto info=[&](char k,const Eval& e,int us){
        cout<<' '<<k<<"_tried="<<e.tried<<' '<<k<<"_legal="<<e.legal<<' '<<k<<"_quick="<<e.quick
            <<' '<<k<<"_positive="<<e.positive<<' '<<k<<"_rescued="<<e.rescued<<' '<<k<<"_best="<<25*e.best
            <<' '<<k<<"_raw_best="<<(e.legal?25*e.rawBest:0)<<' '<<k<<"_wall_us="<<us
            <<' '<<k<<"_replay_us="<<e.validUs<<' '<<k<<"_rescue_us="<<e.rescueUs;
    };
    info('s',e0,us(singleAt,offerAt));info('p',e1,us(pairAt,singleAt));cout<<'\n';
}
