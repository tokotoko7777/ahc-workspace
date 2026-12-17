#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;
using I = int64_t;
using U = uint64_t;

static void need(bool ok, const string& reason) {
    if (!ok) throw runtime_error(reason);
}
static U bit(int n) { return U{1} << n; }
static U months(int p, int d) { return bit(d+1)-bit(p); }
static U mix(U x) {
    x+=0x9e3779b97f4a7c15ULL;
    x=(x^(x>>30))*0xbf58476d1ce4e5b9ULL;
    x=(x^(x>>27))*0x94d049bb133111ebULL;
    return x^(x>>31);
}
struct Type { int s,d,cap; };
struct Job {
    int id,type,v,p;
    char role='M';
    bool pin=false, live=true;
};
struct Book {
    string name;
    int n,t,root;
    vector<pair<int,int>> edges;
    vector<U> adj;
    vector<vector<int>> adj_list; // independent validators use lists
    vector<Type> types;
    vector<int> type_of_id;
    vector<Job> parent;
    string scope;
};
static int worth(const Book& b, int type) {
    const auto& s=b.types.at(type);
    return s.d-s.s+1;
}
static int objective(const Book& b, const vector<Job>& out) {
    int z=0;
    for(const auto& x:out) if(x.live) z+=worth(b,x.type);
    return z;
}
static string canon(const vector<Job>& out) {
    vector<array<int,3>> z;
    for(const auto& x:out) if(x.live) z.push_back({x.id,x.v,x.p});
    sort(z.begin(),z.end());
    string ans;
    for(auto l:z) ans+=to_string(l[0])+":"+to_string(l[1])+":"+to_string(l[2])+";";
    return ans;
}
static U flood(const Book& b, U open, U initial) {
    U todo=open&initial, reached=todo;
    while(todo) {
        int v=countr_zero(todo);
        todo&=todo-1;
        U more=b.adj[v]&open&~reached;
        reached|=more; todo|=more;
    }
    return reached;
}
static vector<Book> load_books(istream& in) {
    auto token=[&](const string& want) {
        string got;
        need(bool(in>>got)&&got==want,"expected "+want+", saw "+got);
    };
    token("AHC023_PHASE_CUT_TOYS_V1");
    int nn=0; need(bool(in>>nn)&&1<=nn&&nn<=30,"fixture count");
    vector<Book> out;
    set<string> seen;
    for(int j=0;j<nn;j++) {
        token("CASE"); Book b{};
        need(bool(in>>b.name>>b.n>>b.t>>b.root),"case header");
        need(seen.insert(b.name).second&&1<=b.n&&b.n<=32&&2<=b.t&&b.t<=60
             &&0<=b.root&&b.root<b.n,"case dimensions");
        b.adj.assign(b.n,0); b.adj_list.resize(b.n);
        int m;
        token("EDGES"); need(bool(in>>m)&&0<=m&&m<=64,"edge count");
        for(int e=0;e<m;e++) {
            int u,v;
            need(bool(in>>u>>v)&&0<=u&&u<b.n&&0<=v&&v<b.n&&u!=v
                 &&!(b.adj[u]&bit(v)),"edge");
            b.edges.emplace_back(u,v);
            b.adj[u]|=bit(v); b.adj[v]|=bit(u);
            b.adj_list[u].push_back(v); b.adj_list[v].push_back(u);
        }
        need(flood(b,bit(b.n)-1,bit(b.root))==bit(b.n)-1,"original graph disconnected");
        token("TYPES"); need(bool(in>>m)&&1<=m&&m<=120,"type count");
        set<pair<int,int>> ts;
        for(int i=0;i<m;i++) {
            Type t{};
            need(bool(in>>t.s>>t.d>>t.cap)&&1<=t.s&&t.s<t.d&&t.d<=b.t
                 &&0<t.cap&&t.cap<=30&&ts.emplace(t.s,t.d).second,"type");
            b.types.push_back(t);
            b.type_of_id.insert(b.type_of_id.end(),t.cap,i);
        }
        token("SCOPE");
        need(bool(in>>b.scope)&&int(b.scope.size())==b.n
             &&b.scope.find_first_not_of("01")==string::npos,"scope");
        token("PARENT"); need(bool(in>>m)&&0<=m&&m<=int(b.type_of_id.size()),"parent count");
        for(int i=0;i<m;i++) {
            Job q{};
            need(bool(in>>q.id>>q.v>>q.p>>q.role)&&0<=q.id&&q.id<int(b.type_of_id.size())
                 &&0<=q.v&&q.v<b.n&&(q.role=='A'||q.role=='F'||q.role=='M'),"parent job");
            q.type=b.type_of_id[q.id];
            b.parent.push_back(q);
        }
        token("END");
        out.push_back(move(b));
    }
    string tail; need(!(in>>tail),"unexpected input after fixtures");
    return out;
}
static vector<Job> pins_for(const Book& b, char arm) {
    vector<Job> r;
    for(auto a:b.parent) if(a.role=='A'||(a.role=='F'&&arm=='F')||b.scope[a.v]=='0') {
        a.pin=true; r.push_back(a);
    }
    return r;
}

