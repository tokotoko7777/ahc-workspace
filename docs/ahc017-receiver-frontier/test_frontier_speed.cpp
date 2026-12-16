#define AHC017_NO_MAIN 1
#define AHC017_FRONTIER_SPEED 3
#include "engine-frontier-speed.cpp"
constexpr int V=15;
using Matrix=std::array<std::array<int,V>,V>;
Matrix floyd(const Graph& g,const std::vector<int>& schedule,int day,
        const int* candidate,int n,int remove) {
    Matrix d{};
    for(int i=0;i<g.n;++i)for(int j=0;j<g.n;++j)d[i][j]=i==j?0:INF_D;
    for(int e=0;e<g.m;++e){
        if(schedule[e]==day)continue;
        bool removed=false;
        for(int j=0;j<n;++j)if((remove>>j&1)&&candidate[j]==e)removed=true;
        if(removed)continue;
        const auto a=g.e[e];d[a.a][a.b]=d[a.b][a.a]=std::min(d[a.a][a.b],a.w);
    }
    for(int k=0;k<g.n;++k)for(int a=0;a<g.n;++a)for(int b=0;b<g.n;++b)
        d[a][b]=std::min(d[a][b],d[a][k]+d[k][b]);
    return d;
}
I64 brute(const I64 (&cost)[32][8],int d,unsigned wanted,int exclude=-1){
    if(!wanted)return 0;
    if(!d)return recvupper17::bad;
    I64 x=brute(cost,d-1,wanted,exclude);
    if(d-1==exclude)return x;
    for(unsigned m=wanted;m;m=(m-1)&wanted)if(cost[d-1][m]<recvupper17::bad)
        x=std::min(x,cost[d-1][m]+brute(cost,d-1,wanted^m,exclude));
    return x;
}
int main(){
    constexpr I64 bad=recvupper17::bad;
    std::mt19937 rng(321724871);
    using namespace share17;
    for(int q=0;q<54000;++q){
        const unsigned d=2+rng()%7,full=1+rng()%7;
        const int exclude=int(rng()%(d+1))-1;
        I64 x[32][8]{};
        for(unsigned i=0;i<d;++i)for(unsigned j=1;j<8;++j)x[i][j]=rng()%9==0?bad:int(rng()%1001);
        const auto got=day_partition::minimum(x,d,full,bad,exclude);
        const auto expect=brute(x,d,full,exclude);
        assert(got.cost==expect);
        if(got.cost<bad){
            int covered=0;I64 z=0;
            for(unsigned i=0;i<d;++i){
                assert(!(covered&got.assigned[i]));
                if(int(i)==exclude)assert(!got.assigned[i]);
                covered|=got.assigned[i];z+=x[i][got.assigned[i]];
            }
            assert(covered==int(full)&&z==got.cost);
        }
    }
    int updates=0;
    for(int q=0;q<3500;++q){
        const unsigned d=1+rng()%32,full=1+rng()%7;
        I64 x[32][8]{};
        for(unsigned i=0;i<d;++i)for(unsigned j=1;j<8;++j)x[i][j]=rng()%8==0?bad:int(rng()%67);
        day_partition::Tree<I64> tree(bad);
        tree.initialize(x,d,full);
        for(int turn=0;turn<16;++turn){
            const unsigned j=rng()%d,m=1+rng()%7;
            x[j][m]=rng()%4==0?bad:int(rng()%120);
            tree.update(j,x[j]);
            const auto a=tree.best(),b=day_partition::minimum(x,d,full,bad);
            assert(a.cost==b.cost);
            if(a.cost<bad){
                unsigned bits=0;I64 acc=0;
                for(unsigned i=0;i<d;++i){
                    assert(!(bits&a.assigned[i]));bits|=a.assigned[i];
                    acc+=x[i][a.assigned[i]];
                }
                assert(bits==full&&acc==a.cost);
            }
            ++updates;
        }
    }
    int attempts=0,certs=0,cut=0,miss=0;
    for(int q=0;q<850;++q){
        Roads r;r.n=6+rng()%9;r.d=4+rng()%3;r.k=5+rng()%8;
        const int n=2+rng()%2,full=(1<<n)-1,src=0;
        int edges[3]{};
        std::vector<int> schedule;
        auto add=[&](int a,int b,int d){r.e.push_back({a,b,1+int(rng()%100)});schedule.push_back(d);};
        if(n==2&&q%3==0){
            // A two-edge cut on a receiver whose cross-edge was already
            // closed; the source remained connected through that cross-edge.
            edges[0]=0;edges[1]=1;add(0,1,src);add(2,3,src);
            add(0,2,-1);add(1,3,-1);add(1,2,1);
            for(int j=4;j<r.n;++j)add(j,j-1,-1);
        }else{
            for(int i=0;i+1<r.n;++i)add(i,i+1,-1);
            for(int i=0;i<n;++i){edges[i]=r.e.size();add(i*2,(i*2+2)%r.n,src);}
            for(int i=0;i<r.n*2;++i){
                const int a=rng()%r.n,b=(a+1+rng()%(r.n-1))%r.n;
                add(a,b,1+rng()%(r.d-1));
            }
            if(q%4==0)schedule[rng()%(r.n-1)]=1+rng()%(r.d-1);
        }
        r.m=r.e.size();
        Graph g(r);Distances sys(g,schedule);
        Sites s{};
        for(int i=0;i<4;++i){s.add(i);s.weight[i]=1+rng()%9;}
        std::vector<int> load(r.d);
        for(int d:schedule)if(d>=0)++load[d];
        std::vector<Tree> formal(r.d*s.count);bool okay=true;
        for(int d=0;d<r.d&&okay;++d)for(int i=0;i<s.count&&okay;++i)
            okay=sys.initialize(formal[d*s.count+i],s.source[i],d);
        if(!okay)continue;
        I64 x[32][8]{},term[32][8][20]{};
        for(int d=0;d<r.d;++d)for(int m=1;m<=full;++m){
            if(d==src||load[d]+__builtin_popcount(unsigned(m))>r.k){x[d][m]=bad;continue;}
            const auto v=floyd(g,schedule,d,edges,n,m);bool conn=true;
            for(int i=0;i<s.count;++i){
                auto &old=formal[d*s.count+i];I64 value=0;
                for(int z=0;z<r.n;++z){
                    if(v[s.source[i]][z]>=INF_D){conn=false;break;}
                    value+=I64(v[s.source[i]][z])-old.dist[z];
                }
                term[d][m][i]=value*s.weight[i];x[d][m]+=term[d][m][i];
            }
            if(!conn){x[d][m]=bad;++cut;}
        }
        const auto true_cost=brute(x,r.d,full);
        I64 goal=1+rng()%10000;
        if(true_cost<bad&&q%3==0)goal=std::max<I64>(1,true_cost+(q%11)-5);
        for(int v=1;v<=3;++v){
            const auto outcome=frontieraudit17::compute(r,s,g,formal,schedule,load,edges,n,src,goal,
                [&](int day,int mask,unsigned roots,const I64* floor,I64 threshold,int* calls){
                    if(x[day][mask]<bad)for(int i=0;i<s.count;++i){
                        assert(floor[i]<=term[day][mask][i]);
                        if(!(roots>>i&1))assert(!term[day][mask][i]);
                        ++certs;
                    }
                    *calls+=__builtin_popcount(roots);
                    return x[day][mask]<threshold?x[day][mask]:bad;
                },v);
            assert(outcome.cost==std::min(goal,true_cost));
            ++attempts;miss+=true_cost>=goal;
        }
    }
    assert(cut>0);
    std::cout<<updates<<" incremental min-plus tree updates checked; ";
    std::cout<<54000<<" brute colored-subset allocations (including noncontiguous goal masks and exclusions); "
             <<attempts<<" graph optimizer checks; "<<certs<<" exact label checks, "<<cut
             <<" disconnected rows, "<<miss<<" correctly fail to beat clipping limit\n";
}
