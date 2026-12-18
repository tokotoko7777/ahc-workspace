// AHC045 early re-cut of already observed induced trees; no oracle calls.
namespace early_recut045 {
using Clock=certified_mst::Clock;
using G=std::vector<std::vector<int>>;
using U=uint32_t;
static int first(U m){return std::countr_zero(m);}
static bool has(U mask,int i){return (mask>>i)&1u;}
struct Pick{
    float priority=0,pred_delta=0;
    int fresh=0,qid=0;
    std::vector<int> dest;
    G next;
    std::vector<Edges> proof;
    Edges removed;
};
static int run(Model& m,G& g,std::vector<Edges>& known){
    const auto began=Clock::now();
    const auto end=std::min(began+std::chrono::milliseconds(11),m.stop-std::chrono::milliseconds(390));
    if(m.qf_tape.empty()||Clock::now()>=end)return 0;
    std::vector<int> owner(m.n);
    for(int z=0;z<m.m;++z)for(int v:g[z])owner[v]=z;
    std::vector<unsigned char> certified(m.m),locked(m.m);
    for(int z=0;z<m.m;++z)certified[z]=!known[z].empty();
    // Count actual saved fallbacks, not groups passive certification
    // would already save via a different answered question.
    std::vector<int> nodes(m.m),inner(m.m),touched;
    for(const auto& q:m.qf_tape){
        touched.clear();
        for(int v:q.cities){int o=owner[v];if(!nodes[o]++)touched.push_back(o);}
        for(auto [a,b]:q.tree)if(owner[a]==owner[b])++inner[owner[a]];
        for(int o:touched){
            if(nodes[o]==int(g[o].size())&&inner[o]+1==nodes[o])certified[o]=1;
            nodes[o]=inner[o]=0;
        }
    }
    std::vector<float> current(m.m,-1);
    auto estimate=[&](int o){
        if(current[o]>=0)return current[o];
        if(!known[o].empty()){
            float x=0;for(auto [a,b]:known[o])x+=m.length(a,b);
            return current[o]=x;
        }
        return current[o]=float(m.mst(g[o],false).first);
    };
    int windows=0,connected=0,cuts=0,qual=0,applied=0,qgain=0;
    float predgain=0;
    for(const auto& q:m.qf_tape){
        if(Clock::now()>=end||cuts>=36000||applied>=40)break;
        ++windows;
        const int n=q.cities.size();assert(n>=3&&n<=15);
        std::array<int,15> ca{},cb{},o{};
        std::array<U,15> gm{};
        std::vector<int> ids;
        for(int i=0;i<n;++i){
            int h=owner[q.cities[i]],j=0;
            while(j<(int)ids.size()&&ids[j]!=h)++j;
            if(j==(int)ids.size())ids.push_back(h);
            gm[j]|=1u<<i;o[i]=j;
        }
        for(int j=0;j<n-1;++j){
            auto [a,b]=q.tree[j];int u=0,v=0;
            while(q.cities[u]!=a)++u;
            while(q.cities[v]!=b)++v;
            ca[j]=u;cb[j]=v;
        }
        std::vector<int> full;
        for(int j=0;j<(int)ids.size();++j){
            if(!locked[ids[j]]&&std::popcount(gm[j])==int(g[ids[j]].size()))full.push_back(j);
        }
        if(full.size()<2)continue;
        Pick best;
        std::array<int,4> pi{};
        auto assess=[&](int k,U inside){
            if(k<2||std::popcount(inside)<=k)return;
            U tree=0,cr=0;std::array<int,15> label{};
            label.fill(-1);
            for(int i=0;i<k;++i)label[pi[i]]=i;
            float sum=0.0f;
            std::array<float,15> edge_cost{};
            for(int e=0;e<n-1;++e)if(has(inside,ca[e])&&has(inside,cb[e])){
                tree|=1u<<e;if(o[ca[e]]!=o[cb[e]])cr|=1u<<e;
                const float w=m.length(q.cities[ca[e]],q.cities[cb[e]]);
                sum+=w;edge_cost[e]=w;
            }
            if(std::popcount(tree)+1!=std::popcount(inside)||std::popcount(cr)<k-1)return;
            ++connected;
            float old=0;
            int useq=0;
            std::array<int,4> size{},ordered{};
            for(int i=0;i<k;++i){
                int h=ids[pi[i]];size[i]=std::popcount(gm[pi[i]]);
                old+=estimate(h);
                useq+=size[i]>=3&&!certified[h];
            }
            ordered=size;std::sort(ordered.begin(),ordered.begin()+k);
            auto enumerate=[&](auto&& self,U avail,U removed,float savings,std::array<int,4> col,int need)->void{
                if(need==0){
                    ++cuts;
                    if(cuts>36000||((cuts&127)==0&&Clock::now()>=end))return;
                    const float gain=old-(sum-savings);
                    if(gain<-.01f||(gain<=.01f&&useq==0))return;
                    const float value=std::max(0.0f,gain)+.08f*m.width*useq;
                    if(value<=best.priority)return;
                    // Remaining forest components, determined using the exact
                    // oracle tree; compare all quotas (including singletons).
                    std::array<U,15> adj{};
                    for(U e=tree^removed;e;e&=e-1){
                        auto u=ca[first(e)],v=cb[first(e)];
                        adj[u]|=1u<<v;adj[v]|=1u<<u;
                    }
                    std::array<U,4> comps{};
                    std::array<int,4> lengths{};
                    U free=inside;int count=0;
                    while(free){
                        U wave=1u<<first(free),reach=wave;
                        while(wave){int u=first(wave);wave&=wave-1;U nxt=adj[u]&~reach;reach|=nxt;wave|=nxt;}
                        assert(count<k);
                        comps[count]=reach;lengths[count++]=std::popcount(reach);
                        free^=reach;
                    }
                    assert(count==k);
                    auto sz=lengths;std::sort(sz.begin(),sz.begin()+k);
                    if(sz!=ordered)return;
                    std::array<int,4> map{};map.fill(-1);
                    U unclaimed=(1u<<k)-1;
                    for(int i=0;i<k;++i)for(int j=0;j<k;++j)
                        if(comps[j]==gm[pi[i]]){map[i]=j;unclaimed^=1u<<j;break;}
                    if(!unclaimed)return;
                    for(int i=0;i<k;++i)if(map[i]<0){
                        int pick=-1,best_overlap=-1;
                        for(U z=unclaimed;z;z&=z-1){
                            int j=first(z),ov=std::popcount(comps[j]&gm[pi[i]]);
                            if(lengths[j]==size[i]&&ov>best_overlap)pick=j,best_overlap=ov;
                        }
                        assert(pick>=0);map[i]=pick;unclaimed^=1u<<pick;
                    }
                    ++qual;
                    best={};
                    best.priority=value;best.pred_delta=gain;best.fresh=useq;best.qid=q.id;
                    for(int i=0;i<k;++i){
                        best.dest.push_back(ids[pi[i]]);
                        const U cur=comps[map[i]];
                        std::vector<int> out;
                        for(U z=cur;z;z&=z-1)out.push_back(q.cities[first(z)]);
                        std::sort(out.begin(),out.end());
                        best.next.push_back(std::move(out));
                        Edges T;
                        for(U z=tree^removed;z;z&=z-1){
                            int e=first(z);if(has(cur,ca[e])){assert(has(cur,cb[e]));T.push_back(q.tree[e]);}
                        }
                        assert(T.size()+1==best.next.back().size());
                        best.proof.push_back(std::move(T));
                    }
                    for(U z=removed;z;z&=z-1)best.removed.push_back(q.tree[first(z)]);
                    return;
                }
                while(avail&&std::popcount(avail)>=need&&cuts<=36000){
                    const int e=first(avail);avail&=avail-1;
                    const int a=col[label[o[ca[e]]]],b=col[label[o[cb[e]]]];
                    if(a==b)continue;
                    auto next=col;
                    for(int i=0;i<k;++i)if(next[i]==b)next[i]=a;
                    self(self,avail,removed|(1u<<e),savings+edge_cost[e],next,need-1);
                }
            };
            enumerate(enumerate,cr,0,0.0f,{0,1,2,3},k-1);
        };
        auto choose=[&](auto&&self,int start,int k,U inside)->void{
            if(cuts>=36000||Clock::now()>=end)return;
            assess(k,inside);
            if(k==4)return;
            for(int i=start;i<int(full.size());++i){
                pi[k]=full[i];self(self,i+1,k+1,inside|gm[pi[k]]);
            }
        };
        choose(choose,0,0,0);
        if(best.dest.empty())continue;
#ifdef EARLY_RECUT_DIAG
        std::cerr<<"ER_ACCEPT "<<best.qid<<' '<<best.dest.size();
        for(int z:best.dest)std::cerr<<' '<<z<<':'<<g[z].size();
        for(int z:best.dest)for(int v:g[z])std::cerr<<' '<<v;
        for(const auto& z:best.next)for(int v:z)std::cerr<<' '<<v;
        for(auto [a,b]:best.removed)std::cerr<<' '<<a<<' '<<b;
        std::cerr<<'\n';
#endif
        ++applied;qgain+=best.fresh;predgain+=best.pred_delta;
        for(int i=0;i<(int)best.dest.size();++i){
            const int z=best.dest[i];
            // Leave the shadow's external state untouched. Its temporary
            // accepted group slots also lock, matching overlap work.
            locked[z]=1;
            if constexpr(EARLY_RECUT_MODE==1){
                g[z]=std::move(best.next[i]);
                known[z]=std::move(best.proof[i]);
                for(int v:g[z])owner[v]=z;
            }
        }
    }
    const auto elapsed=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-began).count();
#ifdef EARLY_RECUT_DIAG
    std::cerr<<"EARLYRECUT "<<windows<<' '<<connected<<' '<<cuts<<' '<<qual<<' '<<applied<<' '<<qgain<<' '<<predgain<<' '<<elapsed<<'\n';
#endif
    return std::min(16,int((elapsed+999)/1000));
}
} // namespace early_recut045