// Two reference validators. They do not use the optimizing mask/BFS or its cut list.
static bool shape_ok(const Book& b,const vector<Job>& a,const vector<Job>& pins) {
    vector<int> seen(b.type_of_id.size(),-1);
    vector<vector<int>> reserved(b.n,vector<int>(b.t+1,-1));
    for(int i=0;i<int(a.size());i++) if(a[i].live) {
        const auto& x=a[i];
        if(x.id<0||x.id>=int(seen.size())||x.type!=b.type_of_id[x.id]||seen[x.id]!=-1
           ||x.v<0||x.v>=b.n||x.p<1||x.p>b.types[x.type].s) return false;
        seen[x.id]=i;
        if(b.scope[x.v]=='0') {
            bool old=false;
            for(const auto& p:b.parent) old|=p.id==x.id&&p.v==x.v&&p.p==x.p;
            if(!old) return false;
        }
        for(int m=x.p;m<=b.types[x.type].d;m++) {
            if(reserved[x.v][m]!=-1) return false;
            reserved[x.v][m]=x.id;
        }
    }
    for(auto x:pins) {
        if(seen[x.id]<0) return false;
        const auto& y=a[seen[x.id]];
        if(x.v!=y.v||x.p!=y.p||x.type!=y.type) return false;
    }
    return true;
}
static bool can_enter(const Book& b,const vector<int>& occupied, int target) {
    if(b.root==target) return true;
    if(occupied[b.root]>=0) return false;
    vector<char> seen(b.n,0);
    vector<int> q{b.root}; seen[b.root]=1;
    for(size_t i=0;i<q.size();i++) for(int v:b.adj_list[q[i]]) {
        if(v==target) return true;
        if(!seen[v]&&occupied[v]<0){seen[v]=1;q.push_back(v);}
    }
    return false;
}
static bool literal(const Book& b,const vector<Job>& a) {
    vector<int> occ(b.n,-1);
    vector<vector<int>> plant(b.t+1),harvest(b.t+1);
    for(int i=0;i<int(a.size());i++) if(a[i].live) {
        plant[a[i].p].push_back(i);
        harvest[b.types[a[i].type].d].push_back(i);
    }
    auto month=[&](const vector<int>& jobs,bool h) {
        auto dfs=[&](auto&& self,U rem)->bool {
            if(!rem) return true;
            for(U q=rem;q;q&=q-1) {
                int j=countr_zero(q),i=jobs[j],v=a[i].v,old=occ[v];
                if(old!=(h?i:-1)||!can_enter(b,occ,v)) continue;
                occ[v]=h?-1:i;
                if(self(self,rem^bit(j))) return true;
                occ[v]=old;
            }
            return false;
        };
        // Closed interval occupancy allows at most one action/site in each event kind.
        return dfs(dfs,bit(int(jobs.size()))-1);
    };
    for(int d=1;d<=b.t;d++)
        if(!month(plant[d],false)||!month(harvest[d],true)) return false;
    return true;
}
static bool phase_independent(const Book& b,const vector<Job>& a) {
    vector<int> q; q.reserve(b.n);
    for(int d=0;d<=b.t;d++) {
        vector<char> busy(b.n,0),wanted(b.n,0); bool any=false;
        for(const auto& x:a) if(x.live) {
            int h=b.types[x.type].d;
            if(x.p<=d&&d<h) busy[x.v]=1;
            if(x.p==d+1||h==d) {wanted[x.v]=1;any=true;}
        }
        if(!any) continue;
        vector<char> seen(b.n,0); q.clear();
        if(!busy[b.root]){q.push_back(b.root);seen[b.root]=1;}
        for(size_t i=0;i<q.size();i++) for(int v:b.adj_list[q[i]])
            if(!busy[v]&&!seen[v]) {seen[v]=1;q.push_back(v);}
        for(int v=0;v<b.n;v++) if(wanted[v]&&!seen[v]) return false;
    }
    return true;
}
static bool checked_legal(const Book& b,const vector<Job>& a,const vector<Job>& pins) {
    if(!shape_ok(b,a,pins)) return false;
    bool one=literal(b,a),two=phase_independent(b,a);
    need(one==two,"independent rules disagree: "+b.name);
    return one;
}
struct Truth {
    long long finished=0,legal=0;
    int best=-1; bool closed=false;
    vector<Job> witness;
};
static Truth brute(const Book& b,const vector<Job>& pins) {
    Truth z;
    vector<Job> a=pins;
    vector<U> occupied(b.n,0);
    vector<char> frozen(b.type_of_id.size(),0);
    for(auto x:pins) {
        frozen[x.id]=1; occupied[x.v]|=months(x.p,b.types[x.type].d);
    }
    constexpr long long TRUTH_CAP=500000;
    bool limit=false;
    auto dfs=[&](auto&& self,int id,int value)->void {
        if(limit) return;
        while(id<int(frozen.size())&&frozen[id]) ++id;
        if(id==int(frozen.size())) {
            if(z.finished==TRUTH_CAP) {limit=true;return;}
            ++z.finished;
            if(checked_legal(b,a,pins)) {
                ++z.legal;
                if(value>z.best) {z.best=value;z.witness=a;}
            }
            return;
        }
        self(self,id+1,value);
        int k=b.type_of_id[id]; const auto t=b.types[k];
        for(int v=0;v<b.n&&!limit;v++) if(b.scope[v]=='1')
            for(int p=1;p<=t.s&&!limit;p++) {
                U m=months(p,t.d);
                if(occupied[v]&m) continue;
                occupied[v]|=m; a.push_back({id,k,v,p});
                self(self,id+1,value+worth(b,k));
                a.pop_back(); occupied[v]^=m;
            }
    };
    dfs(dfs,0,objective(b,pins));
    z.closed=!limit;
    return z;
}

