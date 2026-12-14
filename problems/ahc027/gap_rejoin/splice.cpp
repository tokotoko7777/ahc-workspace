#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;

// AHC027 independently extended from the user's frozen midpoint solver.
// https://github.com/tokotoko7777/ahc-workspace/tree/ba4622d04a7fede9644fee8bdf0408a364eaa1ec
#ifndef AHC027_MODE
#define AHC027_MODE 1
#endif

#include <algorithm>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

// Weighted sum of the age since each vertex was visited, over a whole
// period. route contains one vertex at each tick, without duplicating the
// initial vertex at the end. A missing required visit gives nullopt.
class CyclicVisitEnergy {
    std::vector<int> first_,last_;
    static std::int64_t triangles(std::int64_t gap) {return gap*(gap-1)/2;}
public:
    explicit CyclicVisitEnergy(int n):first_(n),last_(n){}
    std::optional<std::int64_t> numerator(std::span<const int> route,
                                          std::span<const int> weight) {
        std::fill(first_.begin(),first_.end(),-1);
        std::int64_t sum=0;
        for(int i=0;i<int(route.size());++i) {
            int p=route[i];
            if(first_[p]<0) first_[p]=i;
            else sum+=weight[p]*triangles(i-last_[p]);
            last_[p]=i;
        }
        for(int p=0;p<int(first_.size());++p) {
            if(first_[p]<0) return std::nullopt;
            sum+=weight[p]*triangles(static_cast<std::int64_t>(route.size())+first_[p]-last_[p]);
        }
        return sum;
    }
};


