#define AHC017_NO_MAIN
#include "engine-repriced.cpp"
#include <fstream>
int main(int argc,char** argv){
    if(argc!=2)return 2;
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    Roads r;if(!r.read())return 3;
    Graph g(r);std::vector<std::pair<int,int>> xy(r.n);
    for(auto& q:xy)std::cin>>q.first>>q.second;
    auto sites=sparse17::balanced(xy);
    std::ifstream f(argv[1]);std::vector<int> old(r.m),load(r.d);
    for(int& x:old){f>>x;--x;assert(x>=0&&x<r.d);++load[x];}
    assert(*std::max_element(load.begin(),load.end())<=r.k);
    const int nr=AHC017_MATCH_NR;
    for(int rep=0;rep<3;++rep){
        auto chosen=batch17::rank_open(r,g,sites,old,SearchClock::now()+std::chrono::seconds(5),rep);
        assert(!chosen.empty());
        std::vector<int> day=old,cap(r.d);
        for(int e:chosen){++cap[day[e]];day[e]=-1;}
        Distances work(g,day);
        std::vector<Tree> tree(r.d*nr);
        for(int d=0;d<r.d;++d)if(cap[d])for(int k=0;k<nr;++k)
            assert(work.initialize(tree[d*nr+k],sites.source[(k+2*rep)%sites.count],d));
        std::cout<<chosen.size()<<' '<<r.d;
        for(int v:cap)std::cout<<' '<<v;
        std::cout<<'\n';
        for(int e:chosen){
            for(int d=0;d<r.d;++d){
                I64 fee=batch17::forbid;
                if(cap[d]){
                    day[e]=d;fee=0;Patch p;UpdateStats u;
                    for(int k=0;k<nr;++k){
                        auto& t=tree[d*nr+k];
                        sparse17::ledger(work,t,d,-1,e,p,u);
                        if(!p.connected){fee=batch17::forbid;break;}
                        fee+=(p.sum-t.sum)*sites.weight[(k+2*rep)%sites.count];
                    }
                    if(fee<batch17::forbid)fee=fee*2+(d!=old[e]);
                    day[e]=-1;
                }
                std::cout<<fee<<' ';
            }
            std::cout<<'\n';
        }
    }
}
