#ifndef AHC055_ARM
#define AHC055_ARM 2  // 0: matched explicit order; 1: acyclic reassignment; 2: plus reverse dependency repair
#endif
#ifndef AHC055_MILLIS
#define AHC055_MILLIS 1620
#endif
#ifndef AHC055_TRACE
#define AHC055_TRACE 0
#endif

using Owners=std::array<uint64_t,4>;
static void set_bit(Owners& v,int b) {v[b>>6]|=uint64_t(1)<<(b&63);}
static void clr_bit(Owners& v,int b) {v[b>>6]&=~(uint64_t(1)<<(b&63));}
static bool test_bit(const Owners& v,int b) {return (v[b>>6]>>(b&63))&1;}
struct DependencyOrder {
    int n;
    std::vector<Owners> arc;
    std::vector<uint8_t> cnt;
    std::vector<int> order,rank;
    Owners reached{};
    DependencyOrder(std::vector<int> ordering):n(ordering.size()),arc(n),cnt(n*n),
          order(std::move(ordering)),rank(n) {set_order();}
    void set_order() {
        for(int j=0;j<n;++j)rank[order[j]]=j;
    }
    void change(int s,int t,int inc) {
        auto& c=cnt[s*n+t];
        if(inc>0){
            if(c++==0)set_bit(arc[s],t);
        } else {
            assert(c);
            if(--c==0)clr_bit(arc[s],t);
        }
    }
    template<class Survives> bool search(int s,int t,Survives survives,int& visited){
        // For t preceding s: search from t, ignoring destinations later than s.
        // A temporary assignment adds only s->t, so edges absent in the old DAG
        // need not be examined until commit.
        reached={};
        const int limit=rank[s];
        int q[256],end=1;q[0]=t;
        set_bit(reached,t);
        for(int i=0;i<end;++i) {
            int v=q[i];++visited;
            for(int k=0;k<4;++k)for(uint64_t bits=arc[v][k]&~reached[k];bits;bits&=bits-1) {
                int u=k*64+std::countr_zero(bits);
                if(rank[u]>limit||!survives(v,u))continue;
                if(u==s)return false;
                set_bit(reached,u);q[end++]=u;
            }
        }
        return true;
    }
    void stable_after(int s,int t) {
        int low=rank[t],high=rank[s], out=low, num=0;
        int moved[256];
        for(int j=low;j<=high;++j) {
            int v=order[j];
            if(test_bit(reached,v))moved[num++]=v;
            else {order[out]=v;rank[v]=out++;}
        }
        for(int i=0;i<num;++i) {int v=moved[i];order[out]=v;rank[v]=out++;}
        assert(out==high+1&&rank[s]<rank[t]);
    }
    void swap_adjacent(int r) {
        int a=order[r],b=order[r+1];
        std::swap(order[r],order[r+1]);rank[a]=r+1;rank[b]=r;
    }
};
struct Counters {
    long long tries=0,scored=0,accepted=0,adjacent=0,backward=0,cycle=0,rebased=0;
    long long repairs=0,repair_accept=0,visits=0,normal_drops=0,restarts=0;
    long long baseline_checks=0;
};
struct DagSearch {
    const Model& m;
    int n;
    std::vector<int> assignment,values;
    std::vector<std::vector<int>> buckets,targets;
    // Short hot rows, indexing by box/physical charge slot.
    std::vector<int16_t> amount;
    std::vector<std::vector<uint16_t>> base_pref;
    DependencyOrder graph;
    RNG rng;
    Counters count;
    int size,total=0,best=0,max_touched=0;
    std::vector<int> best_alloc,best_order;
    struct Dirty {
        int box=-1, strikes=0;
        Owners weapons{};
        std::vector<int> slots;
    };
    std::array<Dirty,3> tmp;
    int nt=0;
    explicit DagSearch(const Model& m0,const std::vector<int>& order,const std::vector<int>& alloc)
        :m(m0),n(m.n),assignment(alloc),values(n),buckets(n),targets(n),
         amount(n*alloc.size()),base_pref(n),graph(order),size(alloc.size()){
        assert(n<=256);
        for(int b=0;b<n;++b) {
            buckets[b].reserve(30);
            for(int j=0;j<size;++j)amount[size*b+j]=m.damage[m.owner[j]][b];
        }
        for(auto& a:tmp)a.slots.reserve(100);
        for(int w=0;w<n;++w) {
            auto& f=targets[w];
            for(int b=0;b<n;++b)if(b!=w&&m.damage[w][b]>=2)f.push_back(b);
            std::sort(f.begin(),f.end(),[&](int a,int b){
                int da=m.damage[w][a],db=m.damage[w][b];
                // Strong overkill is useful if it opens the box in one shot;
                // lower differences are ranked after genuinely high damage.
                return std::pair(std::min(m.hardness[a],da),a)>
                    std::pair(std::min(m.hardness[b],db),b);
            });
            if(f.size()>30)f.resize(30);
        }
        load(assignment,order);
        best=total;best_order=order;best_alloc=assignment;
        rng.value=3260949371u;
    }
    int normalize(int b,std::vector<int>& p) const {
        const int H=m.hardness[b];
        const int16_t* row=&amount[size*b];
        int sum=0,j=0;
        for(int u:p) if(row[u]>1){sum+=row[u];p[j++]=u;}
        p.resize(j);
        if(sum<H)return H-sum+j;
        std::sort(p.begin(),p.end(),[&](int a,int b){
            return row[a]>row[b]||(row[a]==row[b]&&a>b);
        });
        int rem=H, k=0;
        while(k<j&&rem>1)rem-=row[p[k++]];
        p.resize(k);
        return k+std::max(0,rem);
    }
    void load(const std::vector<int>& a,const std::vector<int>& o){
        graph.order=o;graph.set_order();
        std::fill(graph.arc.begin(),graph.arc.end(),Owners{});
        std::fill(graph.cnt.begin(),graph.cnt.end(),uint8_t(0));
        for(auto& g:buckets)g.clear();
        for(int s=0;s<size;++s)if(a[s]>=0)buckets[a[s]].push_back(s);
        std::fill(assignment.begin(),assignment.end(),-1);
        total=0;
        for(int b=0;b<n;++b){
            total+=values[b]=normalize(b,buckets[b]);
            for(int j:buckets[b]) {
                assignment[j]=b;
                int w=m.owner[j];assert(graph.rank[w]<graph.rank[b]);
                graph.change(w,b,1);
            }
        }
    }
    Dirty& edit(int id) {
        assert(id>=0&&id<n);
        for(int k=0;k<nt;++k)if(tmp[k].box==id)return tmp[k];
        assert(nt<int(tmp.size()));
        auto& v=tmp[nt++];v.box=id;v.slots=buckets[id];return v;
    }
    int calc(){
        int gain=0;max_touched=std::max(max_touched,nt);
        for(int k=0;k<nt;++k){
            auto& v=tmp[k];v.strikes=normalize(v.box,v.slots);
            gain+=values[v.box]-v.strikes;v.weapons={};
            for(int j:v.slots)set_bit(v.weapons,m.owner[j]);
        }
        return gain;
    }
    bool surviving(int u,int v) const {
        for(int k=0;k<nt;++k)if(tmp[k].box==v)return test_bit(tmp[k].weapons,u);
        return true;
    }
    bool accepts(int gain,double temp){
        // True attack count; no surrogate used for the acceptance.
        return gain>=0||rng.unit()<std::exp(gain/temp);
    }
    void commit(int gain) {
        // Remove everything touched first, then install atomically. No other
        // part of the modeled proof/score changes during a rejected proposal.
        for(int k=0;k<nt;++k){
            auto& d=tmp[k];
            for(int j:buckets[d.box]){
                graph.change(m.owner[j],d.box,-1);assignment[j]=-1;
            }
            count.normal_drops+=int(buckets[d.box].size())-int(d.slots.size());
        }
        for(int k=0;k<nt;++k){
            auto& d=tmp[k];
            buckets[d.box].swap(d.slots);
            for(int j:buckets[d.box]){
                graph.change(m.owner[j],d.box,1);assignment[j]=d.box;
            }
            values[d.box]=d.strikes;
        }
        total-=gain;++count.accepted;
        if(total<best){best=total;best_order=graph.order;best_alloc=assignment;}
    }
    bool adjacent(int r,double temp){
        nt=0;
        int a=graph.order[r],b=graph.order[r+1];
        if(!graph.cnt[a*n+b]){graph.swap_adjacent(r);++count.adjacent;return true;}
        auto& dest=edit(b).slots;
        std::erase_if(dest,[&](int j){return m.owner[j]==a;});
        int gain=calc();++count.scored;
        if(!accepts(gain,temp))return false;
        graph.swap_adjacent(r);
        ++count.adjacent;commit(gain);return true;
    }
    bool move(int j,int to,int mode,double temp) {
        nt=0;
        const int from=assignment[j],w=m.owner[j];
        if(from==to || w==to || (to>=0&&m.damage[w][to]<2))return false;
        const bool reversed=to>=0&&graph.rank[w]>=graph.rank[to];
        if(reversed&&mode==0)return false;
        if(from>=0) {
            auto& at=edit(from).slots;
            auto it=std::find(at.begin(),at.end(),j);
            assert(it!=at.end());
            *it=at.back();at.pop_back();
        }
        if(to>=0)edit(to).slots.push_back(j);
        const bool repair=mode>=2&&reversed&&graph.cnt[to*n+w]!=0;
        if(reversed)++count.backward;
        if(repair) {
            ++count.repairs;
            // The old direct reverse edge can be a multi-charge bundle.
            // Release it in the same proposal, score w/b/from together.
            auto& old=edit(w).slots;
            std::erase_if(old,[&](int s){return m.owner[s]==to;});
        }
        const int gain=calc();++count.scored;
        if(to>=0) {
            // If the attachment was normalized away, this is not the desired
            // unlock move. Do not accidentally commit only the released bundle.
            bool found=false;
            for(int k=0;k<nt;++k)if(tmp[k].box==to)
                found=std::find(tmp[k].slots.begin(),tmp[k].slots.end(),j)!=tmp[k].slots.end();
            if(!found)return false;
        }
        if(!accepts(gain,temp))return false;
        if(reversed) {
            int visited=0;
            bool acyclic=graph.search(w,to,[&](int a,int b){return surviving(a,b);},visited);
            count.visits+=visited;
            if(!acyclic){++count.cycle;return false;}
            graph.stable_after(w,to);++count.rebased;count.repair_accept+=repair;
        }
        commit(gain);
        return true;
    }
    bool verify() const {
        int sum=0;
        std::vector<int> a(size,-1);
        std::vector<int> multiplicity(n*n);
        for(int b=0;b<n;++b){
            if(graph.order[graph.rank[b]]!=b)return false;
            auto q=buckets[b];
            sum+=normalize(b,q);
            if(q!=buckets[b]){
                auto s=buckets[b];std::sort(q.begin(),q.end());std::sort(s.begin(),s.end());
                if(q!=s)return false;
            }
            if(m.strikes(b,buckets[b])!=values[b])return false;
            for(int j:buckets[b]){
                if(a[j]>=0||graph.rank[m.owner[j]]>=graph.rank[b])return false;
                a[j]=b;++multiplicity[m.owner[j]*n+b];
            }
        }
        if(sum!=total||a!=assignment)return false;
        for(int u=0;u<n;++u)for(int v=0;v<n;++v)
            if(multiplicity[u*n+v]!=graph.cnt[u*n+v]||
                (multiplicity[u*n+v]>0)!=test_bit(graph.arc[u],v))return false;
        return true;
    }
    int pick(int w,bool any){
        auto& f=targets[w];
        int later=n-1-graph.rank[w];
        if(!later&&!any)return -2;
        if(f.size()>0) {
            for(int i=0;i<4;++i){
                unsigned x=rng.next()%f.size(),y=rng.next()%f.size();
                int v=f[std::min(x,y)];
                if(any||graph.rank[v]>graph.rank[w])return v;
            }
        }
        if(any)return rng.next()%n;
        return graph.order[graph.rank[w]+1+rng.next()%later];
    }
    void run(Clock::time_point deadline,int mode,int max_steps=-1){
        constexpr int block=240000;
        double temp=3.9;
        for(int i=0;max_steps<0||i<max_steps;++i) {
            if((i&255)==0&&Clock::now()>=deadline)break;
            int phase=i%block;
            if((phase&255)==0){
                temp=(i<block?4.2:2.6)*std::exp(-4.65*phase/block);
                if(!phase&&i) {load(best_alloc,best_order);++count.restarts;}
            }
            ++count.tries;
            if(i%8==0){adjacent(rng.next()%(n-1),temp);continue;}
            int j=rng.next()%size,w=m.owner[j],to=-1;
            auto f=rng.next()%32;
            if(f>1) {
                // The explicit-order arm spends exactly these opportunities on
                // a valid forward placement instead of wasting them on rejects.
                const bool any=mode>0 && f>=23;
                to=pick(w,any);if(to<0)continue;
            }
            move(j,to,mode,temp);
        }
    }
};