struct Key {
    int t,u,kind;
    U cut;
    auto operator<=>(const Key&) const = default;
};
struct Demand {
    Key k;
    int who;
};
struct Scan {
    int failed=0, root_failed=0, double_phase=0, root_harvest=0;
    vector<U> blocked, tasks_h, tasks_p;
    vector<int> owner;
    vector<Demand> bad, separate;
};
static Scan inspect(const Book& b,const vector<Job>& a, bool need_cuts) {
    Scan s;
    s.blocked.assign(b.t+1,0); s.tasks_h.assign(b.t+1,0); s.tasks_p.assign(b.t+1,0);
    vector<vector<pair<int,int>>> events(b.t+1);
    if(need_cuts) s.owner.assign((b.t+1)*b.n,-1);
    for(int i=0;i<int(a.size());i++) if(a[i].live) {
        const auto& x=a[i]; int end=b.types[x.type].d;
        U one=bit(x.v);
        events[x.p-1].emplace_back(i,0); s.tasks_p[x.p-1]|=one;
        events[end].emplace_back(i,1); s.tasks_h[end]|=one;
        if(x.v==b.root) ++s.root_harvest;
        for(int d=x.p;d<end;d++) {
            need(!(s.blocked[d]&one),"engine got overlapping job occupancy");
            s.blocked[d]|=one;
            if(need_cuts) s.owner[d*b.n+x.v]=i;
        }
    }
    const U full=bit(b.n)-1;
    for(int d=0;d<=b.t;d++) if(!events[d].empty()) {
        s.double_phase+=popcount(s.tasks_h[d]&s.tasks_p[d]);
        const U free=full^s.blocked[d],reached=flood(b,free,bit(b.root));
        for(auto [ix,h]:events[d]) if(!(reached&bit(a[ix].v))) {
            need(free&bit(a[ix].v),"job event on a cell blocked by some other crop");
            ++s.failed;
            if(!(free&bit(b.root))) ++s.root_failed;
            if(need_cuts) s.bad.push_back({{d,a[ix].v,h,0},ix});
        }
        if(!need_cuts) continue;
        U parts=free&~reached;
        while(parts) {
            U component=flood(b,free,parts&(-parts));
            U boundary=0; parts&=~component;
            for(U w=component;w;w&=w-1) boundary|=b.adj[countr_zero(w)];
            boundary&=~component;
            need(boundary&&!(boundary&~s.blocked[d]),"boundary proof false");
            int best=-1, kind=-1;
            for(auto [i,h]:events[d]) if(component&bit(a[i].v)) {
                auto rank=[&](int z,int k){ return tuple{-worth(b,a[z].type),a[z].v,k,z}; };
                if(best<0||rank(i,h)<rank(best,kind)) {best=i;kind=h;}
            }
            if(best<0) continue;
            Key k{d,a[best].v,kind,boundary};
            need(!(flood(b,full&~boundary,bit(b.root))&bit(k.u)),"cut is not static");
            s.separate.push_back({k,best});
            // The same component boundary is valid for each failed requirement.
            for(auto& x:s.bad) if(x.k.t==d&&(component&bit(x.k.u))) x.k.cut=boundary;
        }
    }
    return s;
}

enum Step {
    Enter, Sweep, PricePlane, Lane, LaneOracle, Raw, Update, StockTry, AccessTry,
    InsideTrial, RepairScan, Validate, Commit, FillIter, FillProbe, Done, COUNT
};
static constexpr array<const char*,COUNT> names={
    "enter","sweep","price_plane","lane","lane_oracle","raw","update","stock_try","access_try",
    "inside_trial","repair_scan","validate","commit","fill_iter","fill_probe","done"
};
struct Stop {};
struct Work {
    int cap;
    vector<Step> taken;
    optional<Step> stopped;
    int rollback=0,unwound=0,trial_depth=0;
    explicit Work(int c):cap(c){}
    void tick(Step s) {
        if(cap>=0&&int(taken.size())==cap) {stopped=s;throw Stop{};}
        taken.push_back(s);
    }
};
struct Undo {
    Job& q;
    Work& w;
    int uncaught;
    explicit Undo(Job& x, Work& work):q(x),w(work),uncaught(uncaught_exceptions()) {
        need(q.live&&!q.pin,"illegal trial drop");
        q.live=false; ++w.trial_depth;
    }
    ~Undo() {
        q.live=true;
        --w.trial_depth; ++w.rollback;
        if(uncaught_exceptions()>uncaught) ++w.unwound;
    }
};
struct Prices {
    vector<vector<I>> block,plant,harvest;
    vector<I> stock;
};
static Prices price_plane(const Book& b,const vector<I>& eta,const map<Key,I>& ledger) {
    Prices z;
    z.block=z.plant=z.harvest=vector<vector<I>>(b.n,vector<I>(b.t+1,0));
    z.stock=eta;
    for(auto [k,l]:ledger) if(l>0) {
        (k.kind?z.harvest:z.plant)[k.u][k.t]+=l;
        for(U r=k.cut;r;r&=r-1) z.block[countr_zero(r)][k.t]+=l;
    }
    return z;
}
static U priority(U salt,int v,int x,int y,int z) {
    return mix(salt^(U(v+1)<<32)^(U(x+2)<<23)^(U(y+2)<<12)^U(z+2));
}
static constexpr I RATE=16, STOCK_STEP=8, CUT_STEP=12;

