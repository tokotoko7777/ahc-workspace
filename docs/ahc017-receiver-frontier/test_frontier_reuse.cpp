#define AHC017_NO_MAIN 1
#define AHC017_FRONTIER_REUSE 3
#define AHC017_FRONTIER_POOL 1
#define AHC017_RECEIVER_EXACT 0
#define AHC017_NEUTRAL_SHADOW 0
#define AHC017_RECEIVER_UPPER 0
#include "engine-frontier-reuse.cpp"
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

int main(){
    using namespace share17;
    std::mt19937 rng(54442011);
    int trials=0,passes=0,forced_rollback=0,rejected=0;
    for(int w=0;w<720;++w){
        Roads r;r.n=7+rng()%8;r.d=5+rng()%2;
        std::vector<int> x;
        auto add=[&](int a,int b,int day){ r.e.push_back({a,b,1+int(rng()%110)});x.push_back(day); };
        for(int i=0;i+1<r.n;++i){add(i,i+1,r.d-1);add(i,i+1,r.d-2);}
        for(int i=0;i<r.n*2;++i){
            const int a=rng()%r.n,b=(a+1+rng()%(r.n-1))%r.n;
            add(a,b,rng()%(r.d-2));
        }
        r.m=r.e.size();
        std::vector<int> load(r.d);
        for(int d:x)++load[d];
        r.k=*std::max_element(load.begin(),load.end())+rng()%4;
        Graph g(r);Distances sys(g,x);
        Sites s{};
        for(int i=0;i<4;++i){s.add(i);s.weight[i]=1+rng()%9;}
        std::vector<Tree> tree(r.d*s.count);
        I64 cost=0;
        for(int d=0;d<r.d;++d)for(int j=0;j<s.count;++j){
            auto& a=tree[d*s.count+j];assert(sys.initialize(a,s.source[j],d));
            cost+=I64(s.weight[j])*a.sum;
        }
        bundle17::Bucket index(r.d,x);
        std::vector<unsigned> version(r.d,1);
        std::vector<::Patch> saved(s.count*4);
        SearchStats stats;
        auto best=x;
        for(int run=0;run<5;++run){
            const int d=rng()%(r.d-2);
            if(index.lists[d].size()<2)continue;
            auto list=index.lists[d];std::shuffle(list.begin(),list.end(),rng);
            const auto old=x;const auto cap=load;const auto epoch=version;
            const I64 before=cost;
            PathGuide evidence(s.count);
            evidence.released_count=std::min<int>(list.size(),2+rng()%2);evidence.release_src=d;
            std::copy_n(list.begin(),evidence.released_count,evidence.release_edges.begin());
            evidence.release_local={(d+1)%r.d,(d+2)%r.d};
            const auto move=broadlive17::propose(evidence,r,s,tree,sys,x,load,0,SearchClock::now()+std::chrono::seconds(2));
            Window parent;
            parent.n=evidence.released_count;parent.q=3;
            for(int j=0;j<parent.n;++j)parent.edge[j]=evidence.release_edges[j];
            for(int j=0;j<3;++j)parent.date[j]=(d+j)%r.d;
            Table quote{};
            auto from_open=x;
            for(int j=0;j<parent.n;++j)from_open[parent.edge[j]]=-1;
            const int all=(1<<parent.n)-1;
            for(int j=0;j<3;++j)for(int mask=0;mask<=all;++mask){
                const int day=parent.date[j];
                Matrix rows;
                if(j==0){
                    if(mask)continue;
                    rows=floyd(g,from_open,day,nullptr,0,0);
                }else rows=floyd(g,x,day,parent.edge.data(),parent.n,mask);
                I64 exact=0;bool connected=true;
                for(int k=0;k<s.count;++k){
                    for(int v=0;v<g.n;++v){
                        if(rows[s.source[k]][v]>=INF_D){connected=false;break;}
                        exact+=I64(s.weight[k])*(rows[s.source[k]][v]-tree[day*s.count+k].dist[v]);
                    }
                }
                quote[j][mask].exact=connected?exact:share17::INF;
                quote[j][mask].known=true;
            }
            const auto cached=broadlive17::propose(evidence,r,s,tree,sys,x,load,0,SearchClock::now()+std::chrono::seconds(2),&parent,&quote);
            assert(cached.n==move.n&&cached.gain==move.gain&&cached.source==move.source&&cached.to==move.to);

            ++trials;
            assert(old==x&&cap==load&&epoch==version&&cost==before);
            if(!move.n){++rejected;continue;}
            if(run%3==0) {
                assert(!broadlive17::commit(move,r,s,tree,sys,x,load,index,version,saved,TP{},stats,cost,best));
                assert(old==x&&cap==load&&epoch==version&&cost==before);
                ++forced_rollback;
            }
            assert(broadlive17::commit(move,r,s,tree,sys,x,load,index,version,saved,SearchClock::now()+std::chrono::seconds(2),stats,cost,best));
            assert(cost==before-move.gain&&move.gain>0&&best==x);++passes;
            std::vector<int> seen(r.m);
            I64 check=0;
            for(int z=0;z<r.d;++z){
                assert(load[z]==int(index.lists[z].size())&&load[z]<=r.k);
                for(int e:index.lists[z]){assert(x[e]==z);++seen[e];}
                const auto metric=floyd(g,x,z,nullptr,0,0);
                for(int i=0;i<s.count;++i){
                    I64 sum=0;
                    for(int v=0;v<g.n;++v){
                        assert(metric[s.source[i]][v]<INF_D);
                        sum+=metric[s.source[i]][v];
                    }
                    assert(sum==tree[z*s.count+i].sum);
                    check+=I64(s.weight[i])*sum;
                }
            }
            assert(cost==check&&std::all_of(seen.begin(),seen.end(),[](int i){return i==1;}));
        }
    }
    assert(passes&&forced_rollback);
    std::cout<<trials<<" uncached/cached receiver decisions identical; atomic proposals, "<<passes<<" accepted and Floyd legal; "
             <<rejected<<" rejected, "<<forced_rollback<<" forced timeouts restored every label\n";
}
