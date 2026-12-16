#define AHC017_NO_MAIN
#include "dual-only.cpp"
#include <fstream>
int main(int argc,char** argv){
    int checks=0,yes=0,no=0,graphs=0,total_faces=0,full_cmp=0;
    for(int k=1;k<argc;++k){
        std::ifstream f(argv[k]);std::cin.rdbuf(f.rdbuf());std::cin.clear();
        Roads r;assert(r.read());
        std::vector<std::pair<int,int>> xy(r.n);
        for(auto& [x,y]:xy)assert(std::cin>>x>>y);
        r.dual.build(r.e,xy);assert(int(r.dual.faces.size())==r.m);
        total_faces+=r.dual.adj.size();++graphs;
        std::vector<int> dates(r.m,-1),load(r.d,0),order(r.m);
        std::mt19937 random(10270113);
        std::iota(order.begin(),order.end(),0);
        std::shuffle(order.begin(),order.end(),random);
        auto primal=[&](int d,int e){
            const int s=r.e[e].a,t=r.e[e].b;
            int q[MAXV],head=0,tail=0;
            bool seen[MAXV]{};
            q[tail++]=s;seen[s]=true;
            while(head<tail){
                int u=q[head++];
                for(auto [v,i]:r.adj[u])if(dates[i]!=d&&!seen[v]){
                    if(v==t)return true;
                    seen[v]=true;q[tail++]=v;
                }
            }
            return false;
        };
        auto check=[&](int d,int e){
            bool a=primal(d,e),b=r.dual.can_add(dates,d,e);
            assert(a==b);++checks;yes+=a;no+=!a;return a;
        };
        for(int e:order)for(int z=0;z<r.d;++z){
            const int d=(z+e)%r.d;
            if(load[d]>=r.k)continue;
            dates[e]=d;
            if(check(d,e)){++load[d];break;}
            dates[e]=-1;
        }
        for(int it=0;it<1800;++it){
            int a=random()%r.m,b=random()%r.m,u=dates[a],v=dates[b];
            if(u==v||u<0||v<0)continue;
            dates[a]=v;dates[b]=u;
            if(!check(v,a)||!check(u,b)){dates[a]=u;dates[b]=v;}
        }
        for(int d=0;d<r.d;++d){
            Graph g(r);Distances sys(g,dates);Tree t;
            assert(sys.initialize(t,0,d));++full_cmp;
        }
    }
    assert(no>0&&yes>0&&graphs>=12);
    std::cout<<graphs<<" embedded graphs, "<<total_faces<<" faces, "<<checks<<" dual vs primal cut checks ("<<yes<<" pass, "<<no
             <<" blocked), "<<full_cmp<<" full Dijkstra connection guards\n";
}
