#ifndef AHC017_ARM
#define AHC017_ARM 2
#endif
#ifndef AHC017_RATE
#define AHC017_RATE 11
#endif
#ifndef AHC017_COMPOUND_START_MS
#define AHC017_COMPOUND_START_MS 550
#endif
#ifndef AHC017_PROBES
#define AHC017_PROBES 18
#endif
namespace bundle17 {
struct Set {
    int count=0;
    int a[4],old[4],next[4];
    void add(int e,int u,int v){assert(count<4&&u!=v);a[count]=e;old[count]=u;next[count]=v;++count;}
    bool has(int e)const{return std::find(a,a+count,e)!=a+count;}
    void apply(std::vector<int>& x)const{for(int i=0;i<count;++i)x[a[i]]=next[i];}
    void undo(std::vector<int>& x)const{for(int i=0;i<count;++i)x[a[i]]=old[i];}
};
struct Bucket {
    std::vector<std::vector<int>> lists;
    std::vector<int> pos;
    explicit Bucket(int d,const std::vector<int>& dates):lists(d),pos(dates.size()){
        for(int e=0;e<int(dates.size());++e){pos[e]=lists[dates[e]].size();lists[dates[e]].push_back(e);}
    }
    void move(const Set& p){
        for(int k=0;k<p.count;++k){
            const int e=p.a[k],u=p.old[k],v=p.next[k];auto& x=lists[u];auto& y=lists[v];
            assert(x[pos[e]]==e);
            int last=x.back();
            x[pos[e]]=last;pos[last]=pos[e];x.pop_back();
            pos[e]=y.size();y.push_back(e);
        }
    }
    int random(int d,SearchRng& rng)const{
        const auto& b=lists[d];
        return b.empty()?-1:b[rng.next()%b.size()];
    }
};
struct Cut {
    int lo=0,hi=0;
    bool contains(int t)const{return lo<=t&&t<hi;}
};
void update(Distances& sys,const Tree& old,int day,const int* opens,int nopen,const int* closes,int nclose,
                  Patch& p,UpdateStats& stat) {
    if(nopen<=1&&nclose<=1){
        sys.update(old,day,nopen?opens[0]:-1,nclose?closes[0]:-1,p,stat);
        return;
    }
    const Graph& g=sys.g;
    ++stat.calls;p.changed=false;p.connected=true;p.sum=old.sum;
    Cut cuts[4];int count=0;
    for(int i=0;i<nclose;++i){
        const int e=closes[i];const auto a=g.e[e];
        const int v=old.parent[a.a]==e?a.a:(old.parent[a.b]==e?a.b:-1);
        if(v>=0)cuts[count++]={old.tin[v],old.tout[v]};
    }
    if(count==0){
        bool change=false;
        for(int i=0;i<nopen;++i){
            const auto a=g.e[opens[i]];
            change|=std::abs(old.dist[a.a]-old.dist[a.b])>a.w;
        }
        if(!change){++stat.skips;return;}
        ++stat.add_only;
    }
    p.changed=true;
    std::copy_n(old.dist,g.n,p.dist);std::copy_n(old.parent,g.n,p.parent);
    sys.heap.reset();
    if(count){
        ++stat.subtrees;
        std::sort(cuts,cuts+count,[](const Cut& a,const Cut& b){return a.lo<b.lo;});
        int leave=1;
        for(int i=1;i<count;++i){
            if(cuts[leave-1].hi>=cuts[i].lo)cuts[leave-1].hi=std::max(cuts[leave-1].hi,cuts[i].hi);
            else cuts[leave++]=cuts[i];
        }
        for(int j=0;j<leave;++j){
            const auto c=cuts[j];stat.invalid+=c.hi-c.lo;
            for(int i=c.lo;i<c.hi;++i){
                int v=old.order[i];p.dist[v]=INF_D;p.parent[v]=-1;
            }
        }
        for(int j=0;j<leave;++j){
            const auto c=cuts[j];
            for(int i=c.lo;i<c.hi;++i){
                const int v=old.order[i];
                int best=INF_D,id=-1;
                for(int e=g.off[v];e<g.off[v+1];++e){
                    const auto a=g.adj[e];
                    if(sys.days[a.id]==day)continue;
                    const int ti=old.tin[a.to];
                    bool gone=false;
                    for(int k=0;k<leave;++k)gone|=cuts[k].contains(ti);
                    if(!gone&&old.dist[a.to]+a.w<best){best=old.dist[a.to]+a.w;id=a.id;}
                }
                if(id>=0){p.dist[v]=best;p.parent[v]=id;sys.heap.put({best,v});}
            }
        }
    }
    for(int i=0;i<nopen;++i){
        int e=opens[i];const auto a=g.e[e];
        if(p.dist[a.a]+a.w<p.dist[a.b]){
            p.dist[a.b]=p.dist[a.a]+a.w;p.parent[a.b]=e;sys.heap.put({p.dist[a.b],a.b});
        } else if(p.dist[a.b]+a.w<p.dist[a.a]){
            p.dist[a.a]=p.dist[a.b]+a.w;p.parent[a.a]=e;sys.heap.put({p.dist[a.a],a.a});
        }
    }
    sys.spread(day,p.dist,p.parent,&stat.pops);
    p.sum=0;
    for(int v=0;v<g.n;++v){p.sum+=p.dist[v];p.connected&=p.dist[v]!=INF_D;}
    stat.unreachable+=!p.connected;
}
struct Stats {
    int single=0,multiple=0,improved=0,compensated=0,priced=0,shadow=0,exact2=0,maybe=0;
    I64 gain=0,starting=0,ending=0;
};
struct Trace {
    int a,b;
    I64 side[2]{},total=0;
    bool ok=true;
};
int view_dist(const Tree& g,const Patch& p,int x){return p.changed?p.dist[x]:g.dist[x];}
int view_edge(const Tree& g,const Patch& p,int x){return p.changed?p.parent[x]:g.parent[x];}
static Set suggest(const Graph& g,const Sites& sources,const std::vector<Tree>& cache,
                   const std::vector<Patch>& patches,const Bucket& bucket,const Set& s,
                   const Trace& evaluated,SearchRng& rng,Stats& st,int arm) {
    assert(s.count==2);
    const int n=sources.count;
    const bool b_hot=evaluated.side[1]>evaluated.side[0];
    const int j=b_hot?1:0,d=j?evaluated.b:evaluated.a,u=j?evaluated.a:evaluated.b;
    int reopen=-1,exchange=-1;
    I64 best=0;
    if(arm==1){
        // Same pool and same four-edge exchange, but no routing information.
        reopen=bucket.random(d,rng);exchange=bucket.random(u,rng);
    }else{
        // Open an edge that jumps down the actual temporary distance gradient
        // on the worse day. Opening along a shortest-path inequality violation
        // improves this source; the combined objective still needs exact replay.
        const int wanted=AHC017_PROBES,bucket_len=bucket.lists[d].size();
        const int start=rng.next()%std::max(1,bucket_len);
        for(int i=0;i<std::min(wanted,bucket_len);++i){
            const int e=bucket.lists[d][(i+start)%bucket_len];
            if(s.has(e))continue;
            const Edge x=g.e[e];I64 predicted=0;
            for(int k=0;k<n;++k){
                const Tree& t=cache[d*n+k];
                const Patch& p=patches[2*k+j];
                const int da=view_dist(t,p,x.a),db=view_dist(t,p,x.b);
                const int dif=std::abs(da-db)-x.w;
                if(dif>0)predicted+=I64(sources.weight[k])*(dif+1000);
            }
            if(predicted>best){best=predicted;reopen=e;}
            ++st.priced;
        }
        if(reopen<0)return {};
        I64 penalty=std::numeric_limits<I64>::max();
        const int other_len=bucket.lists[u].size(),other_start=rng.next()%std::max(1,other_len);
        for(int i=0;i<std::min(wanted,other_len);++i){
            const int e=bucket.lists[u][(i+other_start)%other_len];
            if(s.has(e))continue;
            const Edge x=g.e[e];I64 estimated_close=0,other_open=0;
            for(int k=0;k<n;++k){
                const Tree& t=cache[d*n+k];const Patch& p=patches[2*k+j];
                const int va=view_edge(t,p,x.a),vb=view_edge(t,p,x.b);
                if(va==e||vb==e) {
                    const int child=va==e?x.a:x.b;
                    const int weight=std::max(1,t.tout[child]-t.tin[child]);
                    estimated_close+=I64(sources.weight[k])*std::min(16,weight);
                }
                const Tree& t2=cache[u*n+k];const Patch& p2=patches[2*k+(1-j)];
                const int dist=std::abs(view_dist(t2,p2,x.a)-view_dist(t2,p2,x.b))-x.w;
                other_open+=I64(sources.weight[k])*std::max(0,dist);
            }
            const I64 mix=estimated_close*45000-other_open;
            if(mix<penalty){penalty=mix;exchange=e;}
        }
    }
    if(reopen<0||exchange<0||s.has(reopen)||s.has(exchange))return {};
    Set out=s;out.add(reopen,d,u);out.add(exchange,u,d);
    return out;
}
std::vector<int> search(Roads& r,const Graph& g,const Sites& sites,const std::vector<int>& start,
                           TP stop,SearchStats& stat,Stats& log) {
    std::vector<int> x=start,best=start;
    std::vector<int> load(r.d);for(int d:x)++load[d];
    Bucket slot(r.d,x);
    const int n=sites.count;
    std::vector<Tree> cache(r.d*n);
    std::vector<Patch> patch(2*n);
    Distances dist(g,x);
    for(int d=0;d<r.d;++d)for(int i=0;i<n;++i){
        if(SearchClock::now()>=stop||!dist.initialize(cache[d*n+i],sites.source[i],d))return start;
        stat.sampled_before+=I64(sites.weight[i])*cache[d*n+i].sum;
    }
    const auto complex_after=SearchClock::now()+std::chrono::milliseconds(AHC017_COMPOUND_START_MS);
    I64 cost=stat.sampled_before;log.starting=cost;
    SearchRng rng{0x7889eb8f20d16ec3ULL};SearchRng ideas{0x1c7daa81af90e667ULL};
    auto check=[&](const Set& p,int da,int db){
        int old[2][4],fresh[2][4],num_old[2]{},num_new[2]{};
        const int cd[2]{da,db};
        for(int k=0;k<p.count;++k){
            const int m=p.old[k]==da?0:1,t=1-m;
            assert(cd[m]==p.old[k]&&cd[t]==p.next[k]);
            old[m][num_old[m]++]=p.a[k];fresh[t][num_new[t]++]=p.a[k];
        }
        Trace tr{da,db};
        p.apply(x);
        for(int i=0;i<n&&tr.ok;++i)for(int j=0;j<2;++j){
            const auto& tree=cache[cd[j]*n+i];auto& answer=patch[2*i+j];
            update(dist,tree,cd[j],old[j],num_old[j],fresh[j],num_new[j],answer,stat.update);
            if(!answer.connected){tr.ok=false;break;}
            tr.side[j]+=I64(sites.weight[i])*(answer.sum-tree.sum);
        }
        tr.total=tr.side[0]+tr.side[1];
        return tr;
    };
    auto accept=[&](const Set& s,const Trace& tr) {
        slot.move(s);
        for(int i=0;i<s.count;++i){--load[s.old[i]];++load[s.next[i]];}
        for(int i=0;i<n;++i){
            dist.commit(cache[tr.a*n+i],patch[2*i]);
            dist.commit(cache[tr.b*n+i],patch[2*i+1]);
        }
        ++stat.accepted;cost+=tr.total;
        if(tr.total<0)best=x;
    };
    bool late=false;
    for(;SearchClock::now()<stop;){
        if((stat.proposals&127)==0)late=SearchClock::now()>=complex_after;
        Proposal p=propose(x,load,r,rng);++stat.proposals;
        if(p.da==p.db)continue;
        Set small;
        small.add(p.a,p.da,p.db);
        if(p.swap)small.add(p.b,p.db,p.da);
        Trace val=check(small,p.da,p.db);
        ++stat.checked;++log.single;
        if(val.ok&&(val.total<0||(val.total==0&&(rng.next()&3)==0))){
            accept(small,val);continue;
        }
        if(!val.ok)++stat.bad;
        small.undo(x);
        if(AHC017_ARM==0||!late||!p.swap||!val.ok||(ideas.next()%AHC017_RATE)!=0)continue;
        auto complex=suggest(g,sites,cache,patch,slot,small,val,ideas,log,AHC017_ARM);
        if(!complex.count)continue;
        ++log.multiple;++log.maybe;++stat.checked;
        const auto res=check(complex,p.da,p.db);
        if(!res.ok||res.total>=0){
            if(!res.ok)++stat.bad;
            complex.undo(x);
            continue;
        }
        log.gain-=res.total;++log.compensated;
        accept(complex,res);
    }
    stat.sampled_after=log.ending=cost;
    return best;
}
}
