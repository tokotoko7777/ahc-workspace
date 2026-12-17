#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;

// Exact static-palette comparison of per-target nearest recipes. No rendering,
// search timer, two-colour repair, input generation, or official scorer here.
namespace pa {
using M=uint32_t;
using I=int64_t;
using U=uint64_t;
using UU=__uint128_t;
using XYZ=array<int,3>;
constexpr int Kmax=20, Bpool=20, Qofficial=19;
constexpr U first_scale=1000000, end_scale=1000000000000ULL;
void req(bool ok,const char* s){if(!ok)throw runtime_error(s);}
template<class T>T get(istream& in,const char* s){T x{};req(bool(in>>x),s);return x;}
int number(const string& s){
    int x=0;auto z=from_chars(s.data(),s.data()+s.size(),x);
    req(z.ec==errc{}&&z.ptr==s.data()+s.size(),"invalid integer");return x;
}
int dec(const string& s){
    size_t p=s.find('.');
    string b=s.substr(0,p),t=(p==string::npos?string{}:s.substr(p+1));
    auto digits=[](const string& x){return x.find_first_not_of("0123456789")==string::npos;};
    req(b.size()==1&&t.size()<=5&&digits(b)&&digits(t),"coordinate format");
    while(t.size()<5)t+='0';
    int r=stoi(b)*100000+stoi(t);req(0<=r&&r<=100000,"coordinate bounds");return r;
}
struct In {
    int n=0,k=0,h=0,T=0,D=0,q=0;
    vector<XYZ> raw,goals;
};
In read(istream& f,int q,bool allow){
    In p; p.n=get<int>(f,"grid");p.k=get<int>(f,"K");p.h=get<int>(f,"H");
    p.T=get<int>(f,"T");p.D=get<int>(f,"D");p.q=q;
    req(p.n==20&&3<=p.k&&p.k<=Kmax&&1<=p.h&&p.h<=1000&&1<=p.T&&p.T<=64000&&1<=p.D&&p.D<=10000,
        "instance bounds");
    if(p.h>80)req(allow&&p.h==1000&&(p.k==19||p.k==20)&&q==Qofficial,
                  "real instance blocked; known development requires explicit opt-in");
    p.raw.resize(p.k);p.goals.resize(p.h);
    for(auto* buf:{&p.raw,&p.goals})for(auto& r:*buf)for(int& x:r)x=dec(get<string>(f,"coordinate missing"));
    string x;req(!(f>>x),"unexpected trailing input");return p;
}
struct R {
    array<uint8_t,3> c{},w{};
    uint8_t n=0;
    M forbidden=0; // Pure has true tie support 1 but is never filtered by a mixing mask.
    bool operator==(const R&)const=default;
};
R recipe(initializer_list<pair<int,int>> parts){
    R x;
    for(auto [c,w]:parts){x.c[x.n]=c;x.w[x.n]=w;++x.n;}
    if(x.n>1)for(int i=0;i<x.n;++i)x.forbidden|=M(1)<<x.c[i];
    return x;
}
bool rless(const R& a,const R& b){
    if(a.n!=b.n)return a.n<b.n;
    for(int i=0;i<a.n;++i){
        if(a.c[i]!=b.c[i])return a.c[i]<b.c[i];
        if(a.w[i]!=b.w[i])return a.w[i]<b.w[i];
    }
    return false;
}
XYZ xyz(const In& p,const R& r){
    XYZ v{};
    for(int i=0;i<r.n;++i)for(int j=0;j<3;++j)v[j]+=int(r.w[i])*p.raw[r.c[i]][j];
    return v;
}
I sq(const XYZ& a,const XYZ& b){
    I s=0;for(int i=0;i<3;++i){I x=I(a[i])-b[i];s+=x*x;}return s;
}
struct Choice { I square=numeric_limits<I>::max(); R r; bool operator==(const Choice&)const=default; };
bool less_choice(const Choice& a,const Choice& b){
    return a.square!=b.square?a.square<b.square:rless(a.r,b.r);
}
void improve(Choice& best,I d,const R& r){
    if(d<best.square||(d==best.square&&rless(r,best.r)))best={d,r};
}
struct Work{
    U queries=0,kd_nodes=0,kd_mandatory_prunes=0,kd_distance_prunes=0,kd_leaf_checks=0,kd_mask_skips=0;
    U analytical_candidates=0,support_filter_checks=0,pure_answers=0,pure_shortcut_nodes=0;
    U pure_exact_zero_bypasses=0;
    U rows_grouped=0,compat_words=0,unit_additions=0,mask_row_assignments=0,material_tapes_replayed=0;
    size_t max_queries_per_target=0,max_reps_per_target=0;
};
struct Point{ XYZ p{}; R r; };
struct KD {
    struct Node{int lo=0,hi=0,l=-1,r=-1;XYZ mn{},mx{};M mandatory=0;};
    vector<Point> d;vector<Node> nodes;int root;
    size_t before_dedup=0;
    explicit KD(const In& p){
        int q=p.q,k=p.k;
        d.reserve(I(k)*(k-1)/2*(q-1)+I(k)*(k-1)*(k-2)/6*(q-1)*(q-2)/2);
        auto add=[&](R r){d.push_back({xyz(p,r),r});};
        for(int a=0;a<p.k;++a)for(int b=a+1;b<p.k;++b){
            for(int x=1;x<q;++x)add(recipe({{a,x},{b,q-x}}));
            for(int c=b+1;c<p.k;++c)for(int x=1;x+1<q;++x)for(int y=1;x+y<q;++y)
                add(recipe({{a,x},{b,y},{c,q-x-y}}));
        }
        before_dedup=d.size();
        sort(d.begin(),d.end(),[](const Point& a,const Point& b){
            if(a.p!=b.p)return a.p<b.p;
            if(a.r.forbidden!=b.r.forbidden)return a.r.forbidden<b.r.forbidden;
            return rless(a.r,b.r);
        });
        d.erase(unique(d.begin(),d.end(),[](const Point& a,const Point& b){
            return a.p==b.p&&a.r.forbidden==b.r.forbidden;
        }),d.end());
        // Complete bisection layers distribute masses floor(n/b) or ceil(n/b).
        // Only ceil=25 leaves need one more split once floor<=24.
        const int n=d.size();int leaves=1;
        while(n/leaves>24)leaves*=2;
        const int nodes_needed=2*leaves-1+(n/leaves==24?2*(n%leaves):0);
        nodes.reserve(nodes_needed);root=build(0,n);
        req(nodes.size()==size_t(nodes_needed),"KD node reserve proof");
    }
    int build(int lo,int hi){
        req(lo<hi,"empty KD leaf");
        Node a;a.lo=lo;a.hi=hi;a.mn=a.mx=d[lo].p;a.mandatory=d[lo].r.forbidden;
        for(int i=lo+1;i<hi;++i){
            a.mandatory&=d[i].r.forbidden;
            for(int j=0;j<3;++j){a.mn[j]=min(a.mn[j],d[i].p[j]);a.mx[j]=max(a.mx[j],d[i].p[j]);}
        }
        int id=nodes.size();nodes.push_back(a);
        if(hi-lo<=24)return id;
        int axis=0;
        for(int j=1;j<3;++j)if(a.mx[j]-a.mn[j]>a.mx[axis]-a.mn[axis])axis=j;
        int mid=lo+(hi-lo)/2;
        nth_element(d.begin()+lo,d.begin()+mid,d.begin()+hi,[axis](const Point& a,const Point& b){
            if(a.p[axis]!=b.p[axis])return a.p[axis]<b.p[axis];
            if(a.p!=b.p)return a.p<b.p;
            return rless(a.r,b.r);
        });
        int l=build(lo,mid),r=build(mid,hi);nodes[id].l=l;nodes[id].r=r;return id;
    }
    I box(int id,const XYZ& p)const{
        XYZ v{};for(int j=0;j<3;++j)v[j]=clamp(p[j],nodes[id].mn[j],nodes[id].mx[j]);
        return sq(p,v);
    }
    void find_best(int id,I lb,const XYZ& x,M ban,Choice& out,Work& w)const{
        ++w.kd_nodes; const Node& n=nodes[id];
        if(n.mandatory&ban){++w.kd_mandatory_prunes;return;}
        if(lb>out.square){++w.kd_distance_prunes;return;} // an equality might improve exact tie
        if(n.l<0){
            for(int i=n.lo;i<n.hi;++i){
                if(d[i].r.forbidden&ban){++w.kd_mask_skips;continue;}
                ++w.kd_leaf_checks;
                improve(out,sq(d[i].p,x),d[i].r);
            }
            return;
        }
        int a=n.l,b=n.r; I A=box(a,x),B=box(b,x);
        if(A>B)swap(a,b),swap(A,B);
        find_best(a,A,x,ban,out,w);find_best(b,B,x,ban,out,w);
    }
    Choice ask(const XYZ& x,M ban,Choice pure,Work& w)const{
        find_best(root,box(root,x),x,ban,pure,w);
        return pure;
    }
};

I floor_div(I x,I d){I r=x/d;return r-(x%d<0);}
array<int,2> projection(const XYZ& a,const XYZ& b,int total,const XYZ& target,const XYZ& prior){
    I A=0,B=0;
    for(int i=0;i<3;++i){
        I u=I(a[i])-b[i],v=I(target[i])-prior[i]-I(total)*b[i];
        A+=u*u;B+=u*v;
    }
    if(!A)return {1,1};
    I u=floor_div(B,A);
    return {int(clamp(u,I(1),I(total-1))),int(clamp(u+1,I(1),I(total-1)))};
}
vector<Choice> support_project(const In& p,const XYZ& x,Work& work){
    vector<Choice> q;
    auto consider=[&](Choice& v,R r){++work.analytical_candidates;improve(v,sq(x,xyz(p,r)),r);};
    for(int a=0;a<p.k;++a)for(int b=a+1;b<p.k;++b){
        Choice d0;
        for(int u:projection(p.raw[a],p.raw[b],p.q,x,{}))consider(d0,recipe({{a,u},{b,p.q-u}}));
        q.push_back(d0);
        for(int c=b+1;c<p.k;++c){
            Choice s;
            for(int u=1;u+1<p.q;++u){
                XYZ r{};for(int j=0;j<3;++j)r[j]=u*p.raw[a][j];
                for(int v:projection(p.raw[b],p.raw[c],p.q-u,x,r))consider(s,recipe({{a,u},{b,v},{c,p.q-u-v}}));
            }
            q.push_back(s);
        }
    }
    return q;
}

UU square(U x){return UU(x)*x;}
pair<U,bool> root_bound(I d,U scale){
    UU x=UU(d)*scale*scale;
    U a=U(sqrtl(static_cast<long double>(x)));
    while(square(a)>x)--a;
    while(square(a+1)<=x)++a;
    return {a,square(a)!=x};
}
struct SqrtSum{
    UU lo=0;U irrational=0;
    void add(pair<U,bool> p){lo+=p.first;irrational+=p.second;}
    pair<I,I> rounding(int q,U scale)const{
        UU den=UU(10)*q*scale;
        I a=(2*lo+den)/(2*den);
        I b=(2*(lo+irrational)+den-(irrational>0))/(2*den);
        return {a,b};
    }
};
vector<M> bans(int k,int d){
    vector<M> all;
    auto make=[&](auto&& self,int first,int left,M val)->void{
        if(!left){all.push_back(val);return;}
        for(int c=first;c+left<=k;++c)self(self,c+1,left-1,val|(M(1)<<c));
    };
    make(make,0,d,0);
    return all;
}
struct Supply{
    array<int,Kmax> units{},r{};
    int live=0,P=0,Vm=0,pure=0,chunks=0;
    void append(const R& t,int q,Work& w){
        int n=live;
        if(t.n==1)++pure;
        else for(int j=0;j<t.n;++j){
            int c=t.c[j],a=t.w[j],b=r[c];units[c]+=a;++w.unit_additions;
            int fresh=a>b;++chunks;chunks+=fresh&&(b>0);
            n+=fresh;Vm+=fresh;r[c]=b+q*fresh-a;
            live+=(r[c]>0)-(b>0);
        }
        P=max(n,P);
    }
    int period(int H)const{ return H+Vm+pure+max(0,Vm-Bpool)+2*chunks-(Vm-live); }
    void verify(int q,int H)const{
        int all=0,n=0,total=0;
        for(int c=0;c<Kmax;++c){
            req(r[c]==q*((units[c]+q-1)/q)-units[c],"colour residue");
            all+=r[c];n+=(units[c]+q-1)/q;total+=units[c];
        }
        req(n==Vm&&all==q*(Vm+pure-H)&&total==q*(H-pure),"mass and fills");
    }
};
struct AllEval {
    SqrtSum initial; Supply supply;
    pair<I,I> E;
    I material=0;
    int O=0,tape_group=-1;
    bool feasible=false;
};
struct TapeGroup{
    int first=-1;
    vector<int> mask_ids;
};
struct Evaluation{
    vector<M> ban;
    vector<vector<Choice>> reps;
    vector<vector<uint8_t>> tape;
    vector<AllEval> row;
    vector<TapeGroup> groups;
    Work w;
    int A=-1,colour_all=-1,colour_legal=-1,cost=-1;
    size_t mixed_mesh=0,points_kept=0;
    U refinement_count=0;
    bool rounded=true;
};
I full_mesh(int k,int q){
    return k+I(k)*(k-1)/2*(q-1)+I(k)*(k-1)*(k-2)/6*(q-1)*(q-2)/2;
}
Evaluation evaluate(const In& p,int drop,bool use_kd,bool cached_tapes){
    unique_ptr<KD> index;
    Evaluation e;
    if(use_kd){
        index=make_unique<KD>(p);e.mixed_mesh=index->before_dedup;e.points_kept=index->d.size();
        req(I(index->before_dedup)+p.k==full_mesh(p.k,p.q),"mesh size");
    }
    e.ban=bans(p.k,drop);
    const int N=e.ban.size(),word=(N+63)/64;
    const int branch_cap=array{1,4,13,40}[drop];
    e.tape.assign(N,vector<uint8_t>(p.h));e.row.resize(N);
    unordered_map<M,vector<U>> allow;
    vector<vector<pair<U,bool>>> initial_roots;
    if(cached_tapes)initial_roots.reserve(p.h);
    array<int,Kmax> used{},total{};
    for(int t=0;t<p.h;++t){
        XYZ x=p.goals[t];for(int& a:x)a*=p.q;
        Choice pure;
        for(int c=0;c<p.k;++c){
            R a=recipe({{c,p.q}});improve(pure,sq(x,xyz(p,a)),a);
        }
        vector<Choice> leaders;
        if(!use_kd&&pure.square)leaders=support_project(p,x,e.w);
        vector<Choice> rep;rep.reserve(branch_cap);
        unordered_set<M> seen;seen.reserve(branch_cap);
        Choice unrestricted;
        auto visit=[&](auto&& self,M F)->void{
            if(!seen.insert(F).second)return;
            ++e.w.queries;
            Choice a=pure;
            if(!pure.square)++e.w.pure_exact_zero_bypasses;
            else if(use_kd)a=index->ask(x,F,pure,e.w);
            else for(auto& r:leaders){
                ++e.w.support_filter_checks;
                if(!(r.r.forbidden&F)&&less_choice(r,a))a=r;
            }
            if(F==0)unrestricted=a;
            rep.push_back(a);
            M S=a.r.forbidden;
            if(!S)++e.w.pure_answers;
            if(popcount(F)==drop)return;
            if(!S){++e.w.pure_shortcut_nodes;return;}
            for(;S;S&=S-1)self(self,F|(S&-S));
        };
        visit(visit,0);
        if(unrestricted.r.n>1)for(int j=0;j<unrestricted.r.n;++j){
            int c=unrestricted.r.c[j];++used[c];total[c]+=unrestricted.r.w[j];
        }
        e.w.max_queries_per_target=max(e.w.max_queries_per_target,seen.size());
        sort(rep.begin(),rep.end(),less_choice);
        rep.erase(unique(rep.begin(),rep.end()),rep.end());
        e.w.max_reps_per_target=max(e.w.max_reps_per_target,rep.size());
        req(rep.size()<=size_t(branch_cap),"too many representatives");
        vector<U> rest(word,~U(0));if(N%64)rest.back()=(U(1)<<(N%64))-1;
        int remain=N;
        vector<pair<U,bool>> row_roots(cached_tapes?rep.size():0);
        for(int c=0;c<int(rep.size())&&remain;++c){
            const R& r=rep[c].r;
            auto [it,created]=allow.try_emplace(r.forbidden);
            if(created){
                auto& a=it->second;a.assign(word,0);
                for(int b=0;b<N;++b)if(!(e.ban[b]&r.forbidden))a[b/64]|=U(1)<<(b%64);
            }
            auto distance=root_bound(rep[c].square,first_scale);
            if(cached_tapes)row_roots[c]=distance;
            bool any=false;
            for(int j=0;j<word;++j){
                ++e.w.compat_words;
                U new_=rest[j]&it->second[j];
                rest[j]^=new_;
                any|=new_!=0;
                for(;new_;new_&=new_-1){
                    int m=j*64+countr_zero(new_);
                    e.tape[m][t]=c;
                    if(!cached_tapes){
                        e.row[m].initial.add(distance);
                        e.row[m].supply.append(r,p.q,e.w);
                    }
                    ++e.w.mask_row_assignments;--remain;
                }
            }
            e.w.rows_grouped+=any;
        }
        req(!remain,"incomplete mask coverage");
        e.reps.push_back(std::move(rep));
        if(cached_tapes)initial_roots.push_back(std::move(row_roots));
    }
    vector<int> order(p.k);iota(order.begin(),order.end(),0);
    sort(order.begin(),order.end(),[&](int a,int b){return tuple{used[a],total[a],a}<tuple{used[b],total[b],b};});
    M A=0;for(int i=0;i<drop;++i)A|=M(1)<<order[i];
    unordered_map<U,vector<int>> buck;
    for(int b=0;b<N;++b){
        if(e.ban[b]==A)e.A=b;
        auto& m=e.row[b];
        U hash=14695981039346656037ULL;
        for(uint8_t x:e.tape[b])hash=(hash^x)*1099511628211ULL;
        auto& choices=buck[hash];int id=-1;
        for(int i:choices){
            if(e.tape[b]==e.tape[e.groups[i].first]){id=i;break;}
        }
        if(id<0){id=e.groups.size();choices.push_back(id);e.groups.push_back({b,{}});}
        e.groups[id].mask_ids.push_back(b);m.tape_group=id;
    }
    for(int b=0;b<N;++b){
        auto& m=e.row[b];
        if(cached_tapes&&e.groups[m.tape_group].first!=b){
            // Exact ID vectors, not a hash match alone. Group leader has a smaller
            // mask index, same ordered recipes, and thus the very same P/E/V/O.
            m=e.row[e.groups[m.tape_group].first];continue;
        }
        ++e.w.material_tapes_replayed;
        if(cached_tapes)for(int t=0;t<p.h;++t){
            int id=e.tape[b][t];m.initial.add(initial_roots[t][id]);
            m.supply.append(e.reps[t][id].r,p.q,e.w);
        }
        m.supply.verify(p.q,p.h);
        m.E=m.initial.rounding(p.q,first_scale);
        for(U sc=first_scale*1000;m.E.first!=m.E.second&&sc<=end_scale;sc*=1000){
            ++e.refinement_count;
            SqrtSum root;
            for(int t=0;t<p.h;++t)root.add(root_bound(e.reps[t][e.tape[b][t]].square,sc));
            m.E=root.rounding(p.q,sc);
        }
        e.rounded&=m.E.first==m.E.second;
        m.O=m.supply.period(p.h);m.material=I(p.D)*(m.supply.pure+m.supply.Vm-p.h);
        req(m.supply.P<=p.k-drop+3,"static capacity bound");
        m.feasible=m.supply.P<=Bpool&&m.O<=p.T;
    }
    req(e.A>=0&&e.w.mask_row_assignments==U(N)*p.h,"mask count");
    if(e.rounded){
        for(int i=0;i<N;++i){
            const auto& a=e.row[i];
            if(e.colour_all<0||a.E.first<e.row[e.colour_all].E.first)e.colour_all=i;
            if(!a.feasible)continue;
            if(e.colour_legal<0||a.E.first<e.row[e.colour_legal].E.first)e.colour_legal=i;
            if(e.cost<0||a.E.first+a.material<e.row[e.cost].E.first+e.row[e.cost].material)e.cost=i;
        }
    }
    return e;
}

void ids_json(ostream& o,M s){
    bool first=true;o<<'[';
    for(;s;s&=s-1){
        if(!first)o<<',';
        first=false;o<<countr_zero(s);
    }
    o<<']';
}
template<class T>void array_json(ostream& o,const T& a,int n){
    o<<'['; for(int i=0;i<n;++i){if(i)o<<',';o<<+a[i];} o<<']';
}
void recipe_json(ostream& o,const R& r){
    o<<'[';for(int i=0;i<r.n;++i){if(i)o<<',';o<<'['<<+r.c[i]<<','<<+r.w[i]<<']';}o<<']';
}
void tape_txt(ostream& o,const In& p,const Evaluation& e,int mask_id){
    o<<p.q<<' '<<p.k<<' '<<p.h<<' '<<p.T<<' '<<p.D<<'\n';
    for(int t=0;t<p.h;++t){
        const R& r=e.reps[t][e.tape[mask_id][t]].r;
        if(r.n==1){o<<"P "<<+r.c[0]<<'\n';continue;}
        o<<'M';int cur=0;
        for(int c=0;c<p.k;++c)o<<' '<<(cur<r.n&&r.c[cur]==c?+r.w[cur++]:0);
        o<<'\n';
    }
}
void write_results(ostream& o,const In& p,const Evaluation& e,int d,bool kd,bool details,bool cached_tapes){
    const Work& w=e.w;
    o<<"{\"mode\":\""<<(kd?"masked-kd":"support-project")<<"\",\"tape_eval\":\""<<(cached_tapes?"unique-tapes":"per-mask")
     <<"\",\"q\":"<<p.q<<",\"K\":"<<p.k<<",\"H\":"<<p.h<<",\"T\":"<<p.T
     <<",\"D\":"<<p.D<<",\"exclude\":"<<d<<",\"total_mask_count\":"<<e.ban.size()
     <<",\"cost_scope\":\"mathematical fixed-nearest policies only; not rendering or standings\""
     <<",\"tie\":\"per recipe squared-distance/support-count/id-amount, then banned list for equal mask cost\""
     <<",\"total_recipe_universe_with_pure\":"<<full_mesh(p.k,p.q)<<",\"kd_mixed_pre_dedup\":"<<e.mixed_mesh
     <<",\"kd_mixed_unique_point_and_support\":"<<e.points_kept
     <<",\"work\":{\"queries\":"<<w.queries<<",\"pure_answers\":"<<w.pure_answers
     <<",\"pure_shortcut_nodes\":"<<w.pure_shortcut_nodes<<",\"pure_exact_zero_bypasses\":"<<w.pure_exact_zero_bypasses
     <<",\"max_queries_per_target\":"<<w.max_queries_per_target
     <<",\"max_representatives_per_target\":"<<w.max_reps_per_target
     <<",\"assigned_representative_groups_sum\":"<<w.rows_grouped<<",\"compatibility_word_visits\":"<<w.compat_words
     <<",\"unit_additions\":"<<w.unit_additions<<",\"mask_row_assignments\":"<<w.mask_row_assignments
     <<",\"material_tapes_replayed\":"<<w.material_tapes_replayed
     <<",\"kd_nodes\":"<<w.kd_nodes<<",\"kd_shared_required_colour_prunes\":"<<w.kd_mandatory_prunes
     <<",\"kd_distance_prunes\":"<<w.kd_distance_prunes<<",\"kd_leaf_checks\":"<<w.kd_leaf_checks
     <<",\"kd_mask_skips\":"<<w.kd_mask_skips<<",\"projection_integer_candidates\":"<<w.analytical_candidates
     <<",\"projected_support_filter_checks\":"<<w.support_filter_checks<<",\"rounding_refinements\":"<<e.refinement_count
     <<"},\"all_cost_rounding_certified\":"<<(e.rounded?"true":"false")
     <<",\"unique_complete_tapes\":"<<e.groups.size()
     <<",\"layout_payload_bytes\":{\"choice\":"<<sizeof(Choice)<<",\"root_interval\":"<<sizeof(pair<U,bool>)
     <<",\"mask_ledger\":"<<sizeof(AllEval)<<",\"point\":"<<sizeof(Point)<<",\"kd_node\":"<<sizeof(KD::Node)
     <<",\"tape_ids\":"<<e.ban.size()*size_t(p.h)
     <<",\"observed_extra_root_intervals\":"<<(cached_tapes?accumulate(e.reps.begin(),e.reps.end(),size_t(0),
                     [](size_t n,const vector<Choice>& r){return n+r.size();})*sizeof(pair<U,bool>):0)
     <<"},\"selection\":{\"A_fixed_frequency\":"<<e.A<<",\"colours_rounded_all_masks\":"<<e.colour_all
     <<",\"colours_rounded_feasible\":"<<e.colour_legal<<",\"material_feasible\":"<<e.cost<<"},\"masks\":[";
    for(int i=0;i<int(e.ban.size());++i){
        if(i)o<<',';
        const AllEval& a=e.row[i];const auto& v=a.supply;
        o<<"{\"ix\":"<<i<<",\"banned\":";
        ids_json(o,e.ban[i]);
        o<<",\"model_feasible\":"<<(a.feasible?"true":"false")
         <<",\"V\":"<<v.Vm+v.pure<<",\"Vm\":"<<v.Vm<<",\"V_minus_H\":"<<v.Vm+v.pure-p.h
         <<",\"pure\":"<<v.pure<<",\"P\":"<<v.P<<",\"O_at_20\":"<<a.O<<",\"chunks\":"<<v.chunks
         <<",\"material\":"<<a.material<<",\"colour_rounded_low\":"<<a.E.first<<",\"colour_rounded_high\":"<<a.E.second
         <<",\"abs_low\":"<<1+a.material+a.E.first<<",\"abs_high\":"<<1+a.material+a.E.second
         <<",\"tape_group\":"<<a.tape_group<<",\"mixed_units\":";
        array_json(o,v.units,p.k);o<<",\"terminal_r\":";array_json(o,v.r,p.k);o<<'}';
    }
    o<<"],\"tape_groups\":[";
    for(int j=0;j<int(e.groups.size());++j){
        if(j)o<<',';
        const auto& g=e.groups[j];
        o<<"{\"ix\":"<<j<<",\"leader\":"<<g.first<<",\"mask_ids\":";
        array_json(o,g.mask_ids,g.mask_ids.size());
        if(details){
            o<<",\"recipes\":[";
            for(int t=0;t<p.h;++t){if(t)o<<',';recipe_json(o,e.reps[t][e.tape[g.first][t]].r);}
            o<<']';
        }
        o<<'}';
    }
    o<<"]}\n";
}
bool fresh(const string& f){return !filesystem::exists(filesystem::symlink_status(f));}
} // namespace pa

