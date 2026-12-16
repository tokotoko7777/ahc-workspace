#ifndef AHC017_MONOTONE
#define AHC017_MONOTONE 0
#endif
#ifndef AHC017_BUILD_ONLY
#define AHC017_BUILD_ONLY 0
#endif
namespace monotone17 {
struct Stats {int placed=0,choices=0,illegal=0,partial=0,fallback=0,compare=0,selected=0;I64 old_value=0,new_value=0;} stat;
// Each day is an independently shrinking connected open graph. Once an edge
// gets its day it never opens anywhere until the downstream full-size search.
std::vector<int> build(const Roads& r,const Graph& g,const Sites& samples,TP until){
    constexpr int nr=8;
    std::array<int,nr> root{},weight{};
    for(int i=0;i<nr;++i){const int j=(i*samples.count)/nr;root[i]=samples.source[j];weight[i]=samples.weight[j];}
    std::vector<int> colors(r.m,-1),loads(r.d,0),order(r.m),day_order(r.d);
    std::iota(order.begin(),order.end(),0);
    Distances work(g,colors);
    std::vector<Tree> table(r.d*nr);
    for(int i=0;i<nr;++i){if(!work.initialize(table[i],root[i],0))return {};for(int d=1;d<r.d;++d)table[d*nr+i]=table[i];}
    auto damage=[&](int e,int day,bool rank){
        const auto q=g.e[e];I64 value=0;
        for(int i=0;i<nr;++i){
            const auto& t=table[day*nr+i];
            int v=t.parent[q.a]==e?q.a:t.parent[q.b]==e?q.b:-1;
            if(v<0)continue;
            const I64 count=t.tout[v]-t.tin[v];
            if(rank||AHC017_MONOTONE>=2){
                int alt=INF_D;
                for(int z=g.off[v];z<g.off[v+1];++z){
                    auto a=g.adj[z];
                    if(a.id!=e&&colors[a.id]!=day&&
                       (t.tin[a.to]<t.tin[v]||t.tin[a.to]>=t.tout[v]))
                        alt=std::min(alt,t.dist[a.to]+a.w);
                }
                const int proxy=alt>=INF_D?20'000:std::min(20'000,alt-t.dist[v]);
                value+=(proxy+1)*count*weight[i];
            }else value+=count*weight[i];
        }
        return value;
    };
    std::vector<I64> priority(r.m),risk(r.d);
    for(int e=0;e<r.m;++e)priority[e]=damage(e,0,true);
    std::sort(order.begin(),order.end(),[&](int a,int b){return std::pair(priority[a],a)>std::pair(priority[b],b);});
    std::array<::Patch,nr> test{},best{};
    UpdateStats updates;
    const int cap=std::min(r.k,(r.m+r.d-1)/r.d+std::max(2,(r.m/r.d)/14));
    for(int e:order){
        if(SearchClock::now()>=until)return {};
        const int soft=AHC017_MONOTONE>=3?cap:r.k;
        int bestday=-1;I64 bestloss=std::numeric_limits<I64>::max();
        int count=0;
        for(int d=0;d<r.d;++d)if(loads[d]<soft){
            risk[d]=damage(e,d,false);
            day_order[count++]=d;
        }
        std::sort(day_order.begin(),day_order.begin()+count,[&](int a,int b){
            // Exact loss arbitrates near alternatives. Load breaks ties
            // and ensures initially interchangeable empty days get used.
            return std::tuple(risk[a],loads[a],a)<std::tuple(risk[b],loads[b],b);
        });
        for(int q=0;q<count;++q){
            if(q>=2&&bestday>=0)break;
            if(SearchClock::now()>=until)return {};
            const int d=day_order[q];colors[e]=d;++stat.choices;
            I64 delta=0;bool valid=true;
            for(int i=0;i<nr;++i){
                auto& t=table[d*nr+i];
                sparse17::ledger(work,t,d,-1,e,test[i],updates);
                if(!test[i].connected){++stat.illegal;valid=false;break;}
                delta+=I64(weight[i])*(test[i].sum-t.sum);
                if(delta>bestloss){++stat.partial;valid=false;break;}
            }
            if(valid&&(bestday<0||std::pair(delta,loads[d])<std::pair(bestloss,loads[bestday]))){
                bestloss=delta;bestday=d;test.swap(best);
                if(bestloss==0)break;
            }
        }
        if(bestday<0)return {};
        colors[e]=bestday;++loads[bestday];++stat.placed;
        for(int i=0;i<nr;++i)work.commit(table[bestday*nr+i],best[i]);
    }
    return colors;
}
std::vector<int> select(const Graph& g,const Sites& train,const std::vector<int>& old,
    const std::vector<int>& candidate,TP until){
    if(candidate.empty()){++stat.fallback;return old;}
    if(AHC017_BUILD_ONLY){++stat.selected;return candidate;}
    if(old==candidate)return old;
    Distances a(g,old),b(g,candidate);
    std::vector<int> ids;
    for(int i=0;i<g.n;++i)if(!train.taken[i])ids.push_back(i);
    SearchRng rng{0x19538ba30fc41ae8ull};
    for(int k=0;k<int(ids.size())&&k<8&&SearchClock::now()<until;++k){
        std::swap(ids[k],ids[k+rng.next()%(int(ids.size())-k)]);
        const int root=ids[k];I64 x=0,y=0;bool ok=true;
        for(int d=0;d<g.d;++d){
            if(SearchClock::now()>=until){ok=false;break;}
            x+=a.full_sum(root,d);y+=b.full_sum(root,d);
        }
        if(!ok)break;
        stat.old_value+=x;stat.new_value+=y;++stat.compare;
    }
    if(stat.compare>=4&&stat.new_value<stat.old_value){++stat.selected;return candidate;}
    return old;
}
}