struct GapOut {
    I value;
    vector<Job> jobs;
    size_t transitions;
};
static GapOut one_gap(const Book& b,const Prices& z,const vector<int>& rem,
                      int v,int L,int R,U salt,Work& w) {
    constexpr I neg=-(I(1)<<58);
    vector<I> f(b.t+1,0),mp(b.t+1,neg),pre(b.t+1,0);
    vector<int> mp_start(b.t+1,-1),selected(b.t+1,-1),predecessor(b.t+1,-1);
    vector<vector<int>> by_day(b.t+1);
    for(int i=0;i<int(b.types.size());i++) {
        const auto k=b.types[i];
        if(rem[i]>0&&L<=k.s&&k.d<=R) by_day[k.d].push_back(i);
    }
    for(int d=1;d<=b.t;d++) pre[d]=pre[d-1]+z.block[v][d-1];
    size_t n=0;
    for(int d=L;d<=R;d++) {
        const auto cur=f[d-1]+pre[d]-z.plant[v][d-1];
        const bool take=cur>mp[d-1]||(cur==mp[d-1]&&priority(salt,v,0,d,L)<
                                       priority(salt,v,0,mp_start[d-1],L));
        mp[d]=take?cur:mp[d-1]; mp_start[d]=take?d:mp_start[d-1];
        f[d]=f[d-1]; predecessor[d]=d-1;
        for(int k:by_day[d]) {
            ++n;
            const int S=b.types[k].s, p=mp_start[S];
            need(L<=p&&p<=S&&S<d,"max prefix predecessor");
            I score=RATE*worth(b,k)-z.stock[k]-pre[d]-z.harvest[v][d]+mp[S];
            if(score>f[d]||(score==f[d]&&priority(salt,v,k,d,p)<
               priority(salt,v,selected[d],d,predecessor[d]+1))) {
                f[d]=score; selected[d]=k;predecessor[d]=p-1;
            }
        }
    }
    w.tick(LaneOracle);
    // Independent explicit-all-P recurrence for every solved gap and each D.
    vector<I> ref(b.t+1,0);
    for(int d=L;d<=R;d++) {
        ref[d]=ref[d-1];
        for(int k=0;k<int(b.types.size());k++) if(rem[k]>0&&b.types[k].d==d) {
            for(int p=L;p<=b.types[k].s;p++) {
                I q=RATE*worth(b,k)-z.stock[k]-z.plant[v][p-1]-z.harvest[v][d]+ref[p-1];
                for(int t=p;t<d;t++) q-=z.block[v][t];
                ref[d]=max(ref[d],q);
            }
        }
        need(f[d]==ref[d],"priced prefix DP disagrees with every-start oracle");
    }
    vector<Job> chosen;
    I got=0;
    for(int d=R;d>=L;d=predecessor[d]) if(selected[d]>=0) {
        int k=selected[d],p=predecessor[d]+1;
        got+=RATE*worth(b,k)-z.stock[k]-z.plant[v][p-1]-z.harvest[v][d]
             -(pre[d]-pre[p]);
        chosen.push_back({-1,k,v,p});
    }
    need(got==f[R],"priced DP backtrack value");
    reverse(chosen.begin(),chosen.end());
    return {f[R],move(chosen),n};
}
static vector<int> stock_count(const Book& b, const vector<Job>& a) {
    vector<int> seen(b.types.size(),0);
    for(auto x:a) if(x.live) ++seen[x.type];
    return seen;
}
static vector<Job> realize_ids(const Book& b,const vector<Job>& a) {
    vector<Job> out;
    vector<char> used(b.type_of_id.size(),0);
    for(auto y:a) if(y.live) {
        if(y.pin) {
            need(y.id>=0&&y.id<int(used.size())&&!used[y.id]&&b.type_of_id[y.id]==y.type,"fixed ID");
            used[y.id]=1;
        } else y.id=-1;
        out.push_back(y);
    }
    sort(out.begin(),out.end(),[](const auto& x,const auto& y) {
        return tie(x.v,x.p,x.type,x.id)<tie(y.v,y.p,y.type,y.id);
    });
    for(auto& x:out) if(x.id<0) {
        for(const auto& y:b.parent) if(x.v==y.v&&x.p==y.p&&x.type==y.type&&!used[y.id]) {
            x.id=y.id; used[x.id]=1; break;
        }
    }
    for(auto& x:out) if(x.id<0) {
        for(int j=0;j<int(used.size());j++) if(!used[j]&&b.type_of_id[j]==x.type) {
            x.id=j;used[j]=1;break;
        }
        need(x.id>=0,"materialization exceeds type stock");
    }
    sort(out.begin(),out.end(),[](const auto& x,const auto& y){return x.id<y.id;});
    return out;
}
struct Iteration {
    int number=0,rawval=0,raw_fail=0,raw_excess=0,raw_root=0,
        after_stock=0,stock_fail=0,stock_removed=0,cuts_added=0,
        final_fail=0,repair_removed=0,repaired=0,filled=0,
        added=0,best=0,double_at_final=0,root_work_final=0;
    size_t transitions=0,gaps=0,cuts_known=0;
    I inner_value=0, dual_bound_ticks=0, cut_mass=0,stock_mass=0;
};
struct CommitReceipt { int steps, value; string output; };
struct Run {
    Work w;
    vector<Job> best;
    vector<CommitReceipt> history;
    vector<Iteration> iters;
    int value;
    explicit Run(int cap,const Book& b):w(cap),best(b.parent),value(objective(b,b.parent)){}
};
static void cert_and_consider(const Book& b,const vector<Job>& pins,const vector<Job>& x,Run& r) {
    r.w.tick(Validate);
    auto out=realize_ids(b,x);
    need(checked_legal(b,out,pins),"attempted to use illegal candidate: "+b.name);
    int val=objective(b,out);
    if(val<=r.value) return;
    r.w.tick(Commit);
    r.best=move(out); r.value=val;
    r.history.push_back({int(r.w.taken.size()),val,canon(r.best)});
}
static int drop_best(const Book& b, vector<Job>& a,const Scan& s,
                     const vector<int>& options, bool stock, U salt,Work& w) {
    int best=-1, gained=0, loss=0;
    for(int i:options) if(a[i].live&&!a[i].pin) {
        w.tick(stock?StockTry:AccessTry);
        int reduced;
        {
            Undo guard(a[i],w);
            w.tick(InsideTrial);
            reduced=inspect(b,a,false).failed;
        }
        int gain=s.failed-reduced, cost=worth(b,a[i].type);
        need(gain>=0,"deletion increased inaccessible work");
        if(best<0||gain*loss>gained*cost||(gain*loss==gained*cost&&
           make_pair(cost,priority(salt,a[i].v,a[i].type,a[i].p,1))<
           make_pair(loss,priority(salt,a[best].v,a[best].type,a[best].p,1)))) {
            best=i;gained=gain;loss=cost;
        }
    }
    need(best>=0,"frozen jobs cannot be repaired by deleting movable jobs");
    a[best].live=false;
    return best;
}
static void patch(const Book& b,vector<Job>& a, U salt,Iteration& x,Work& w) {
    auto cnt=stock_count(b,a);
    for(int k=0;k<int(b.types.size());k++) {
        while(cnt[k]>b.types[k].cap) {
            w.tick(RepairScan);
            auto s=inspect(b,a,false);
            vector<int> options;
            for(int i=0;i<int(a.size());i++) if(a[i].live&&!a[i].pin&&a[i].type==k)
                options.push_back(i);
            drop_best(b,a,s,options,true,salt,w);
            --cnt[k]; ++x.stock_removed;
        }
    }
    x.after_stock=objective(b,a);
    for(int iter=0;;iter++) {
        w.tick(RepairScan);
        auto s=inspect(b,a,true);
        if(!iter) x.stock_fail=s.failed;
        if(!s.failed) {x.final_fail=s.failed;break;}
        vector<char> allowed(a.size(),0);
        for(const auto& q:s.bad) {
            need(q.k.cut,"missing repair separator");
            if(!a[q.who].pin) allowed[q.who]=1;
            for(U m=q.k.cut;m;m&=m-1) {
                const int v=countr_zero(m),i=s.owner[q.k.t*b.n+v];
                need(i>=0&&a[i].live,"separator not occupied");
                if(!a[i].pin) allowed[i]=1;
            }
        }
        vector<int> options;
        for(int i=0;i<int(a.size());i++) if(allowed[i]) options.push_back(i);
        drop_best(b,a,s,options,false,salt,w); ++x.repair_removed;
    }
    x.repaired=objective(b,a);
}
static void greedy_insert(const Book& b,vector<Job>& a, U salt,Iteration& x, Work& w) {
    auto cnt=stock_count(b,a);
    vector<U> occ(b.n,0);
    for(auto q:a) if(q.live) occ[q.v]|=months(q.p,b.types[q.type].d);
    vector<int> ranked(b.types.size()); iota(ranked.begin(),ranked.end(),0);
    sort(ranked.begin(),ranked.end(),[&](int a,int c) {
        return make_pair(-worth(b,a),a)<make_pair(-worth(b,c),c);
    });
    for(;;) {
        w.tick(FillIter);
        struct Proposed {Job x; U rank;};
        vector<Proposed> z;
        for(int k:ranked) if(cnt[k]<b.types[k].cap) {
            for(int v=0;v<b.n;v++) if(b.scope[v]=='1')
                for(int p=1;p<=b.types[k].s;p++)
                    if(!(occ[v]&months(p,b.types[k].d)))
                        z.push_back({{-1,k,v,p},priority(salt,v,k,p,2)});
        }
        sort(z.begin(),z.end(),[&](const auto& a,const auto& d) {
            return tuple{-worth(b,a.x.type),a.rank,a.x.v,a.x.p,a.x.type}<
                   tuple{-worth(b,d.x.type),d.rank,d.x.v,d.x.p,d.x.type};
        });
        bool kept=false;
        for(auto q:z) {
            w.tick(FillProbe);
            a.push_back(q.x);
            if(!inspect(b,a,false).failed) {
                occ[q.x.v]|=months(q.x.p,b.types[q.x.type].d);
                ++cnt[q.x.type]; ++x.added;kept=true;break;
            }
            a.pop_back();
        }
        if(!kept) break;
    }
    x.filled=objective(b,a);
}
static Run solve(const Book& b,char arm,int cap=-1) {
    const bool use_stock=arm!='Z',use_cut=arm=='F'||arm=='J';
    const auto pins=pins_for(b,arm);
    Run out(cap,b); Work& w=out.w;
    vector<I> eta(b.types.size(),0);
    map<Key,I> ledger;
    auto remaining=stock_count(b,pins);
    for(int i=0;i<int(b.types.size());i++) remaining[i]=b.types[i].cap-remaining[i];
    vector<U> initial_occ(b.n,0);
    for(auto j:pins) initial_occ[j.v]|=months(j.p,b.types[j.type].d);
    try {
        w.tick(Enter);
        for(int it=0;it<8;it++) {
            w.tick(Sweep);
            const U salt=mix(U(it)+0x382d9a48cab77ffbULL);
            Iteration x; x.number=it;
            w.tick(PricePlane);
            auto z=price_plane(b,eta,ledger);
            I priced_pins=0;
            for(const auto& j:pins) {
                int D=b.types[j.type].d,v=j.v;
                priced_pins+=RATE*worth(b,j.type)-eta[j.type]-z.plant[v][j.p-1]-z.harvest[v][D];
                for(int d=j.p;d<D;d++) priced_pins-=z.block[v][d];
            }
            x.inner_value=priced_pins;
            I price_constant=0;
            for(int k=0;k<int(eta.size());k++) price_constant+=eta[k]*b.types[k].cap;
            for(auto [c,val]:ledger) price_constant+=val*popcount(c.cut);
            vector<Job> a=pins;
            for(int v=0;v<b.n;v++) if(b.scope[v]=='1') {
                U occ=initial_occ[v];
                int l=1;
                while(l<=b.t) {
                    if(occ&bit(l)){++l;continue;}
                    int e=l; while(e+1<=b.t&&!(occ&bit(e+1))) ++e;
                    w.tick(Lane);
                    auto lane=one_gap(b,z,remaining,v,l,e,salt,w);
                    ++x.gaps;x.transitions+=lane.transitions;
                    x.inner_value+=lane.value;
                    a.insert(a.end(),lane.jobs.begin(),lane.jobs.end());
                    l=e+1;
                }
            }
            x.dual_bound_ticks=x.inner_value+price_constant;
            w.tick(Raw);
            const auto cnt=stock_count(b,a);
            const auto s=inspect(b,a,true);
            x.rawval=objective(b,a); x.raw_fail=s.failed; x.raw_root=s.root_failed;
            for(int k=0;k<int(b.types.size());k++) x.raw_excess+=max(0,cnt[k]-b.types[k].cap);
            w.tick(Update);
            if(use_stock) for(int k=0;k<int(eta.size());k++)
                eta[k]=max(I(0),eta[k]+STOCK_STEP*(cnt[k]-b.types[k].cap));
            for(auto e:s.separate) x.cuts_added+=ledger.emplace(e.k,0).second;
            x.cuts_known=ledger.size();
            if(use_cut) for(auto& [k,l]:ledger) {
                U want=(k.kind?s.tasks_h:s.tasks_p)[k.t];
                int error=popcount(k.cut&s.blocked[k.t])+int(bool(want&bit(k.u)))-popcount(k.cut);
                l=max(I(0),l+CUT_STEP*error);
            }
            for(auto j:eta) x.stock_mass+=j;
            for(auto [k,l]:ledger) x.cut_mass+=l;
            patch(b,a,salt,x,w);
            auto canon_state=inspect(b,a,false);
            x.double_at_final=canon_state.double_phase; x.root_work_final=canon_state.root_harvest;
            cert_and_consider(b,pins,a,out);
            greedy_insert(b,a,salt,x,w);
            cert_and_consider(b,pins,a,out);
            x.best=out.value;
            out.iters.push_back(x);
        }
        w.tick(Done);
    } catch(const Stop&) {
        need(w.stopped.has_value(),"missing stop step");
    }
    need(!w.trial_depth,"trial did not restore after stop");
    need(checked_legal(b,out.best,pins),"returned illegal incumbent");
    need(objective(b,out.best)==out.value&&out.value>=objective(b,b.parent),"lost incumbent");
    return out;
}

