#pragma GCC optimize("O3")
#define main ahc057_submitted_main
#include "final_solver.cpp"
#undef main
#include <cassert>
using std::vector;
struct LR{long double x=0,y=0; LR operator+(LR b)const{return {x+b.x,y+b.y};}
    LR operator-(LR b)const{return {x-b.x,y-b.y};}
    LR operator*(long double t)const{return {x*t,y*t};}};
static vector<LR> geometric(const Problem& p,const MergeTime& s,const vector<int>& time){
    // Independent chronological eager simulation, long double, no ancestry
    // or retiming coefficient. Temporary kinematic positions stay unwrapped.
    int K=s.group.size();
    vector<LR> x(K),v(K),result(s.nodes.size());
    vector<int> id(K),sz(K,1),events(s.nodes.size()-K);
    for(int i=0;i<K;++i){auto a=p.p[s.group[i]],b=p.v[s.group[i]];
        x[i]={a.x,a.y};v[i]={b.x,b.y};id[i]=i;}
    std::iota(events.begin(),events.end(),K);
    std::stable_sort(events.begin(),events.end(),[&](int a,int b){return time[a]<time[b];});
    int now=0;
    for(int j:events){
        const auto& a=s.nodes[j];
        const int dt=time[j]-now;assert(dt>=0);
        for(int i=0;i<K;++i)x[i]=x[i]+v[i]*dt;
        now=time[j];result[j]=x[a.a]-x[a.b];
        int g=id[a.a],h=id[a.b];assert(g!=h);
        LR u=(v[a.a]*sz[g]+v[a.b]*sz[h])*(1.L/(sz[g]+sz[h]));
        for(int i=0;i<K;++i)if(id[i]==g||id[i]==h){id[i]=g;v[i]=u;}
        sz[g]+=sz[h];sz[h]=0;
    }
    return result;
}
static Problem small(int n,int T,std::mt19937& g) {
    Problem p;p.n=p.k=n;p.T=T;p.m=1;p.L=100000;
    for(int j=0;j<n;++j){
        p.p.push_back({double(g()%p.L),double(g()%p.L)});
        p.v.push_back({double(int(g()%201)-100),double(int(g()%201)-100)});
    }
    return p;
}
int main(){
    std::mt19937 rng(973191);
    int tested=0,blocks=0,legal_rotations=0;
    long long coefficients=0;
    double max_error=0;
    for(int test=0;test<800;++test) {
        int n=3+rng()%28,T=25+rng()%76;
        auto p=small(n,T,rng);
        vector<int> gs(n),unused,ts(2*n-1);
        std::iota(gs.begin(),gs.end(),0);unused=gs;
        std::shuffle(unused.begin(),unused.end(),rng);
        Plan o;
        // Any ordering of the links of this connected tree is legal. Include
        // all-equal, large equal blocks, and distinct-time source schedules.
        int mid=rng()%T;
        for(int a=1;a<n;++a){
            int t=(test%3==0?mid:test%3==1?((rng()%2)?mid:int(rng()%T)):int(rng()%T));
            int b=rng()%a;
            o.edges.emplace_back(t,unused[b],unused[a]);
        }
        MergeTime s(p,gs,o,int(rng()%10000));
        auto sets=s.same_time_blocks();
        for(int j=n;j<2*n-1;++j){sets.push_back({j});ts[j]=s.nodes[j].t;}
        for(const auto& set:sets) {
            uint64_t mask=0;
            for(int j:set)mask|=uint64_t(1)<<j;
            int low=0,high=T-1,now=ts[set[0]];
            vector<Point> D(2*n-1);
            for(int j:set){
                const auto& o=s.nodes[j];assert(o.t==now);
                if(o.up>=0&&!(mask>>o.up&1))high=std::min(high,ts[o.up]);
                if(!(mask>>o.left&1))low=std::max(low,ts[o.left]);
                if(!(mask>>o.right&1))low=std::max(low,ts[o.right]);
                for(auto [v,x]:s.influence[j])D[v]=D[v]+x;
            }
            if(low==high)continue;
            assert(low<=now&&now<=high);
            for(int t:{low,high,low+int(rng()%unsigned(high-low+1))}){
                if(t==now)continue;
                auto tmp=ts;
                for(int j:set)tmp[j]=t;
                auto ref=geometric(p,s,tmp);
                for(int j=n;j<2*n-1;++j){
                    auto x=s.difference[j]+D[j]*(t-now);
                    double e=std::max(std::abs(double(ref[j].x)-x.x),std::abs(double(ref[j].y)-x.y));
                    max_error=std::max(max_error,e);assert(e<8e-8);++coefficients;
                }
                ++tested;blocks+=set.size()>1;
            }
        }
        Counters d;
        const int original=s.cost;
        auto z=s.optimize(2,d,Clock057::now()+std::chrono::seconds(5));
        assert(z.cost<=original);
        MergeTime check(p,gs,z,0);
        assert(std::abs(check.cost-z.cost)<=1);
        for(int r=0;r<2;++r){
            auto rewired=rotated057(check,rng);
            MergeTime topology(p,gs,rewired,0);
            assert(topology.nodes.back().count==n);
            int v=stepped_cost057(p,gs,rewired);
            assert(std::abs(topology.cost-v)<=1);
            ++legal_rotations;
        }
    }
    assert(tested>20000&&blocks>800);
    std::cout<<"800 random trees, "<<tested<<" retimings ("<<blocks<<" simultaneous blocks), "
        <<coefficients<<" independent edge positions, "<<legal_rotations<<" legal rotations, max error "<<max_error<<'\n';
}