namespace sweep {
using I=long long;
using Clock=chrono::steady_clock;
static constexpr int LIMIT=100000;
static constexpr int REACH=7;
static constexpr int FINAL_MS=1720;
static constexpr int FIXED_ITER=1800;

I tri(I n){return n*(n-1)/2;}
bool better(I a,int na,I b,int nb){
    return __int128(a)*nb<__int128(b)*na;
}

struct Grid {
    int n=0,m=0;
    vector<array<int,4>> nx;
    vector<int> d;
    bool load(istream& in){
        if(!(in>>n))return false;
        m=n*n;nx.assign(m,{-1,-1,-1,-1});
        string s;
        for(int r=0;r+1<n;++r){
            in>>s;
            for(int c=0;c<n;++c)if(s[c]=='0'){
                const int v=r*n+c;
                nx[v][1]=v+n;nx[v+n][0]=v;
            }
        }
        for(int r=0;r<n;++r){
            in>>s;
            for(int c=0;c+1<n;++c)if(s[c]=='0'){
                const int v=r*n+c;
                nx[v][3]=v+1;nx[v+1][2]=v;
            }
        }
        d.resize(m);for(int& x:d)in>>x;
        return bool(in);
    }
    bool edge(int a,int b)const{return find(nx[a].begin(),nx[a].end(),b)!=nx[a].end();}
    void dfs(int v,vector<unsigned char>& seen,vector<int>& r,mt19937& rng)const{
        seen[v]=1;r.push_back(v);
        auto adj=nx[v];shuffle(adj.begin(),adj.end(),rng);
        for(int u:adj)if(u>=0&&!seen[u]){dfs(u,seen,r,rng);r.push_back(v);}
    }
};

class Seam {
    // The edit replaces old cycle positions [a,b), with 1 <= a <= b <= L.
    // The anchor at position a-1 never moves. The duplicate closing zero isn't
    // a visit. Positions after the cut slide without changing vertex IDs.
    const vector<int>& weights;
    I weight_sum;
    vector<I> crossing,diff;
    vector<int> marked,first,last,changed,next,wide;
    int stamp=0;
    const vector<int>* path=nullptr;
    int len=0;
    CyclicVisitEnergy brute;
    void note(int v){
        if(marked[v]==stamp)return;
        marked[v]=stamp;changed.push_back(v);
        first[v]=last[v]=-1;
    }
public:
    vector<vector<int>> where;
    explicit Seam(const vector<int>& w):weights(w),weight_sum(accumulate(w.begin(),w.end(),0LL)),
          marked(w.size()),first(w.size()),last(w.size()),brute(w.size()),where(w.size()){}
    I refresh(const vector<int>& r){
        path=&r;len=int(r.size())-1;
        assert(len>0&&r.front()==r.back());
        for(auto& w:where)w.clear();
        for(int i=0;i<len;++i)where[r[i]].push_back(i);
        crossing.resize(len);
        diff.assign(len+1,0);
        I sum=0;
        for(int v=0;v<int(where.size());++v){
            const auto& z=where[v];assert(!z.empty());
            int prev=z.back()-len;
            for(int t:z){
                const I x=I(t-prev)*weights[v];
                sum+=tri(t-prev)*weights[v];
                if(prev<0){
                    diff[prev+len]+=x;
                    diff[len]-=x;
                    diff[0]+=x;
                }else diff[prev]+=x;
                diff[t]-=x;
                prev=t;
            }
        }
        partial_sum(diff.begin(),diff.begin()+len,crossing.begin());
        return sum;
    }
    optional<I> trial(I score,int a,int b,span<const int> mid){
        assert(path&&1<=a&&a<=b&&b<=len);
        const auto& r=*path;
        const int k=mid.size(),delta=k-(b-a),new_l=len+delta;
        if(new_l>LIMIT||new_l<=0)return nullopt;
        if(k+b-a>160){
            wide.clear();
            wide.insert(wide.end(),r.begin(),r.begin()+a);
            wide.insert(wide.end(),mid.begin(),mid.end());
            wide.insert(wide.end(),r.begin()+b,r.end()-1);
            auto full=brute.numerator(wide,weights);
            return full?optional<I>(*full):nullopt;
        }
        ++stamp;changed.clear();next.assign(k,-1);
        for(int j=a;j<b;++j)note(r[j]);
        for(int u=0;u<k;++u){
            int v=mid[u];note(v);
            if(first[v]<0)first[v]=u;
            else next[last[v]]=u;
            last[v]=u;
        }
        const I offset=I(delta)*(delta-1)/2;
        I ans=score+I(delta)*crossing[a-1]+offset*weight_sum;
        for(int v:changed){
            const auto& z=where[v];
            const auto lo=lower_bound(z.begin(),z.end(),a);
            const auto hi=lower_bound(lo,z.end(),b);
            const int left=lo==z.begin()?z.back()-len:*(lo-1);
            const int before=lo==z.end()?z.front()+len:*lo;
            ans-=(I(delta)*(before-left)+offset)*weights[v];
            I old=0,repl=0;
            if(lo==z.begin()&&hi==z.end()){
                if(first[v]<0)return nullopt;
                int prev=z.back()-len;
                for(int t:z){old+=tri(t-prev);prev=t;}
                prev=last[v]-new_l;
                for(int at=first[v];at>=0;at=next[at]){repl+=tri(at-prev);prev=at;}
            }else{
                const int right=hi==z.end()?z.front()+len:*hi;
                int prev=left;
                for(auto at=lo;at!=hi;++at){old+=tri(*at-prev);prev=*at;}
                old+=tri(right-prev);
                prev=left;
                for(int at=first[v];at>=0;at=next[at]){repl+=tri(a+at-prev);prev=a+at;}
                repl+=tri(right+delta-prev);
            }
            ans+=(repl-old)*weights[v];
        }
        return ans;
    }
};

struct Edit {
    int a=0,b=0;
    vector<int> mid;
    int diff()const{return int(mid.size())-(b-a);}
    void apply(vector<int>& r)const{
        if(int(mid.size())==b-a){copy(mid.begin(),mid.end(),r.begin()+a);return;}
        r.erase(r.begin()+a,r.begin()+b);
        r.insert(r.begin()+a,mid.begin(),mid.end());
    }
};
struct Gap{int v,from,len;I value;};

struct Proc {
    const Grid& g;
    int m;
    vector<int16_t> p;
    vector<uint8_t> d;
    vector<Gap> gaps;
    explicit Proc(const Grid& grid):g(grid),m(g.m),p(m*m,-1),d(m*m,255){
        vector<int> fifo(m);
        for(int v=0;v<m;++v){
            auto* nx=p.data()+m*v;
            auto* dist=d.data()+m*v;
            nx[v]=v;dist[v]=0;
            fifo[0]=v;int tail=1;
            for(int u=0;u<tail;++u){
                int x=fifo[u];
                if(dist[x]==REACH)continue;
                for(int y:g.nx[x])if(y>=0&&nx[y]<0){
                    nx[y]=x;dist[y]=dist[x]+1;fifo[tail++]=y;
                }
            }
        }
    }
    void index(const Seam& s,int len){
        gaps.clear();
        for(int v=0;v<m;++v){
            const auto& a=s.where[v];int prev=a.back()-len;
            for(int now:a){
                const int l=now-prev;
                gaps.push_back({v,prev<0?prev+len:prev,l,1LL*g.d[v]*l*l});
                prev=now;
            }
        }
        if(gaps.size()>180){
            nth_element(gaps.begin(),gaps.begin()+180,gaps.end(),
                        [](Gap a,Gap b){return a.value>b.value;});
            gaps.resize(180);
        }
    }
    pair<Gap,int> choose(mt19937& rng)const{
        const auto a=gaps[rng()%gaps.size()];
        const int off=a.len/2+int(rng()%(a.len/3+1))-a.len/6;
        return {a,off};
    }
    bool old_midpoint(const vector<int>& r,Gap gap,int off,Edit& e)const{
        const int l=r.size()-1;
        const int i=(gap.from+off)%l,at=r[i],v=gap.v;
        const auto* toward=p.data()+m*v;
        if(l>=4*g.m||toward[at]<0||at==v)return false;
        e.a=e.b=i+1;e.mid.clear();
        for(int u=at;u!=v;){u=toward[u];e.mid.push_back(u);}
        for(int k=int(e.mid.size())-2;k>=0;--k)e.mid.push_back(e.mid[k]);
        e.mid.push_back(at);
        return true;
    }
};

struct Stats{
    int sa=0,shared=0,steps=0,rand_accept=0,old_accept=0,re_accept=0;
    int probes=0,starts=0,geometry=0,endpoints=0,eval=0,cover_reject=0,valid=0,positive=0;
    int shorten=0,extra_len=0;
    int fixed_positive=0;
};

bool random_edit(const Grid& g,vector<int>& r,const Seam& seam,Edit& e,mt19937& rng,bool main_sa){
    const int l=r.size()-1,i=rng()%l,v=g.nx[r[i]][rng()%4];
    if(v<0&&main_sa)return false;
    const int kind=rng()%10;
    if(v<0)return false;
    if(kind<=2){
        if(l>=4*g.m)return false;
        e.a=e.b=i+1;e.mid.assign({v,r[i]});
    }else{
        const auto& a=seam.where[v];
        const int pick=rng()%(a.size()+int(main_sa&&v==0));
        const int j=pick==int(a.size())?l:a[pick];
        const int lo=min(i,j),hi=max(i,j);
        if(hi-lo<2||!g.edge(r[lo],r[hi]))return false;
        e.a=lo+1;e.b=hi+(kind>6);
        e.mid.clear();
        if(kind<=6){
            if(hi-lo>37)return false;
        }else{
            if(hi>=l||!g.edge(r[lo+1],r[hi+1]))return false;
            for(int at=hi;at>lo;--at)e.mid.push_back(r[at]);
        }
    }
    return true;
}

optional<I> rejoin(const Proc& proc,const vector<int>& r,Seam& seam,I score,
                   Gap gap,int off,Edit& chosen,Edit& scratch,Stats& s){
    ++s.probes;
    const int l=int(r.size())-1,i=(gap.from+off)%l,origin=r[i];
    const auto* toward=proc.p.data()+proc.m*gap.v;
    const auto* dist=proc.d.data()+proc.m*gap.v;
    const int outward=dist[origin];
    if(outward==0||outward>REACH)return nullopt;
    ++s.starts;
    array<pair<int,int>,22> option;
    int k=0;
    for(int j=i+2;j<=min(l,i+min(22,gap.len-off-1));++j){
        const int dest=r[j],back=dist[dest];
        if(dest==origin||back==0||back>REACH||outward+back>j-i+2)continue;
        option[k++]={outward+back-(j-i),j};
    }
    if(!k)return nullopt;
    ++s.geometry;s.endpoints+=k;
    sort(option.begin(),option.begin()+k,[](auto a,auto b){
        // Try cheaper changes first. Equal length edits prefer an earlier rejoin.
        return a<b;
    });
    optional<I> best;
    int valid=0;
    for(int it=0;it<k&&it<6&&valid<3;++it){
        const int j=option[it].second;
        scratch.a=i+1;scratch.b=j;scratch.mid.clear();
        for(int u=origin;u!=gap.v;){u=toward[u];scratch.mid.push_back(u);}
        array<int,REACH> rev{};
        int n=0;
        for(int u=r[j];u!=gap.v;){rev[n++]=u;u=toward[u];}
        for(int n2=n-1;n2>0;--n2)scratch.mid.push_back(rev[n2]);
        ++s.eval;
        const auto value=seam.trial(score,scratch.a,scratch.b,scratch.mid);
        if(!value){++s.cover_reject;continue;}
        ++s.valid;++valid;
        if(!better(*value,l+scratch.diff(),score,l))continue;
        ++s.positive;
        if(!best||better(*value,l+scratch.diff(),*best,l+chosen.diff())){
            best=*value;chosen=scratch;
        }
    }
    return best;
}

struct Route{vector<int> r;I num=0;};
uint64_t signature(const vector<int>& r){
    uint64_t x=14695981039346656037ULL;
    for(auto v:r){x^=v;x*=1099511628211ULL;}
    return x;
}
bool verify(const Grid& g,const Route& a){
    const auto& r=a.r;
    if(r.size()<2||r.front()!=0||r.back()!=0||r.size()-1>LIMIT)return false;
    for(int i=1;i<int(r.size());++i)if(!g.edge(r[i-1],r[i])) return false;
    CyclicVisitEnergy check(g.m);
    const auto num=check.numerator(span(r).first(r.size()-1),g.d);
    return num&&*num==a.num;
}

Route prefix(const Grid& g,mt19937& rng,Clock::time_point deadline,Stats& s){
    vector<int> path;
    vector<unsigned char> visited(g.m);
    CyclicVisitEnergy score(g.m);
    Route best;
    for(int t=0;t<48;++t){
        path.clear();fill(visited.begin(),visited.end(),0);
        g.dfs(0,visited,path,rng);
        const auto a=score.numerator(span(path).first(path.size()-1),g.d);
        assert(a);
        if(best.r.empty()||better(*a,path.size()-1,best.num,best.r.size()-1))best={path,*a};
    }

    Route current=best;current.r.reserve(4*g.m+32);
    Seam seam(g.d);
    {const I check=seam.refresh(current.r);assert(check==current.num);}
    Edit e;
    const int planned=7000-160*(g.n-20);
    for(int t=0;t<planned;++t){
        if((t&127)==0&&Clock::now()>=deadline)break;
        ++s.sa;
        if(!random_edit(g,current.r,seam,e,rng,true))continue;
        const int l=current.r.size()-1,nl=l+e.diff();
        auto a=seam.trial(current.num,e.a,e.b,e.mid);
        if(!a)continue;
        if(!better(*a,nl,current.num,l)){
            const double loss=(double(*a)/nl)/(double(current.num)/l)-1.;
            const double temp=.00019+.00085*(1.0-t/double(planned));
            if(loss>0&&generate_canonical<double,32>(rng)>=exp(-loss/temp))continue;
        }
        e.apply(current.r);current.num=*a;
        {const I check=seam.refresh(current.r);assert(check==current.num);}
        if(better(current.num,nl,best.num,best.r.size()-1))best=current;
    }
    return best;
}

void extend(const Grid& g,Route& current,Seam& seam,Proc& proc,mt19937& rng,Stats& s,
            Clock::time_point end,bool structural,int iters,int* work){
    Edit e,other;
    for(int it=0;it<iters;++it){
        if((it&31)==0&&Clock::now()>=end)break;
        ++*work;
        int kind=0;
        optional<I> a;
        const int l=current.r.size()-1;
        if(it%3==0){
            if(!random_edit(g,current.r,seam,e,rng,false))continue;
        }else{
            const auto [gap,off]=proc.choose(rng);
            if(structural&&it%3==1){
                a=rejoin(proc,current.r,seam,current.num,gap,off,e,other,s);
                if(a)kind=2;
            }
            if(!a){
                if(!proc.old_midpoint(current.r,gap,off,e))continue;
                kind=1;
            }
        }
        if(!a)a=seam.trial(current.num,e.a,e.b,e.mid);
        if(!a||!better(*a,l+e.diff(),current.num,l))continue;
        if(kind==0)++s.rand_accept;
        if(kind==1)++s.old_accept;
        if(kind==2){
            ++s.re_accept;s.extra_len+=e.diff();s.shorten+=e.diff()<0;
        }
        e.apply(current.r);current.num=*a;
        {const I check=seam.refresh(current.r);assert(check==current.num);}
        proc.index(seam,current.r.size()-1);
    }
}

Route diagnose(const Route& init,const Proc& proc,Seam& seam,Clock::time_point end,Stats& s,bool use_new){
    Route best=init;
    Edit e,other;
    mt19937 rng(2700021);
    for(int t=0;t<FIXED_ITER;++t){
        if((t&31)==0&&Clock::now()>=end)break;
        ++s.steps;
        const auto [gap,off]=proc.choose(rng);
        optional<I> a;
        if(use_new)a=rejoin(proc,init.r,seam,init.num,gap,off,e,other,s);
        else if(proc.old_midpoint(init.r,gap,off,e)){
            ++s.probes;++s.valid;
            a=seam.trial(init.num,e.a,e.b,e.mid);
        }
        if(!a)continue;
        const int nl=init.r.size()-1+e.diff();
        if(better(*a,nl,init.num,init.r.size()-1))++s.fixed_positive;
        if(better(*a,nl,best.num,best.r.size()-1)){
            best=init;e.apply(best.r);best.num=*a;++s.re_accept;
        }
    }
    return best;
}
} // namespace sweep

