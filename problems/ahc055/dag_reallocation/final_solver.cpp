#pragma GCC optimize("O3")
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <numeric>
#include <tuple>
#include <utility>
#include <vector>

using Clock=std::chrono::steady_clock;
struct RNG {
    uint32_t value=552883;
    uint32_t next() {
        value^=value<<13;value^=value>>17;value^=value<<5;
        return value;
    }
    double unit() {return (next()+.5)/4294967296.;}
};
struct Model {
    int n;
    std::vector<int> hardness,capacity,owner,begin;
    std::vector<std::vector<int>> damage,pref;
    void read() {
        std::cin>>n;
        hardness.resize(n);capacity.resize(n);
        for(int& a:hardness) std::cin>>a;
        begin.resize(n);
        for(int w=0;w<n;++w) {
            std::cin>>capacity[w];
            begin[w]=owner.size();
            for(int j=0;j<capacity[w];++j) owner.push_back(w);
        }
        damage.assign(n,std::vector<int>(n));
        for(auto& row:damage) for(int& a:row) std::cin>>a;
        pref.assign(n,std::vector<int>(n));
        for(int b=0;b<n;++b) {
            std::iota(pref[b].begin(),pref[b].end(),0);
            std::stable_sort(pref[b].begin(),pref[b].end(),[&](int a,int c) {
                return damage[a][b]>damage[c][b];
            });
        }
    }
    std::vector<int> greedy(std::vector<int>& allocation) const {
        std::vector<int> order,charge(n,-1);
        std::vector<int> quality(n);
        for(int i=0;i<n;++i) {
            auto row=damage[i];
            std::nth_element(row.begin(),row.begin()+std::min(5,n-1),row.end(),std::greater<int>());
            for(int j=0;j<std::min(n,5);++j) quality[i]+=row[j];
            quality[i]*=capacity[i];
        }
        for(int step=0;step<n;++step) {
            int box=-1,score=std::numeric_limits<int>::max();
            for(int b=0;b<n;++b) if(charge[b]<0) {
                int rem=hardness[b],hits=0;
                for(int w:pref[b]) {
                    const int a=damage[w][b];
                    if(a<=1 || rem<=1) break;
                    if(charge[w]<=0) continue;
                    const int use=std::min(charge[w],(rem+a-1)/a);
                    rem-=use*a;
                    hits+=use;
                }
                hits+=std::max(0,rem);
                if(hits<score || (hits==score && quality[b]>quality[box]))
                    box=b,score=hits;
            }
            int rem=hardness[box];
            for(int w:pref[box]) {
                const int a=damage[w][box];
                if(a<=1 || rem<=1) break;
                while(charge[w]>0 && rem>1) {
                    --charge[w];
                    rem-=a;
                    allocation[begin[w]+charge[w]]=box;
                }
            }
            charge[box]=capacity[box];
            order.push_back(box);
        }
        return order;
    }
    int strikes(int cell,const std::vector<int>& slots) const {
        if(cell<0) return 0;
        int sum=0;
        for(int s:slots) sum+=damage[owner[s]][cell];
        if(sum<hardness[cell]) return hardness[cell]-sum+slots.size();
        std::vector<int> values;
        values.reserve(slots.size());
        for(int s:slots) values.push_back(damage[owner[s]][cell]);
        std::sort(values.begin(),values.end(),std::greater<int>());
        int remain=hardness[cell],shots=0;
        for(int d:values) {
            if(remain<=1) break;
            ++shots;remain-=d;
        }
        return shots+std::max(0,remain);
    }
    std::vector<std::vector<int>> group(const std::vector<int>& alloc) const {
        std::vector<std::vector<int>> buckets(n+1);
        for(int slot=0;slot<int(alloc.size());++slot)
            buckets[alloc[slot]<0?n:alloc[slot]].push_back(slot);
        return buckets;
    }
    void improve(std::vector<int>& order,std::vector<int>& alloc,Clock::time_point deadline,
                 bool extra=false,bool reorder=false) const {
        std::vector<int> rank(n);
        for(int i=0;i<n;++i) rank[order[i]]=i;
        std::vector<std::vector<int>> favored(n);
        for(int w=0;w<n;++w) {
            auto& f=favored[w];
            for(int b=0;b<n;++b) if(b!=w && (extra || rank[b]>rank[w])) f.push_back(b);
            const int best=std::min(18,int(f.size()));
            std::partial_sort(f.begin(),f.begin()+best,f.end(),[&](int a,int b) {
                return std::pair(std::min(hardness[a],damage[w][a]),a)>
                       std::pair(std::min(hardness[b],damage[w][b]),b);
            });
            f.resize(best);
        }
        auto piles=group(alloc);
        std::vector<int> value(n);
        int total=0;
        for(int b=0;b<n;++b) total+=value[b]=strikes(b,piles[b]);
        int best_total=total;
        std::vector<int> best=alloc,best_order=order;
        RNG rng;
        const int steps=extra ? 200000 : 170000;
        if(extra) rng.value=7965451;
        double temp=12.;
        auto idx=[&](int box){return box<0 ? n : box;};
        for(int i=0;i<steps;++i) {
            if(i%256==0) {
                if(Clock::now()>=deadline) break;
                temp=(extra ? 4. : 12.)*std::pow(.017,double(i)/steps);
            }
            if(reorder && i%8==0) {
                const int pos=rng.next()%(n-1),a=order[pos],b=order[pos+1];
                // The a -> b allocations are the only edges whose precedence flips.
                // Temporarily unassign those slots and score b exactly before accepting.
                auto& pile=piles[b];
                std::vector<int> removed;
                for(int j=begin[a];j<begin[a]+capacity[a];++j)
                    if(alloc[j]==b) {
                        auto it=std::find(pile.begin(),pile.end(),j);
                        std::iter_swap(it,pile.end()-1);
                        pile.pop_back();
                        removed.push_back(j);
                    }
                const int next=strikes(b,pile),loss=next-value[b];
                if(loss<=0 || rng.unit()<std::exp(-loss/temp)) {
                    std::swap(order[pos],order[pos+1]);
                    std::swap(rank[a],rank[b]);
                    for(int j:removed) alloc[j]=-1,piles[n].push_back(j);
                    total+=loss;value[b]=next;
                    if(total<best_total) best_total=total,best=alloc,best_order=order;
                } else pile.insert(pile.end(),removed.begin(),removed.end());
                continue;
            }
            const int slot=rng.next()%alloc.size(),w=owner[slot];
            if(favored[w].empty() || rank[w]==n-1) continue;
            const unsigned mode=rng.next()%16;
            const int to=mode==0 ? -1 :
                mode<13 ? favored[w][rng.next()%favored[w].size()] :
                order[rank[w]+1+rng.next()%(n-1-rank[w])];
            if(to>=0 && rank[to]<=rank[w]) continue;
            const int from=alloc[slot];
            if(to==from) continue;
            auto& a=piles[idx(from)];auto& b=piles[idx(to)];
            auto at=std::find(a.begin(),a.end(),slot);
            std::iter_swap(at,a.end()-1);
            a.pop_back();b.push_back(slot);
            const int first=strikes(from,a),second=strikes(to,b);
            const int previous=(from>=0?value[from]:0)+(to>=0?value[to]:0);
            const int gain=previous-first-second;
            if(gain>=0 || rng.unit()<std::exp(gain/temp)) {
                if(from>=0) value[from]=first;
                if(to>=0) value[to]=second;
                alloc[slot]=to;
                total-=gain;
                if(total<best_total) best_total=total,best=alloc,best_order=order;
            } else {
                b.pop_back();a.push_back(slot);
            }
        }
        alloc.swap(best);
        order.swap(best_order);
    }
    std::vector<std::pair<int,int>> commands(const std::vector<int>& order,
                                             const std::vector<int>& alloc) const {
        auto parts=group(alloc);
        std::vector<std::pair<int,int>> result;
        for(int b:order) {
            int remain=hardness[b];
            std::sort(parts[b].begin(),parts[b].end(),[&](int a,int c) {
                return std::pair(damage[owner[a]][b],a)>std::pair(damage[owner[c]][b],c);
            });
            for(int shot:parts[b]) {
                if(remain<=1) break;
                result.emplace_back(owner[shot],b);
                remain-=damage[owner[shot]][b];
            }
            for(;remain>0;--remain) result.emplace_back(-1,b);
        }
        return result;
    }
};