int main(int argc,char** argv){
    using namespace pa;
    ios::sync_with_stdio(false);cin.tie(nullptr);
    try{
        req(argc>=4,"usage: static17_palette INPUT --report JSON [--oracle masked-kd/support-project]");
        string report,outA,outM,outC,mode="masked-kd",tape_eval="per-mask";
        int q=Qofficial,d=-1;bool allow=false,details=false;
        for(int i=2;i<argc;++i){
            string flag=argv[i];
            if(flag=="--allow-known-development"){allow=true;continue;}
            if(flag=="--debug-tapes"){details=true;continue;}
            req(i+1<argc,"option value missing");
            string v=argv[++i];
            if(flag=="--report")report=v;
            else if(flag=="--emit-a")outA=v;
            else if(flag=="--emit-cost")outM=v;
            else if(flag=="--emit-colour-legal")outC=v;
            else if(flag=="--oracle")mode=v;
            else if(flag=="--tape-eval")tape_eval=v;
            else if(flag=="--quantum")q=number(v);
            else if(flag=="--exclude")d=number(v);
            else req(false,"unknown option; pair repair is not in this solver");
        }
        req(!report.empty()&&3<=q&&q<=Qofficial&&d>=-1&&d<=3,"options out of range");
        req(mode=="masked-kd"||mode=="support-project","oracle mode");
        req(tape_eval=="per-mask"||tape_eval=="unique-tapes","tape eval mode");
        const bool grouped=tape_eval=="unique-tapes";
        set<filesystem::path> paths;
        for(auto& f:{report,outA,outM,outC})if(!f.empty()){
            req(fresh(f),"report and tape must be fresh");
            req(paths.insert(filesystem::weakly_canonical(f)).second,"output collision");
        }
        ifstream in(argv[1]);req(bool(in),"input unavailable");
        In p=read(in,q,allow);
        if(d<0)d=max(0,p.k-17);
        req(d<p.k,"empty mixed palette");
        if(p.h>80)req(!details&&d==p.k-17&&mode=="masked-kd","real development has fixed q19/static17 and no details");
        Evaluation e=evaluate(p,d,mode=="masked-kd",grouped);
        ofstream os(report);req(bool(os),"report open");
        write_results(os,p,e,d,mode=="masked-kd",details,grouped);
        os.close();req(bool(os),"report write");
        auto emit=[&](const string& f,int i){
            if(f.empty()||i<0||!e.rounded||!e.row[i].feasible)return;
            ofstream s(f);req(bool(s),"tape open");tape_txt(s,p,e,i);s.close();req(bool(s),"tape write");
        };
        emit(outA,e.A);emit(outM,e.cost);emit(outC,e.colour_legal);
        return 0;
    }catch(const exception& e){cerr<<"static17_palette: "<<e.what()<<'\n';return 2;}
}