#ifndef AHC027_UNIT
int main(){
    using namespace sweep;
    const auto start=Clock::now();
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Grid g;
    if(!g.load(cin))return 1;
    Stats stats;
    mt19937 rng(719275);
    auto base=prefix(g,rng,start+chrono::milliseconds(850),stats);
    const auto backup=base;
    Proc proc(g);
    Seam seam(g.d);
    {const I check=seam.refresh(base.r);assert(check==base.num);}
    proc.index(seam,base.r.size()-1);
    extend(g,base,seam,proc,rng,stats,start+chrono::milliseconds(1100),false,30000-800*(g.n-20),&stats.shared);
    const int b_len=base.r.size()-1;
    const auto b_num=base.num;
    const auto sig=signature(base.r);
    const auto stop=start+chrono::milliseconds(FINAL_MS);
    stats.rand_accept=stats.old_accept=0;
    if constexpr(AHC027_MODE<=1){
        extend(g,base,seam,proc,rng,stats,stop,AHC027_MODE==1,10'000'000,&stats.steps);
    }else if constexpr(AHC027_MODE==3||AHC027_MODE==4){
        base=diagnose(base,proc,seam,stop,stats,AHC027_MODE==4);
    }
    const bool ok=verify(g,base);
    if(!ok)base=backup;
    constexpr char dir[]="UDLR";
    for(int i=1;i<int(base.r.size());++i){
        const auto& a=g.nx[base.r[i-1]];
        const int k=find(a.begin(),a.end(),base.r[i])-a.begin();
        if(k==4)return 2;
        cout<<dir[k];
    }
    cout<<'\n';
#ifdef AHC027_STATS
    cerr<<"AHC027 "<<b_num<<' '<<b_len<<' '<<sig<<' '<<base.num<<' '<<stats.sa<<' '<<stats.shared<<' '
        <<stats.steps<<' '<<stats.rand_accept<<' '<<stats.old_accept<<' '<<stats.re_accept<<' '
        <<stats.probes<<' '<<stats.starts<<' '<<stats.geometry<<' '<<stats.endpoints
        <<' '<<stats.eval<<' '<<stats.cover_reject<<' '<<stats.valid<<' '<<stats.positive
        <<' '<<stats.shorten<<' '<<stats.extra_len<<' '<<stats.fixed_positive<<' '<<int(!ok)<<'\n';
#endif
}
#endif
