#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;

// Offline q19 tape diagnosis only; this program does not render a contest answer.
namespace w16 {
constexpr int Q=19, KC=20, radius=16, default_trial_limit=64;
// 2 edited colours imply one signed delta. Each mixed entry is at most q-1.
constexpr int max_exact_states=1+2*(Q-1)*(2*radius);
using I = int64_t;
using LD = long double;
using XYZ = array<int,3>;
using A = array<uint8_t,KC>;
using Mask = uint32_t;
void req(bool ok,const char* s){ if(!ok) throw runtime_error(s); }
int mod(int x){ x%=Q; return x<0?x+Q:x; }
template<class T> T get(istream& in,const char* s){
    T x{}; req(bool(in>>x),s); return x;
}
int dec(const string& s){
    auto i=s.find('.');
    string l=s.substr(0,i), r=(i==string::npos?string{}:s.substr(i+1));
    auto dig=[](const string& a){return a.find_first_not_of("0123456789")==string::npos;};
    req(!l.empty()&&l.size()==1&&r.size()<=5&&dig(l)&&dig(r),"decimal");
    while(r.size()<5)r.push_back('0');
    int ans=stoi(l)*100000+stoi(r);
    req(0<=ans&&ans<=100000,"color range");
    return ans;
}
struct Row {
    A w{};
    int pure=-1;
    Mask support=0;
    friend bool operator==(const Row&,const Row&)=default;
};
Row pure(int c){ Row a; a.pure=c; return a; }
void mask(Row& x,int k){
    x.support=0;
    for(int c=0;c<k;++c)if(x.w[c])x.support|=Mask(1)<<c;
}
bool tie_row(const Row& l,const Row& r){
    int n0=(l.pure>=0?1:popcount(l.support)),n1=(r.pure>=0?1:popcount(r.support));
    if(n0!=n1)return n0<n1;
    if(n0==1)return l.pure<r.pure;
    for(Mask lm=l.support,rm=r.support;lm;lm&=lm-1,rm&=rm-1){
        int a=countr_zero(lm), b=countr_zero(rm);
        if(a!=b)return a<b;
        if(l.w[a]!=r.w[b])return l.w[a]<r.w[b];
    }
    return false;
}
struct Problem {
    int k=0,h=0,T=0,D=0;
    vector<XYZ> colors,goals;
};
struct Files {
    Problem p;
    vector<Row> tape;
};
Files read_files(istream& in,istream& tape,bool permit_real){
    Files a;
    auto& p=a.p;
    int n=get<int>(in,"input grid");
    p.k=get<int>(in,"input K"); p.h=get<int>(in,"input H");
    p.T=get<int>(in,"input T"); p.D=get<int>(in,"input D");
    req(n==20&&2<=p.k&&p.k<=KC&&1<=p.h&&p.h<=1000&&1<=p.T&&p.T<=64000&&1<=p.D&&p.D<=10000,"input bounds");
    // The released runner opts in only to K19/K20 historical development.
    // This is not a general official-input reader unless explicitly enabled.
    if(p.h>80){
        req(permit_real&&p.h==1000&&(p.k==19||p.k==20),"real input blocked; explicit known-development switch required");
    }
    req(get<int>(tape,"tape q")==Q&&get<int>(tape,"tape K")==p.k&&get<int>(tape,"tape H")==p.h&&
        get<int>(tape,"tape T")==p.T&&get<int>(tape,"tape D")==p.D,"tape dimensions");
    p.colors.resize(p.k); p.goals.resize(p.h);
    for(auto* v:{&p.colors,&p.goals})for(XYZ& a:*v)for(int& x:a)x=dec(get<string>(in,"input color"));
    for(int i=0;i<p.h;++i){
        char tag=get<char>(tape,"tape tag");
        if(tag=='P'){
            int c=get<int>(tape,"tape pure id");
            req(0<=c&&c<p.k,"pure id");
            a.tape.push_back(pure(c));
        }else{
            req(tag=='M',"unknown tape tag"); Row y; int s=0;
            for(int c=0;c<p.k;++c){
                int x=get<int>(tape,"mix units");
                req(0<=x&&x<Q,"tape quantity");
                y.w[c]=x; s+=x;
            }
            mask(y,p.k);
            req(s==Q&&2<=popcount(y.support)&&popcount(y.support)<=3,"mix support or sum");
            a.tape.push_back(y);
        }
    }
    string leftovers;
    req(!(in>>leftovers)&&!(tape>>leftovers),"trailing tokens");
    return a;
}
void write_tape(ostream& o,const Problem& p,const vector<Row>& x){
    o<<Q<<' '<<p.k<<' '<<p.h<<' '<<p.T<<' '<<p.D<<'\n';
    for(auto& y:x){
        if(y.pure>=0)o<<"P "<<y.pure<<'\n';
        else {
            o<<'M'; for(int c=0;c<p.k;++c)o<<' '<<int(y.w[c]); o<<'\n';
        }
    }
}
XYZ moment(const Problem& p,const Row& r){
    XYZ x{};
    if(r.pure>=0){
        for(int a=0;a<3;++a)x[a]=Q*p.colors[r.pure][a];
    }else for(Mask m=r.support;m;m&=m-1){
        int c=countr_zero(m);
        for(int a=0;a<3;++a)x[a]+=int(r.w[c])*p.colors[c][a];
    }
    return x;
}
I sq_dist(const XYZ& a,const XYZ& b){
    I v=0; for(int j=0;j<3;++j){ I d=I(a[j])-b[j];v+=d*d; } return v;
}
XYZ target(const Problem& p,int t){
    XYZ x=p.goals[t];for(int& v:x)v*=Q;return x;
}
I row_sq(const Problem& p,const Row& r,int t){return sq_dist(moment(p,r),target(p,t));}
LD err_points(LD raw_norm){return raw_norm/(Q*10.L);}

struct Step {
    A before{},after{};
    int live=0,peak=0,chunks=0;
    Mask fills=0,dries=0;
    I sq=0;
};
struct Metrics {
    vector<Step> steps;
    vector<int> faults;
    array<int,KC> made{},madedirect{},used{};
    A tail{};
    int peak=0, v=0, vm=0, f=0, chunks=0, ops=0;
    LD scaledE=0;
    I math_cost=0;
    bool feasible(int T)const{return faults.empty()&&ops<=T;}
};
Metrics full_trace(const Problem& p,const vector<Row>& tape,int cap){
    req(int(tape.size())==p.h,"trace size");
    Metrics m; A r{};
    for(int t=0;t<p.h;++t){
        const auto& x=tape[t]; Step a; a.before=r;
        a.live=0;for(int c=0;c<p.k;++c)a.live+=r[c]>0;
        a.peak=a.live;
        if(x.pure>=0)++m.madedirect[x.pure];
        else for(Mask u=x.support;u;u&=u-1){
            int c=countr_zero(u),w=x.w[c],prev=r[c];
            if(w>prev){
                ++m.made[c]; ++m.vm; ++a.peak; a.fills|=Mask(1)<<c;
            }
            a.chunks+=1+(0<prev&&prev<w);
            r[c]=mod(prev-w); m.used[c]+=w;
            if(prev>0&&r[c]==0)a.dries|=Mask(1)<<c;
        }
        a.after=r; a.sq=row_sq(p,x,t); m.scaledE+=sqrtl(LD(a.sq));
        m.steps.push_back(a); m.peak=max(m.peak,a.peak); m.chunks+=a.chunks;
        if(a.peak>cap)m.faults.push_back(t);
    }
    m.tail=r;
    m.v=m.vm+accumulate(m.madedirect.begin(),m.madedirect.end(),0);
    for(int c=0;c<p.k;++c){
        req(m.made[c]==(m.used[c]+Q-1)/Q,"colour refill conservation");
        req(Q*m.made[c]-m.used[c]==r[c],"colour residue conservation");
        m.f+=m.used[c]/Q;
    }
    req(accumulate(r.begin(),r.end(),0)==Q*(m.v-p.h),"total volume conservation");
    m.ops=p.h+m.v+max(0,m.vm-cap)+2*m.chunks-m.f;
    m.math_cost=1+I(p.D)*(m.v-p.h)+llround(err_points(m.scaledE));
    return m;
}

template<class T> void array_json(ostream& o,const T& a,int n){
    o<<'[';for(int i=0;i<n;++i){ if(i)o<<','; o<<+a[i]; }o<<']';
}
void mask_json(ostream& o,Mask m){
    o<<'[';bool first=true;
    for(;m;m&=m-1){if(!first)o<<',';first=false;o<<countr_zero(m);}
    o<<']';
}
void metrics_json(ostream& o,const Problem& p,const Metrics& m){
    o<<"{\"P\":"<<m.peak<<",\"overflow_rows\":"<<m.faults.size()<<",\"first_overflow\":";
    if(m.faults.empty())o<<"null";else o<<m.faults.front();
    o<<",\"V\":"<<m.v<<",\"Vm\":"<<m.vm<<",\"V_minus_H\":"<<m.v-p.h<<",\"F\":"<<m.f
     <<",\"O_at_cap\":"<<m.ops<<",\"T_margin\":"<<p.T-m.ops<<",\"chunks\":"<<m.chunks
     <<",\"material\":"<<I(p.D)*(m.v-p.h)<<",\"error_points\":"<<err_points(m.scaledE)
     <<",\"math_cost_not_official\":"<<m.math_cost<<",\"lane_remaining\":";
    array_json(o,m.tail,p.k);
    o<<",\"mix_fills_by_color\":";array_json(o,m.made,p.k);
    o<<",\"pure_fills_by_color\":";array_json(o,m.madedirect,p.k);
    o<<",\"mix_units_by_color\":";array_json(o,m.used,p.k);o<<'}';
}

struct MeshRow { XYZ p{}; Row row; };
struct ExactPalette {
    struct Node{int lo=0,hi=0,l=-1,r=-1;XYZ mn{},mx{};};
    vector<MeshRow> d;
    vector<Node> tree;
    int root=-1,before_dedup=0;
    ExactPalette(const Problem& p,Mask banned){
        auto push=[&](Row r){d.push_back({moment(p,r),r});};
        vector<int> keep;
        for(int c=0;c<p.k;++c){push(pure(c));if(!(banned>>c&1))keep.push_back(c);}
        for(size_t i=0;i<keep.size();++i)for(size_t j=i+1;j<keep.size();++j){
            for(int a=1;a<Q;++a){
                Row r; r.w[keep[i]]=a;r.w[keep[j]]=Q-a;mask(r,p.k);push(r);
            }
            for(size_t k=j+1;k<keep.size();++k)
                for(int a=1;a+1<Q;++a)for(int b=1;a+b<Q;++b){
                    Row r;r.w[keep[i]]=a;r.w[keep[j]]=b;r.w[keep[k]]=Q-a-b;mask(r,p.k);push(r);
                }
        }
        before_dedup=d.size();
        sort(d.begin(),d.end(),[](const MeshRow& a,const MeshRow& b){
            if(a.p!=b.p)return a.p<b.p;
            return tie_row(a.row,b.row);
        });
        d.erase(unique(d.begin(),d.end(),[](const MeshRow& a,const MeshRow& b){return a.p==b.p;}),d.end());
        root=build(0,d.size());
    }
    int build(int lo,int hi){
        req(lo<hi,"empty mesh");
        Node a; a.lo=lo;a.hi=hi;a.mn=a.mx=d[lo].p;
        for(int i=lo+1;i<hi;++i)for(int k=0;k<3;++k){
            a.mn[k]=min(a.mn[k],d[i].p[k]);a.mx[k]=max(a.mx[k],d[i].p[k]);
        }
        int id=tree.size();tree.push_back(a);
        if(hi-lo<=24)return id;
        int axis=0;
        for(int i=1;i<3;++i)if(a.mx[i]-a.mn[i]>a.mx[axis]-a.mn[axis])axis=i;
        int mid=lo+(hi-lo)/2;
        nth_element(d.begin()+lo,d.begin()+mid,d.begin()+hi,[axis](const MeshRow& a,const MeshRow& b){
            return pair{a.p[axis],a.p}<pair{b.p[axis],b.p};
        });
        int l=build(lo,mid),r=build(mid,hi);
        tree[id].l=l;tree[id].r=r;return id;
    }
    I box(int id,const XYZ& p)const{
        XYZ q{};
        for(int k=0;k<3;++k)q[k]=clamp(p[k],tree[id].mn[k],tree[id].mx[k]);
        return sq_dist(p,q);
    }
    void search(int id,I lb,const XYZ& p,I& best,int& index)const{
        if(lb>best)return; // Keep equal-distance points for the original tie rule.
        const Node& a=tree[id];
        if(a.l<0){
            for(int i=a.lo;i<a.hi;++i){
                I dist=sq_dist(d[i].p,p);
                if(dist<best||(dist==best&&(index<0||tie_row(d[i].row,d[index].row))))best=dist,index=i;
            }
        }else{
            int l=a.l,r=a.r;I x=box(l,p),y=box(r,p);
            if(x>y)swap(l,r),swap(x,y);
            search(l,x,p,best,index);search(r,y,p,best,index);
        }
    }
    Row query(const XYZ& p)const{
        I best=numeric_limits<I>::max();int id=-1;
        search(root,box(root,p),p,best,id);req(id>=0,"KD query");
        return d[id].row;
    }
};
struct ResultStatic{
    vector<Row> tape;
    Mask banned=0;int mesh=0,unique=0,pure_banned=0;
};
ResultStatic static17(const Problem& p,const vector<Row>& raw){
    array<int,KC> count{},units{};
    for(const Row& r:raw)
        for(Mask s=r.support;s;s&=s-1){int c=countr_zero(s);++count[c];units[c]+=r.w[c];}
    vector<int> order(p.k);iota(order.begin(),order.end(),0);
    sort(order.begin(),order.end(),[&](int a,int b){return tuple{count[a],units[a],a}<tuple{count[b],units[b],b};});
    ResultStatic a;
    for(int i=0;i<p.k-17;++i)a.banned|=Mask(1)<<order[i];
    // Important: construct/deduplicate AFTER restricting supports.  We cannot
    // filter records of the deduplicated full-K palette by a support mask.
    ExactPalette palette(p,a.banned);
    a.mesh=palette.before_dedup;a.unique=palette.d.size();
    for(int t=0;t<p.h;++t){
        Row r=palette.query(target(p,t));req((r.support&a.banned)==0,"banned mix");
        a.pure_banned+=r.pure>=0&&(a.banned>>r.pure&1);
        a.tape.push_back(r);
    }
    return a;
}

struct Codec {
    int m,n;
    vector<uint16_t> next;
    vector<int> inverse;
    vector<array<int,3>> d;
    int code(int x,int y)const{return mod(x)+(m==3?Q*mod(y):0);}
    int add(int a,int b)const{return next[a*n+b];}
    explicit Codec(int edit_n):m(edit_n),n(m==3?Q*Q:Q),next(n*n),inverse(n),d(n){
        req(m==2||m==3,"codec edit count");
        for(int a=0;a<n;++a){
            int x=a%Q;
            d[a]=(m==3?array{x,a/Q,-x-a/Q}:array{x,-x,0});
            inverse[a]=code(-d[a][0],-d[a][1]);
        }
        for(int a=0;a<n;++a)for(int b=0;b<n;++b) next[a*n+b]=code(d[a][0]+d[b][0],d[a][1]+d[b][1]);
    }
};
const Codec& codec(int m){
    static const Codec pair(2),triple(3);
    return m==2?pair:triple;
}
struct Pause {
    int c,anchor;
    friend auto operator<=>(const Pause&,const Pause&)=default;
};
struct Win {
    int lo=0,begin=0,end=0,hi=0;
    vector<int> edit;
    vector<Pause> pause;
};
struct Stats{
    int64_t row_options=0, eligible_states=0, transitions=0, bad_pause=0, bad_anchor=0, bad_peak=0,
        cannot_restore=0, dominated=0;
};
struct Opt {
    Row row;
    int change=0;
    array<int,3> w{};
    LD delta_norm=0;
    int signed_first=0;
};
struct Choices {
    vector<Opt> opts;
    int outside_peak=0,outside_chunks=0;
    int pause=0,anchor=0; // bit positions in Win::edit
};
struct Local {
    bool found=false;
    const char* status="not_started";
    int failed_at=-1;
    vector<Row> tape;
    LD dn=0;
    int dc=0;
    Stats stats;
    int exact_failed_colour=-1,exact_old_units=0,exact_needed_units=0;
};
Local solve_window(const Problem& p,const vector<Row>& tape,const Metrics& mt,int cap,const Win& w,bool exact=false){
    int m=w.edit.size(), h=w.hi-w.lo;
    req(2<=m&&m<=3&&0<=w.lo&&w.lo<w.begin&&w.begin<w.end&&w.end<=w.hi&&w.hi<=p.h,"window");
    req(!exact||(m==2&&h<=2*radius),"exact arm only supports pair W16");
    req(is_sorted(w.edit.begin(),w.edit.end())&&adjacent_find(w.edit.begin(),w.edit.end())==w.edit.end(),"edited colors order");
    req(0<=w.edit.front()&&w.edit.back()<p.k,"edited colors bounds");
    const Codec& cd=codec(m);
    int zero=exact?(Q-1)*h:0, N=exact?2*zero+1:cd.n;
    vector<Choices> opts(h);vector<int> pidx;
    for(const auto& b:w.pause){
        auto iter=find(w.edit.begin(),w.edit.end(),b.c);
        req(iter!=w.edit.end()&&w.lo<=b.anchor&&b.anchor<w.begin,"invalid anchor");
        int j=iter-w.edit.begin();
        req(find(pidx.begin(),pidx.end(),j)==pidx.end(),"pause twice");
        pidx.push_back(j);opts[b.anchor-w.lo].anchor|=1<<j;
        for(int t=b.anchor+1;t<w.end;++t)opts[t-w.lo].pause|=1<<j;
    }
    Local r;
    if(exact)for(const auto& a:w.pause){
        int c=a.c, before=mt.steps[w.lo].before[c],tail=mt.steps[w.hi-1].after[c];
        int necessary=(before?before:Q)+mod(-tail), original=0;
        for(int t=w.lo;t<w.hi;++t)original+=tape[t].w[c];
        // A positive drain must consume at least r_lo (or an entire first batch
        // if r_lo is dry). Restoring a positive end r then requires additional paint.
        if(original<necessary){
            r.status="exact_total_cannot_dry_and_rejoin";
            r.exact_failed_colour=c;r.exact_old_units=original;r.exact_needed_units=necessary;
            return r; // booked proposal slot is kept, never backfilled
        }
    }
    for(int i=0;i<h;++i){
        const Row& x=tape[w.lo+i];const Step& s=mt.steps[w.lo+i];
        Choices& u=opts[i];u.outside_peak=s.peak;u.outside_chunks=s.chunks;
        int sum=0;
        for(int c:w.edit){
            int a=x.w[c],rem=s.before[c];sum+=a;
            u.outside_peak-=(rem>0)+(a>rem);
            u.outside_chunks-=(a>0)+(rem>0&&rem<a);
        }
        if(x.pure>=0){
            u.opts.push_back({x,0,{},0});
        }else{
            XYZ goal=target(p,w.lo+i);
            LD old=sqrtl(LD(s.sq));
            auto append=[&](array<int,3> a){
                Row o=x;
                for(int j=0;j<m;++j){
                    if((u.pause>>j&1)&&a[j])return;
                    o.w[w.edit[j]]=a[j];
                }
                mask(o,p.k);
                if(popcount(o.support)<2||popcount(o.support)>3)return;
                int d=cd.code(a[0]-x.w[w.edit[0]],a[1]-x.w[w.edit[1]]);
                I sq=sq_dist(moment(p,o),goal);
                u.opts.push_back({o,d,a,sqrtl(LD(sq))-old,a[0]-x.w[w.edit[0]]});
            };
            for(int a=0;a<=sum;++a){
                if(m==2)append({a,sum-a,0});
                else for(int b=0;b+a<=sum;++b)append({a,b,sum-a-b});
            }
            sort(u.opts.begin(),u.opts.end(),[](const Opt& a,const Opt& b){return tie_row(a.row,b.row);});
        }
        r.stats.row_options+=u.opts.size();
        if(u.opts.empty()){r.status="row_has_no_supported_recipe";r.failed_at=w.lo+i;return r;}
    }
    // Superset of reachable suffix deltas: ignore dynamic r, P and the anchor equality here.
    // Exact shifts use a fixed bounded bitset, not an O(N^2) destination table.
    vector<vector<uint8_t>> back;
    vector<bitset<max_exact_states>> exact_back;
    if(exact){
        req(N<=max_exact_states,"exact signed-state bound");
        exact_back.resize(h+1);exact_back[h].set(zero);
    }else{
        back.assign(h+1,vector<uint8_t>(N));back[h][0]=1;
    }
    for(int i=h-1;i>=0;--i){
        vector<int> delta;
        for(const auto& a:opts[i].opts)delta.push_back(exact?a.signed_first:a.change);
        sort(delta.begin(),delta.end());delta.erase(unique(delta.begin(),delta.end()),delta.end());
        if(exact){
            for(int d:delta)if(d>=0)exact_back[i]|=exact_back[i+1]<<d;
                            else exact_back[i]|=exact_back[i+1]>>(-d);
        }else for(int d:delta)for(int b=0;b<N;++b)if(back[i+1][b])back[i][cd.add(d,b)]=1;
    }
    auto reachable=[&](int i,int s)->bool{
        return exact?exact_back[i].test(s):back[i][s];
    };
    if(!reachable(0,zero)){r.status=exact?"no_arithmetic_exact_restore":"no_arithmetic_mod_restore";return r;}
    struct Best{
        LD d=0; int chunks=0,rank=0;
        int from=-1,option=-1,previous_rank=0;
    };
    struct Link { int from=-1,option=-1; };
    vector<vector<Link>> parent(h,vector<Link>(N));
    vector<Best> cur(N),next(N);cur[zero].from=zero;
    for(int i=0;i<h;++i){
        const auto& z=opts[i];const auto& old=mt.steps[w.lo+i];fill(next.begin(),next.end(),Best{});
        for(int s=0;s<N;++s)if(cur[s].from>=0){
            int edited_live=0;array<int,3> rem{};
            bool bad_pause=false;
            array<int,3> total=exact?array{s-zero,zero-s,0}:cd.d[s];
            for(int j=0;j<m;++j){
                rem[j]=mod(int(old.before[w.edit[j]])-total[j]);
                edited_live+=rem[j]>0;
                bad_pause|=((z.pause>>j&1)&&rem[j]>0);
            }
            if(bad_pause){++r.stats.bad_pause;continue;}
            ++r.stats.eligible_states;
            const Best& b=cur[s];
            for(int k=0;k<int(z.opts.size());++k){
                const Opt& o=z.opts[k];++r.stats.transitions;
                int peak=z.outside_peak+edited_live, chunks=z.outside_chunks;
                bool bad_anchor=false;
                for(int j=0;j<m;++j){
                    int a=o.w[j];
                    bad_anchor|=((z.anchor>>j&1)&&(rem[j]==0||rem[j]!=a));
                    peak+=a>rem[j];
                    chunks+=(a>0)+(rem[j]>0&&rem[j]<a);
                }
                if(bad_anchor){++r.stats.bad_anchor;continue;}
                if(peak>cap){++r.stats.bad_peak;continue;}
                int dst=exact?s+o.signed_first:cd.add(s,o.change);
                req(0<=dst&&dst<N,"prefix signed bound");
                int required=exact?2*zero-dst:cd.inverse[dst];
                if(!reachable(i+1,required)){++r.stats.cannot_restore;continue;}
                LD e=b.d+o.delta_norm;chunks+=b.chunks-old.chunks;
                auto& inc=next[dst];
                if(inc.from>=0&&tuple{e,chunks,b.rank,k}>=tuple{inc.d,inc.chunks,inc.previous_rank,inc.option}){
                    ++r.stats.dominated;continue;
                }
                inc={e,chunks,0,s,k,b.rank};
            }
        }
        vector<int> alive;
        for(int s=0;s<N;++s)if(next[s].from>=0)alive.push_back(s);
        if(alive.empty()){r.status=exact?"no_legal_prefix_restoring_exact":"no_legal_prefix_restoring_mod";r.failed_at=w.lo+i;return r;}
        // Stable whole-tape deterministic tie, no path copy per candidate.
        sort(alive.begin(),alive.end(),[&](int a,int b){
            return pair{next[a].previous_rank,next[a].option}<pair{next[b].previous_rank,next[b].option};
        });
        for(int j=0;j<int(alive.size());++j){
            int s=alive[j];next[s].rank=j;parent[i][s]={next[s].from,next[s].option};
        }
        cur.swap(next);
    }
    req(cur[zero].from>=0,"terminal suffix restoration must be zero in selected domain");
    r.found=true;r.status="ok";r.dn=cur[zero].d;r.dc=cur[zero].chunks;
    r.tape.resize(h);
    int s=zero;
    for(int i=h-1;i>=0;--i){
        const auto& b=parent[i][s];req(b.from>=0&&b.option>=0,"broken DP parent");
        r.tape[i]=opts[i].opts[b.option].row;s=b.from;
    }
    req(s==zero,"initial state");
    return r;
}

void stats_json(ostream& o,const Stats& s){
    o<<"{\"row_options\":"<<s.row_options<<",\"eligible_states\":"<<s.eligible_states
     <<",\"transitions\":"<<s.transitions<<",\"reject_pause\":"<<s.bad_pause
     <<",\"reject_anchor\":"<<s.bad_anchor<<",\"reject_peak\":"<<s.bad_peak
     <<",\"reject_restore\":"<<s.cannot_restore<<",\"dominated\":"<<s.dominated<<'}';
}
void win_json(ostream& o,const Win& w){
    o<<"{\"window\":["<<w.lo<<','<<w.hi<<"],\"band\":["<<w.begin<<','<<w.end<<"],\"edit\":";
    array_json(o,w.edit,w.edit.size());
    o<<",\"pause_anchors\":[";
    bool f=true;
    for(Pause p:w.pause){if(!f)o<<',';f=false;o<<'['<<p.c<<','<<p.anchor<<']';}
    o<<"]}";
}
void comparison_row(ostream& o,const Row& r,const Step& s,int k){
    o<<"{\"pure\":"<<r.pure<<",\"units\":";
    array_json(o,r.w,k);
    o<<",\"squared_raw\":"<<s.sq<<",\"live\":"<<s.live<<",\"peak\":"<<s.peak<<",\"new_mix_fills\":";
    mask_json(o,s.fills);o<<",\"dry_now\":";mask_json(o,s.dries);
    o<<",\"r_before\":";array_json(o,s.before,k);
    o<<",\"r_after\":";array_json(o,s.after,k);o<<'}';
}
struct CaseStep { int index;Row before,after;Step oldM,newM; };
void row_reports(ostream& o,const vector<CaseStep>& r,int k){
    o<<'[';bool first=true;
    for(const auto& a:r){
        if(!first)o<<',';
        first=false;
        o<<"{\"t\":"<<a.index<<",\"delta_error_points\":"<<err_points(sqrtl(LD(a.newM.sq))-sqrtl(LD(a.oldM.sq)))
         <<",\"delta_new_mixed\":"<<popcount(a.newM.fills)-popcount(a.oldM.fills)
         <<",\"old\":";
        comparison_row(o,a.before,a.oldM,k);
        o<<",\"new\":";comparison_row(o,a.after,a.newM,k);
        o<<'}';
    }
    o<<']';
}
struct Plan{
    Win w;
    int anchor_delta=0,tail_slack=0,pauses_vs_deficit=0;
};
struct Preview {
    int t=0,peak=0;
    Mask old_fills=0,new_fills=0,old_dry=0,new_dry=0;
    I old_sq=0,new_sq=0;
};
struct Att{
    Win w; Stats s; string status;
    int fail_at=-1,dc=0;LD dn=0;bool found=false,chosen=false;
    vector<Preview> preview;
    int exact_failed_colour=-1,exact_old_units=0,exact_needed_units=0;
};
vector<Preview> preview_rows(const Problem& p,const vector<Row>& old,const Metrics& m,
                            const Win& w,const Local& r,int cap){
    A rem=m.steps[w.lo].before;
    vector<Preview> out;
    for(int t=w.lo;t<w.hi;++t){
        const Row& a=r.tape[t-w.lo];const Step& b=m.steps[t];
        int L=count_if(rem.begin(),rem.end(),[](int x){return x>0;});
        Mask f=0,dry=0;
        for(Mask x=a.support;x;x&=x-1){
            int c=countr_zero(x),u=rem[c];int need=a.w[c];
            f|=Mask(u<need)<<c;
            rem[c]=mod(u-need);
            dry|=Mask(u>0&&rem[c]==0)<<c;
        }
        int P=L+popcount(f);req(P<=cap,"preview capacity");
        if(a!=old[t]||f!=b.fills||dry!=b.dries||P!=b.peak)
            out.push_back({t,P,b.fills,f,b.dries,dry,b.sq,row_sq(p,a,t)});
    }
    req(rem==m.steps[w.hi-1].after,"preview restoration");
    return out;
}
struct Event{
    int lo=0,b=0,e=0,hi=0,original_right=0,deficit=0,remaining=0;
    string status;
    vector<int> eligible;
    int no_lower_bound=0,no_tail_units=0,legal_shape=0,not_run_limit=0;
    vector<Att> attempts;
    vector<CaseStep> rows;
};
struct Repair {
    vector<Row> tape;
    Metrics m;
    vector<Event> events;
    string status;
};
vector<CaseStep> confirm_patch(const Problem& p,const vector<Row>& old,const Metrics& before,
                              const vector<Row>& x,const Metrics& after,int cap,const Win& w,bool exact=false){
    req(before.v==after.v&&before.vm==after.vm&&before.f==after.f&&before.tail==after.tail,"restoration/material");
    if(exact)req(before.used==after.used&&before.made==after.made&&before.madedirect==after.madedirect,
                 "exact total restoration by colour");
    req(before.steps[w.lo].before==after.steps[w.lo].before&&
        before.steps[w.hi-1].after==after.steps[w.hi-1].after,"restoration/endpoints");
    vector<CaseStep> rb;
    for(int t=0;t<p.h;++t){
        const auto& a=before.steps[t]; const auto& b=after.steps[t];
        if(t<w.lo||t>=w.hi){
            req(a.before==b.before&&a.after==b.after&&a.peak==b.peak&&a.fills==b.fills&&old[t]==x[t],"outside patch changed");
            continue;
        }
        req(b.peak<=cap&&x[t].pure==old[t].pure,"invalid inside patch");
        for(auto [c,at]:w.pause){
            if(t==at)req(b.before[c]>0&&x[t].w[c]==b.before[c]&&b.after[c]==0,"didn't dry on its anchor");
            if(at<t&&t<w.end)req(b.before[c]==0&&x[t].w[c]==0,"pause violation");
        }
        rb.push_back({t,old[t],x[t],a,b});
    }
    req(after.ops-before.ops==2*(after.chunks-before.chunks),"operation difference");
    return rb;
}
Repair repair(const Problem& p,const vector<Row>& original,int cap,int count,int limit,bool exact=false){
    Repair out;out.tape=original;out.m=full_trace(p,out.tape,cap);
    array<int,KC> anchor{};
    while(!out.m.faults.empty()){
        auto& E=out.events.emplace_back();const auto& m=out.m;
        const auto& tape=out.tape;
        const int beg=m.faults.front();int end=beg+1;
        while(end<p.h&&m.steps[end].peak>cap)++end;
        E.lo=max(0,beg-radius);E.b=beg;E.e=end;
        E.hi=E.original_right=min(p.h,beg+radius);
        E.remaining=m.faults.size();
        for(int t=beg;t<end;++t)E.deficit=max(E.deficit,m.steps[t].peak-cap);
        if(end>E.hi){E.status="first_overflow_band_crosses_w16_boundary";break;}
        // Do not cut a second continuous overflow band in half either.
        if(E.hi<p.h&&m.steps[E.hi].peak>cap&&E.hi>0&&m.steps[E.hi-1].peak>cap)
            while(E.hi>end&&m.steps[E.hi-1].peak>cap)--E.hi;
        if(end>=E.hi){E.status="no_row_to_restore_after_pause";break;}
        anchor.fill(-1);
        for(int c=0;c<p.k;++c)if(m.steps[beg].before[c]){
            bool idle=true;
            for(int t=beg;t<E.original_right;++t)idle&=tape[t].w[c]==0;
            if(!idle)continue;
            for(int t=beg-1;t>=E.lo;--t)if(tape[t].w[c]){
                if(m.steps[t].before[c]>0){anchor[c]=t;E.eligible.push_back(c);}
                break;
            }
        }
        if(E.eligible.empty()){E.status="no_earlier_positive_residue_idle_colour";break;}
        vector<Plan> plans;
        auto handle=[&](vector<int> pick){
            int able=0;
            for(int j=0;j<count;++j)if(anchor[pick[j]]>=0)able|=1<<j;
            if(!able)return;
            int tail=0;bool lower_bad=false;
            for(int t=E.lo;t<E.hi;++t){
                const Step& s=m.steps[t];const Row& r=tape[t];
                int outside=s.peak,units=0;
                for(int c:pick){
                    outside-=(s.before[c]>0)+(r.w[c]>s.before[c]);
                    units+=r.w[c];
                }
                if(outside+(units>0)>cap)lower_bad=true;
                if(t>=end)tail+=units;
            }
            if(lower_bad){
                for(int sub=able;sub;sub=(sub-1)&able)++E.no_lower_bound;
                return;
            }
            for(int sub=able;sub;sub=(sub-1)&able){
                Plan a;a.w=Win{E.lo,beg,end,E.hi,pick,{}};
                int need=0;
                for(int j=0;j<count;++j)if(sub>>j&1){
                    int c=pick[j],u=anchor[c];a.w.pause.push_back({c,u});
                    a.anchor_delta+=abs(int(m.steps[u].before[c])-int(tape[u].w[c]));
                    need+=mod(-int(m.steps[E.hi-1].after[c]));
                }
                if(need>tail){++E.no_tail_units;continue;}
                a.tail_slack=tail-need;
                a.pauses_vs_deficit=abs(int(a.w.pause.size())-E.deficit);
                plans.push_back(std::move(a));
            }
        };
        for(int a=0;a<p.k;++a)for(int b=a+1;b<p.k;++b){
            if(count==2)handle({a,b});
            else for(int c=b+1;c<p.k;++c)handle({a,b,c});
        }
        if(plans.empty()){E.status="no_proposal_passes_lane_or_restore_lower_bounds";break;}
        sort(plans.begin(),plans.end(),[](const Plan& a,const Plan& b){
            return tuple{a.pauses_vs_deficit,a.anchor_delta,-a.tail_slack,a.w.edit,a.w.pause}<
                   tuple{b.pauses_vs_deficit,b.anchor_delta,-b.tail_slack,b.w.edit,b.w.pause};
        });
        E.legal_shape=plans.size();E.not_run_limit=max(0,E.legal_shape-limit);
        int best=-1;Local chosen;
        for(int i=0;i<min(int(plans.size()),limit);++i){
            Local r=solve_window(p,tape,m,cap,plans[i].w,exact);
            E.attempts.push_back({plans[i].w,r.stats,r.status,r.failed_at,r.dc,r.dn,r.found,false,{},
                                  r.exact_failed_colour,r.exact_old_units,r.exact_needed_units});
            if(r.found)E.attempts.back().preview=preview_rows(p,tape,m,plans[i].w,r,cap);
            if(r.found&&(best<0||tuple{r.dn,r.dc,i}<tuple{chosen.dn,chosen.dc,best})){
                best=i;chosen=std::move(r);
            }
        }
        if(best<0){E.status=(E.not_run_limit?"search_limit_with_no_valid_window":"no_valid_window_in_restricted_proposals");break;}
        const Win& w=plans[best].w;
        E.attempts[best].chosen=true;
        vector<Row> newer=tape;copy(chosen.tape.begin(),chosen.tape.end(),newer.begin()+w.lo);
        Metrics delta=full_trace(p,newer,cap);
        E.rows=confirm_patch(p,tape,m,newer,delta,cap,w,exact);
        req(delta.faults.size()<m.faults.size(),"non-improving patch");
        req(delta.chunks-m.chunks==chosen.dc,"DP chunk error");
        LD inc=0;
        for(const auto& row:E.rows)inc+=sqrtl(LD(row.newM.sq))-sqrtl(LD(row.oldM.sq));
        req(inc==chosen.dn,"DP true error mismatch");
        E.remaining=delta.faults.size();E.status=exact?"patched_with_exact_restore":"patched_with_mod_restore";
        out.tape=std::move(newer);out.m=std::move(delta);
    }
    if(!out.m.faults.empty())out.status=out.events.back().status;
    else out.status=(out.m.ops<=p.T?"complete":"time_or_turn_limit");
    return out;
}
void event_json(ostream& o,const Event& e,int k){
    o<<"{\"status\":\""<<e.status<<"\",\"window\":["<<e.lo<<','<<e.hi<<"],\"band\":["<<e.b<<','<<e.e
     <<"],\"original_right\":"<<e.original_right<<",\"max_deficit\":"<<e.deficit
     <<",\"remaining_overflow_rows\":"<<e.remaining<<",\"eligible_colours\":";
    array_json(o,e.eligible,e.eligible.size());
    o<<",\"lanes_lower_bound_rejects\":"<<e.no_lower_bound<<",\"restore_unit_lower_bound_rejects\":"<<e.no_tail_units
     <<",\"proposal_count\":"<<e.legal_shape<<",\"not_run_trial_cap\":"<<e.not_run_limit<<",\"attempts\":[";
    bool first=true;
    for(const auto& a:e.attempts){
        if(!first)o<<',';
        first=false;
        o<<"{\"status\":\""<<a.status<<"\",\"fail_at\":"<<a.fail_at<<",\"chosen\":"<<(a.chosen?"true":"false")<<",\"proposal\":";
        win_json(o,a.w);
        if(a.exact_failed_colour>=0)
            o<<",\"exact_failed_colour\":"<<a.exact_failed_colour<<",\"exact_old_units\":"<<a.exact_old_units
             <<",\"exact_needed_units\":"<<a.exact_needed_units;
        if(a.found){
            o<<",\"delta_error_points\":"<<err_points(a.dn)<<",\"delta_chunks\":"<<a.dc<<",\"changed_supply_rows\":[";
            bool first_row=true;
            for(const auto& r:a.preview){
                if(!first_row)o<<',';
                first_row=false;
                o<<"{\"t\":"<<r.t<<",\"P\":"<<r.peak<<",\"old_sq\":"<<r.old_sq<<",\"new_sq\":"<<r.new_sq
                 <<",\"delta_error_points\":"<<err_points(sqrtl(LD(r.new_sq))-sqrtl(LD(r.old_sq)))
                 <<",\"old_refill\":";
                mask_json(o,r.old_fills);
                o<<",\"new_refill\":";mask_json(o,r.new_fills);
                o<<",\"old_dry\":";mask_json(o,r.old_dry);
                o<<",\"new_dry\":";mask_json(o,r.new_dry);o<<'}';
            }
            o<<']';
        }
        o<<",\"stats\":";stats_json(o,a.s);o<<'}';
    }
    o<<"],\"chosen_rows\":";row_reports(o,e.rows,k);o<<'}';
}
vector<int> ints(const string& s){
    vector<int> a;
    istringstream x(s);
    for(string v;getline(x,v,',');){
        int j=0; auto z=from_chars(v.data(),v.data()+v.size(),j);
        req(z.ec==errc{}&&z.ptr==v.data()+v.size(),"integer list");a.push_back(j);
    }
    req(!s.empty()&&s.back()!=','&&!a.empty(),"empty or trailing integer list");
    return a;
}
bool fresh(const string& f){
    return !filesystem::exists(filesystem::symlink_status(f));
}
} // namespace w16