static void guard_edge_cases(const vector<Book>& cases) {
    const Book& r=cases.at(1);
    vector<Job> x=r.parent;
    // A planted root must be harvestable as the operation's own target.
    x[0].id=3;x[0].type=3; // X ends in month 2 at the root
    x[1].v=1;x[1].p=1;x[2].v=2;x[2].p=1;
    need(checked_legal(r,x,{}),"root target should be serviceable");
    auto connected=inspect(r,x,true);
    need(connected.root_harvest==1&&!connected.failed,"root crop expected");
    x.push_back({0,0,0,1}); // different ID on root before old harvest
    need(!checked_legal(r,x,{}),"overlap at the root accepted");
    x=r.parent;
    x.push_back(x.back());
    need(!checked_legal(r,x,{}),"duplicate ID accepted");
    // Force the exact same-cell two jobs in the committed starting schedule.
    const Book& d=cases.at(3);
    auto s=inspect(d,d.parent,true);
    need(s.double_phase==1&&s.failed==0,"same-cell boundary must admit both jobs");
    // Source r-g-u. Gate can be harvested in month 5, but cannot pass it to
    // plant the distal crop in month 5 (the geometry needs P-1 correctly).
    Book g{};
    g.name="pure_negative_phase";g.n=3;g.t=6;g.root=0;
    g.edges={{0,1},{1,2}};g.adj={bit(1),bit(0)|bit(2),bit(1)};
    g.adj_list={{1},{0,2},{1}};g.scope="111";
    g.types={{1,5,1},{5,6,1}};g.type_of_id={0,1};
    vector<Job> blocked={{0,0,1,1},{1,1,2,5}};
    need(shape_ok(g,blocked,{})&&!literal(g,blocked)&&!phase_independent(g,blocked)
         &&inspect(g,blocked,true).failed==1,"month order defect");
    blocked[1].p=1;
    need(checked_legal(g,blocked,{}),"same-day planting should use distal first");
}
int main(int argc,char** argv) {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    try {
        need(argc==2,"usage: phase_cut_fixed fixtures.txt");
        ifstream in(argv[1]); need(bool(in),"fixtures cannot open");
        const auto books=load_books(in);
        need(books.size()==9,"fixed suite must contain nine cases");
        guard_edge_cases(books);
        array<long long,4> sums{}, fresh_sums{}, fresh_worse{};
        constexpr array<char,4> arms{'F','Z','S','J'};
        long long total_truth=0,total_legal=0,total_stops=0,total_rollbacks=0,total_unwind=0;
        long long stock_removed=0,cut_removed=0,root_work=0,root_failed=0,both_work=0;
        int new_j_both=0,all_j_both=0; bool witnesses=true;
        for(int i=0;i<int(books.size());i++) {
            const auto& b=books[i];
            const auto f=pins_for(b,'F'),common=pins_for(b,'J');
            need(checked_legal(b,b.parent,f),"starting parent invalid: "+b.name);
            const string parent_bytes=canon(b.parent);
            const auto tf=brute(b,f),ta=brute(b,common);
            cout<<"oracle\t"<<b.name<<'\t'<<objective(b,b.parent)<<'\t'
                <<tf.best<<'\t'<<ta.best<<'\t'<<tf.finished<<'\t'<<ta.finished<<'\t'
                <<tf.legal<<'\t'<<ta.legal<<'\t'<<tf.closed<<'\t'<<ta.closed<<'\t'
                <<canon(tf.witness)<<'\t'<<canon(ta.witness)<<'\n';
            total_truth+=tf.finished+ta.finished;total_legal+=tf.legal+ta.legal;
            need(tf.closed&&ta.closed,"exact cap exhausted in "+b.name);
            need(tf.best<=ta.best&&tf.best>=objective(b,b.parent),"wrong exact brackets");
            if(i==0) need(tf.best==4&&ta.best==8,"terminal toy exact endpoints");
            if(i==1) need(tf.best==12&&ta.best==14,"three-ID toy exact endpoints");
            array<int,4> val{};
            for(int j=0;j<int(arms.size());j++) {
                const char arm=arms[j];
                const auto bins=pins_for(b,arm);
                auto s=solve(b,arm);
                need(!s.w.stopped&&s.iters.size()==8,"full run did not finish");
                const int exact=arm=='F'?tf.best:ta.best,score0=objective(b,b.parent);
                for(const auto& q:s.iters) {
                    need(q.dual_bound_ticks>=I(exact)*RATE,"bad constrained upper bound");
                    need(q.final_fail==0&&q.filled>=q.repaired&&q.best<=exact,"illegal or too high");
                    cout<<"sweep\t"<<b.name<<'\t'<<arm<<'\t'<<q.number<<'\t'
                        <<q.rawval<<'\t'<<q.raw_excess<<'\t'<<q.raw_fail<<'\t'<<q.raw_root<<'\t'
                        <<q.after_stock<<'\t'<<q.stock_fail<<'\t'<<q.repaired<<'\t'<<q.filled<<'\t'<<q.best<<'\t'
                        <<q.stock_removed<<'\t'<<q.repair_removed<<'\t'<<q.added<<'\t'<<q.cuts_added<<'\t'
                        <<q.cuts_known<<'\t'<<q.stock_mass<<'\t'<<q.cut_mass<<'\t'
                        <<q.gaps<<'\t'<<q.transitions<<'\t'<<q.inner_value<<'\t'<<q.dual_bound_ticks<<'\t'
                        <<q.double_at_final<<'\t'<<q.root_work_final<<'\n';
                    stock_removed+=q.stock_removed;cut_removed+=q.repair_removed;
                    root_work+=q.root_work_final;root_failed+=q.raw_root;both_work+=q.double_at_final;
                    if(arm=='Z') need(q.stock_mass+q.cut_mass==0,"zero arm got a price");
                    if(arm=='S') need(q.cut_mass==0,"stock arm got a cut price");
                }
                need(s.value<=exact&&s.value>=score0,"run outside exact brackets");
                val[j]=s.value; sums[j]+=s.value;
                if(i>=4) {fresh_sums[j]+=s.value; fresh_worse[j]+=s.value<val[0];}
                cout<<"run\t"<<b.name<<'\t'<<arm<<'\t'<<score0<<'\t'<<s.value<<'\t'<<exact<<'\t'
                    <<s.w.taken.size()<<'\t'<<s.history.size()<<'\t'<<s.w.rollback<<'\t'<<canon(s.best)<<'\n';
                set<int> stops{0,int(s.w.taken.size())-1};
                set<Step> step_types;
                for(int k=0;k<int(s.w.taken.size());k++)
                    if(step_types.insert(s.w.taken[k]).second) stops.insert(k);
                for(auto c:s.history) {
                    stops.insert(c.steps-1);
                    if(c.steps<int(s.w.taken.size())) stops.insert(c.steps);
                }
                if(i==2&&arm=='J') for(int k=0;k<int(s.w.taken.size());k++) stops.insert(k);
                int unwind=0;
                for(int stop:stops) {
                    auto r=solve(b,arm,stop);
                    need(r.w.stopped==s.w.taken[stop]&&int(r.w.taken.size())==stop,
                         "wrong interruption position");
                    int value=score0; string expected=parent_bytes;
                    for(auto c:s.history) if(c.steps<=stop) {value=c.value;expected=c.output;}
                    need(r.value==value&&canon(r.best)==expected,"stopped output not exact committed prefix");
                    need(checked_legal(b,r.best,bins)&&canon(b.parent)==parent_bytes,"lost protected parent");
                    if(*r.w.stopped==InsideTrial) need(r.w.unwound==1,"missing in-trial rollback");
                    unwind+=r.w.unwound; ++total_stops;
                }
                total_rollbacks+=s.w.rollback;total_unwind+=unwind;
                cout<<"stops\t"<<b.name<<'\t'<<arm<<'\t'<<stops.size()<<'\t'<<s.w.taken.size()
                    <<'\t'<<step_types.size()<<'\t'<<unwind<<'\n';
            }
            if(i<2&&val[3]!=ta.best) witnesses=false;
            if(val[3]>val[1]&&val[3]>val[2]) {
                ++all_j_both; if(i>=4) ++new_j_both;
            }
        }
        need(stock_removed>0&&cut_removed>0&&root_work>0&&root_failed>0&&both_work>0
             &&total_rollbacks>0&&total_unwind>0,"missing mandatory fixed mechanism coverage");
        for(int j=0;j<int(arms.size());j++)
            cout<<"aggregate\t"<<arms[j]<<'\t'<<sums[j]<<'\t'<<fresh_sums[j]<<'\t'<<fresh_worse[j]<<'\n';
        cout<<"quality\twitnesses\t"<<witnesses<<"\tJ_beats_Z_and_S_all\t"<<all_j_both
            <<"\tJ_beats_Z_and_S_fresh\t"<<new_j_both<<'\n';
        cout<<"audit\tbrute_leaves\t"<<total_truth<<"\tbrute_legal\t"<<total_legal
            <<"\tstops\t"<<total_stops<<"\trollbacks_full_runs\t"<<total_rollbacks
            <<"\trollback_on_stop\t"<<total_unwind<<"\tstock_deleted\t"<<stock_removed
            <<"\tcut_deleted\t"<<cut_removed<<"\troot_work\t"<<root_work
            <<"\troot_failed_raw\t"<<root_failed<<"\ttwo_work_same_phase\t"<<both_work<<'\n';
        return 0;
    } catch(const exception& e) {
        cerr<<"FAIL: "<<e.what()<<'\n';
        return 1;
    }
}

