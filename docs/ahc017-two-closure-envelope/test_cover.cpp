#define AHC017_NO_MAIN
#include "covered.cpp"
#include <fstream>
#include <iomanip>
#include <random>
using namespace std;
using H=ahc::pair_partition<3>;
template<int M,int D>
static vector<vector<I64>> all_floyd(const Graph& g,const vector<int>& x,const array<int,D>& dates,
        const array<int,M>& edges,const std::array<int,M*(M-1)/2>& masks){
    vector<vector<I64>> result(D);
    for(int d=0;d<D;d++){
        auto table=[&](int closed){
            const int n=g.n;vector dist(n,vector<int>(n,INF_D));
            for(int i=0;i<n;i++)dist[i][i]=0;
            for(int f=0;f<g.m;f++)if(x[f]!=dates[d]||find(edges.begin(),edges.end(),f)!=edges.end()){
                bool forbid=false;
                for(int i=0;i<M;i++)forbid|=(closed>>i&1)&&edges[i]==f;
                if(forbid)continue;
                const auto e=g.e[f];
                dist[e.a][e.b]=dist[e.b][e.a]=min(dist[e.a][e.b],e.w);
            }
            for(int k=0;k<n;k++)for(int i=0;i<n;i++)for(int j=0;j<n;j++)
                dist[i][j]=min(dist[i][j],dist[i][k]+dist[k][j]);
            return dist;
        };
        const auto t=table(0);
        assert(none_of(t[0].begin(),t[0].end(),[](int a){return a>=INF_D;}));
        for(int s:masks){
            const auto v=table(s);I64 sum=0;
            for(int i=0;i<g.n;i++)for(int j=i+1;j<g.n;j++){
                const int u=v[i][j];assert(t[i][j]<=u);
                sum+=u==INF_D?H::impossible:2LL*(u-t[i][j]);
                if(sum>=H::impossible){sum=H::impossible;break;}
            }
            result[d].push_back(sum);
        }
    }
    return result;
}
template<int M,int D> static auto measure(const Graph& g,std::vector<int>& x,
    const std::array<int,D>& days,const std::array<int,M>& e,const std::array<int,M*(M-1)/2>& masks,
    int style,bool reduce){
    Distances work(g,x);
    envelope17::Kernel k;
    std::array<std::array<I64,M*(M-1)/2>,D> out;
    const auto before=x;cover17::measure={};
    const auto until=SearchClock::now()+chrono::seconds(20);
    assert((cover17::score<M,D>(work,x,days,e,until,k,masks,out,H::impossible,style,reduce)));
    assert(x==before);
    return make_pair(out,cover17::measure);
}
static void synthetic(){
    std::mt19937_64 rng(17707218227ULL);
    int loops=0,connected=0,cut=0;
    long long root_work=0,root_all=0,endpoint=0,query=0,query_all=0;
    for(int it=0;it<720;it++){
        Roads r;r.n=6+rng()%26;r.d=3;
        std::vector<int> days;
        r.adj.resize(r.n);
        auto add=[&](int a,int b,int d){
            int e=r.e.size(),w=1+rng()%(it%2?4:9);
            r.e.push_back({a,b,w});r.adj[a].emplace_back(b,e);r.adj[b].emplace_back(a,e);days.push_back(d);
        };
        for(int i=0;i<r.n;i++)add(i,(i+1)%r.n,-1);
        for(int i=0;i<2*r.n;i++){
            int a=rng()%r.n,b=rng()%r.n;if(a!=b&&rng()%3==0)add(a,b,rng()%3);
        }
        r.m=r.e.size();r.k=r.m;
        const Graph g(r);
        std::vector<int> pool(r.m);iota(pool.begin(),pool.end(),0);shuffle(pool.begin(),pool.end(),rng);
        std::array<int,6> chosen;
        std::copy_n(pool.begin(),6,chosen.begin());
        std::array<int,3> dates{0,1,2};
        auto ref=all_floyd<6,3>(g,days,dates,chosen,H::masks);
        auto [cut_cover,p]=measure<6,3>(g,days,dates,chosen,H::masks,1,true);
        auto [dense,d]=measure<6,3>(g,days,dates,chosen,H::masks,0,false);
        assert(cut_cover==dense);
        for(int i=0;i<3;i++)for(int j=0;j<H::pairs;j++){
            assert(dense[i][j]==ref[i][j]);++loops;
            if(dense[i][j]>=H::impossible)++cut;else ++connected;
        }
        root_work+=p.root_work;root_all+=p.root_all;endpoint+=p.endpoints;query+=p.query;query_all+=p.query_all;
    }
    cout<<"loops="<<loops<<" finite="<<connected<<" cut="<<cut<<" actual_roots="<<root_work<<" all_roots="<<root_all
        <<" endpoints="<<endpoint<<" queries="<<query<<" all_queries="<<query_all<<'\n';
}
int main(int argc,char** argv){
    if(argc==1){synthetic();return 0;}
    Roads r;if(!r.read())return 1;
    vector<pair<int,int>> xy(r.n);
    for(auto& [x,y]:xy)cin>>x>>y;
    vector<int> x(r.m);
    ifstream f(argv[1]);for(int& y:x){assert(f>>y);--y;}
    const Graph g(r);auto sites=sparse17::balanced(xy);
    auto q=repair17::plan(g,r,sites,x,SearchClock::now()+chrono::seconds(8));
    int stops=0;
    for(const auto& job:q){
        if(stops==4)break;++stops;
        const array<int,4> e{job.edge[0],job.edge[1],job.edge[2],job.edge[3]};
        const array<int,2> d{job.day[0],job.day[1]};using T=ahc::pair_partition<2>;
        T::Table baseline{};
        uint32_t ord=(argc>2?std::atoi(argv[2]):0)+stops;
        for(int i=0;i<4;i++){
            int z=(ord+i)&3;
            const auto t=SearchClock::now();
            auto [obj,v]=measure<4,2>(g,x,d,e,T::masks,z&1,z&2);
            if(i==0)baseline=obj;else assert(baseline==obj);
            auto cur=T::solve(obj);
            const T::I was=T::value(obj,{3,12});
            cout<<stops<<' '<<r.n<<' '<<d[0]<<' '<<d[1]<<' '<<z<<' '
                <<repair17::micros(t)<<' '<<v.prep_us<<' '<<v.eval_us<<' '
                <<v.endpoints<<' '<<v.root_work<<' '<<v.root_all<<' '<<v.query<<' '
                <<v.query_all<<' '<<was-cur.value<<'\n';
        }
    }
    assert(stops>0);
}