int main(int argc,char** argv){
    using namespace w16;
    ios::sync_with_stdio(false);cin.tie(nullptr);
    try{
        req(argc>=6,"usage: q19_w16 ARM INPUT TAPE --report JSON [--out NEW_TAPE] [--allow-known-development]");
        string mode=argv[1],report,out;
        const bool probe=mode=="probe"||mode=="probe-exact",is_static=mode=="static17";
        const bool exact=mode=="probe-exact"||mode=="w16-exact";
        req(probe||exact||is_static||mode=="baseline"||mode=="w16-pair"||mode=="w16-triple","arm");
        int cap=20,limit=default_trial_limit;bool allow=false;
        vector<int> bounds,edited,paused;
        for(int i=4;i<argc;++i){
            string a=argv[i];
            if(a=="--allow-known-development"){allow=true;continue;}
            req(i+1<argc,"missing option value");string b=argv[++i];
            auto single=[&](){auto x=ints(b);req(x.size()==1,"one integer");return x[0];};
            if(a=="--out")out=b;
            else if(a=="--report")report=b;
            else if(a=="--capacity")cap=single();
            else if(a=="--trial-limit")limit=single();
            else if(a=="--probe-bounds")bounds=ints(b);
            else if(a=="--probe-edit")edited=ints(b);
            else if(a=="--probe-pauses")paused=ints(b);
            else req(false,"unknown option");
        }
        req(!report.empty()&&fresh(report)&& (out.empty()||fresh(out)),"output/report must be a fresh path");
        if(!out.empty())req(filesystem::weakly_canonical(report)!=filesystem::weakly_canonical(out),"report/tape output collision");
        req(1<=cap&&cap<=20&&1<=limit&&limit<=256,"capacity/trial limit");
        req(probe||(bounds.empty()&&edited.empty()&&paused.empty()),"probe switches are synthetic only");
        ifstream in(argv[2]),old(argv[3]);req(in.good()&&old.good(),"open inputs");
        Files f=read_files(in,old,allow);const auto& p=f.p;
        if(p.h>80)req(!probe&&cap==20&&limit==default_trial_limit,"real development uses fixed geometry/trials; no probe");
        Metrics A=full_trace(p,f.tape,cap),B=A;
        vector<Row> result=f.tape;
        ostringstream j;
        j<<setprecision(numeric_limits<LD>::max_digits10);
        j<<"{\"arm\":\""<<mode<<"\",\"q\":"<<Q<<",\"K\":"<<p.k<<",\"H\":"<<p.h<<",\"T\":"<<p.T<<",\"D\":"<<p.D
         <<",\"capacity\":"<<cap<<",\"trial_limit\":"<<limit<<",\"old\":";
        metrics_json(j,p,A);
        string status="observed";
        bool arm_ok=true;
        if(is_static){
            auto s=static17(p,f.tape);
            result=std::move(s.tape);B=full_trace(p,result,cap);
            if(cap==20)req(B.peak<=20,"static17 peak bound");
            j<<",\"omitted\":";
            mask_json(j,s.banned);
            j<<",\"mesh\":"<<s.mesh<<",\"unique\":"<<s.unique<<",\"pure_omitted\":"<<s.pure_banned;
        }else if(probe){
            req(p.h<=80&&bounds.size()==4&&paused.size()%2==0,"probe range");
            Win w{bounds[0],bounds[1],bounds[2],bounds[3],edited,{}};
            for(int i=0;i<int(paused.size());i+=2)w.pause.push_back({paused[i],paused[i+1]});
            auto r=solve_window(p,f.tape,A,cap,w,exact);arm_ok=r.found;status=r.status;
            j<<",\"probe_found\":"<<(arm_ok?"true":"false")<<",\"probe_failed_at\":"<<r.failed_at<<",\"probe_window\":";
            win_json(j,w);j<<",\"probe_stats\":";stats_json(j,r.stats);
            if(r.exact_failed_colour>=0)
                j<<",\"exact_failed_colour\":"<<r.exact_failed_colour<<",\"exact_old_units\":"<<r.exact_old_units
                 <<",\"exact_needed_units\":"<<r.exact_needed_units;
            if(arm_ok){
                copy(r.tape.begin(),r.tape.end(),result.begin()+w.lo);B=full_trace(p,result,cap);
                auto rows=confirm_patch(p,f.tape,A,result,B,cap,w,exact);
                j<<",\"probe_delta_error_points\":"<<err_points(r.dn)<<",\"probe_delta_chunks\":"<<r.dc<<",\"probe_rows\":";
                row_reports(j,rows,p.k);
            }
        }else if(mode!="baseline"){
            auto r=repair(p,f.tape,cap,mode=="w16-triple"?3:2,limit,exact);
            result=std::move(r.tape); B=std::move(r.m); status=r.status;
            j<<",\"bands\":[";
            bool first=true;for(const auto& e:r.events){if(!first)j<<',';first=false;event_json(j,e,p.k);}j<<']';
        }
        if(status=="observed")status=(B.feasible(p.T)?"complete":(B.faults.empty()?"time_or_turn_limit":"capacity_overflow"));
        const bool certified=arm_ok&&B.feasible(p.T);
        const bool emit=certified&&!out.empty();
        j<<",\"status\":\""<<status<<"\",\"tape_model_feasible\":"<<(certified?"true":"false")
         <<",\"emitted_tape\":"<<(emit?"true":"false")<<",\"result\":";
        metrics_json(j,p,B);j<<"}\n";
        if(emit){
            ofstream os(out);req(bool(os),"open new output");write_tape(os,p,result);os.close();req(bool(os),"write output");
        }
        ofstream os(report);req(bool(os),"open report");os<<j.str();os.close();req(bool(os),"write report");
        return 0;
    }catch(const exception& e){cerr<<"q19_w16: "<<e.what()<<'\n';return 2;}
}