static int solve055(Clock::time_point begin) {
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    const auto deadline=begin+std::chrono::milliseconds(AHC055_MILLIS);
    Model model;model.read();
    std::vector<int> alloc(model.owner.size(),-1);
    auto order=model.greedy(alloc);
    model.improve(order,alloc,deadline);
    model.improve(order,alloc,deadline,true,true);
    DagSearch state(model,order,alloc);
    const int warm=state.total;
    state.run(deadline,AHC055_ARM);
    auto result=model.commands(state.best_order,state.best_alloc);
    assert(int(result.size())==state.best);
    for(auto [w,b]:result)std::cout<<w<<' '<<b<<'\n';
    const long long score=std::accumulate(model.hardness.begin(),model.hardness.end(),1LL)-result.size();
    if(AHC055_TRACE) {
        const auto& c=state.count;
        std::cerr<<"Diag "<<warm<<' '<<c.tries<<' '<<c.scored<<' '<<c.accepted<<' '<<c.adjacent
            <<' '<<c.backward<<' '<<c.cycle<<' '<<c.rebased<<' '<<c.repairs<<' '<<c.repair_accept
            <<' '<<c.visits<<' '<<c.restarts<<' '<<state.max_touched<<'\n';
    }
    std::cerr<<"Model = "<<score<<'\n';
    return 0;
}