#ifndef AHC055_ARM
#define AHC055_ARM 3  // 0: explicit order; 1: DAG; 2: direct repair; 3: single-cut DAG repair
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
    int parent[256];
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
        set_bit(reached,t);parent[t]=-1;
        for(int i=0;i<end;++i) {
            int v=q[i];++visited;
            for(int k=0;k<4;++k)for(uint64_t bits=arc[v][k]&~reached[k];bits;bits&=bits-1) {
                int u=k*64+std::countr_zero(bits);
                if(rank[u]>limit||!survives(v,u))continue;
                parent[u]=v;
                if(u==s)return false;
                set_bit(reached,u);q[end++]=u;
            }
        }
        return true;
    }
    template<class Survives> std::vector<std::pair<int,int>> single_cuts(int source,int target,Survives survives) const {
        // Only valid after search(target,source) has found the first old path.
        // A one-edge cut must lie on that path. We intersect sets of marked
        // path edges over all remaining paths to every vertex, in topo order.
        int reference[256];std::fill_n(reference,n,-1);
        for(int v=target;v!=source;v=parent[v])reference[v]=parent[v];
        Owners must[256]{},seen{};
        set_bit(seen,source);
        const int stop=rank[target];
        for(int r=rank[source];r<stop;++r) {
            const int u=order[r];
            if(!test_bit(seen,u))continue;
            for(int k=0;k<4;++k)for(uint64_t bits=arc[u][k];bits;bits&=bits-1){
                const int v=k*64+std::countr_zero(bits);
                if(rank[v]>stop||!survives(u,v))continue;
                auto through=must[u];
                if(reference[v]==u)set_bit(through,v);
                if(!test_bit(seen,v)){must[v]=through;set_bit(seen,v);}
                else for(int x=0;x<4;++x)must[v][x]&=through[x];
            }
        }
        assert(test_bit(seen,target));
        std::vector<std::pair<int,int>> result;
        for(int v=target;v!=source;v=reference[v])
            if(test_bit(must[target],v))result.emplace_back(reference[v],v);
        return result;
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
    long long cut_searches=0, cut_options=0, cut_gain=0;
};
struct DagSearch {
    const Model& m;
    int n;
    std::vector<int> assignment,values;
    std::vector<std::vector<int>> buckets,targets;
    // Short hot rows, indexing by box/physical charge slot.
    std::vector<int16_t> amount;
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
         amount(n*alloc.size()),graph(order),size(alloc.size()){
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
    int stage(int j,int to,int cut_source=-1,int cut_dest=-1){
        nt=0;
        const int from=assignment[j];
        if(from>=0) {
            auto& at=edit(from).slots;
            auto it=std::find(at.begin(),at.end(),j);
            assert(it!=at.end());
            *it=at.back();at.pop_back();
        }
        if(to>=0)edit(to).slots.push_back(j);
        if(cut_dest>=0) {
            auto& old=edit(cut_dest).slots;
            std::erase_if(old,[&](int s){return m.owner[s]==cut_source;});
        }
        ++count.scored;
        return calc();
    }
    bool chosen(int j,int to) const {
        if(to<0)return true;
        for(int k=0;k<nt;++k)if(tmp[k].box==to)
            return std::find(tmp[k].slots.begin(),tmp[k].slots.end(),j)!=tmp[k].slots.end();
        return false;
    }
    bool move(int j,int to,int mode,double temp) {
        const int from=assignment[j],w=m.owner[j];
        if(from==to || w==to || (to>=0&&m.damage[w][to]<2))return false;
        const bool reversed=to>=0&&graph.rank[w]>=graph.rank[to];
        if(reversed&&mode==0)return false;
        const bool repair=mode==2&&reversed&&graph.cnt[to*n+w]!=0;
        if(reversed)++count.backward;
        if(repair)++count.repairs;
        int gain=repair?stage(j,to,to,w):stage(j,to);
        if(!chosen(j,to)||!accepts(gain,temp))return false;
        bool fixed=false;
        if(reversed) {
            auto survive=[&](int a,int b){return surviving(a,b);};
            int visited=0;
            bool acyclic=graph.search(w,to,survive,visited);
            count.visits+=visited;
            if(!acyclic){
                ++count.cycle;
                // No extra randomness or schedule changes in the challenger.
                // Try the exact best one-bundle cut only on valuable blocked
                // proposals, not on neutral random walk cycles.
                if(mode!=3||gain<4)return false;
                auto cuts=graph.single_cuts(to,w,survive);
                ++count.cut_searches;count.cut_options+=cuts.size();
                std::pair<int,int> cut{-1,-1};
                int best_gain=0;
                for(auto [a,b]:cuts){
                    int after=stage(j,to,a,b);
                    if(after>best_gain&&chosen(j,to)){
                        cut={a,b};best_gain=after;
                    }
                }
                if(cut.first<0)return false;
                gain=stage(j,to,cut.first,cut.second);
                assert(gain==best_gain);
                visited=0;
                acyclic=graph.search(w,to,survive,visited);
                count.visits+=visited;
                if(!acyclic)return false;
                fixed=true;count.cut_gain+=gain;
            }
            graph.stable_after(w,to);++count.rebased;count.repair_accept+=repair||fixed;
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
            <<' '<<c.visits<<' '<<c.restarts<<' '<<state.max_touched<<' '<<c.cut_searches<<' '<<c.cut_options<<' '<<c.cut_gain<<'\n';
    }
    std::cerr<<"Model = "<<score<<'\n';
    return 0;
}

int main(){return solve055(Clock::now());}
