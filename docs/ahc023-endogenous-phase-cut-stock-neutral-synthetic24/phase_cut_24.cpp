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

struct Hand {
    string name,kind,scope;
    int t,width,bypass,want, wvalue,bad_legal,root;
    U cut;
};
static vector<Hand> load_hand(istream& in) {
    string hdr;
    getline(in,hdr);
    need(hdr=="case\tkind\tt\twidth\tbypass\tcut_mask\troot\twant_opt\twitness_W\tbad_witness_legal\tscope",
         "hand truth columns changed");
    vector<Hand> h;
    while(in.peek()!=EOF) {
        Hand m{};
        need(bool(in>>m.name>>m.kind>>m.t>>m.width>>m.bypass>>m.cut>>m.root
                    >>m.want>>m.wvalue>>m.bad_legal>>m.scope),"hand truth row");
        h.push_back(m);
        in>>ws;
    }
    need(h.size()==24,"hand truth count");
    return h;
}
static string pairkey(const Hand& h) { return h.kind+to_string(h.width)+"t"+to_string(h.t); }
static vector<pair<Book,Hand>> joined(vector<Book> b,vector<Hand> h) {
    map<string,Hand> hand;
    for(auto a:h) need(hand.emplace(a.name,a).second,"hand name duplicate");
    vector<pair<Book,Hand>> a;
    for(auto& x:b) {
        need(hand.count(x.name),"fixture missing from hand truth");
        auto g=hand.at(x.name);
        need(x.scope==g.scope && x.root==g.root && x.t==g.t+3
             && 3<=g.t && g.t<=6 && x.root==3 && x.n==9
             && (g.kind=="G"||(g.kind=="M"&&g.width==2))
             && (g.width==1||g.width==2) && (g.bypass==0||g.bypass==1)
             && g.cut==(g.width==1?2:130),"fixture hand specification");
        need(bool(x.adj[4]&bit(5))==bool(g.bypass),"m--w bypass mismatch");
        need(bool(x.adj[7]&bit(8))==(g.width==2),"width edge mismatch");
        need(g.bad_legal==g.bypass,"hand witness legality mismatch");
        a.emplace_back(move(x),move(g));
    }
    sort(a.begin(),a.end(),[](const auto& x,const auto& y) {
        return tuple{pairkey(x.second),x.second.bypass}<tuple{pairkey(y.second),y.second.bypass};
    });
    array<int,2> positive{};
    for(size_t i=0;i<a.size();i+=2) {
        const auto& [x,h]=a[i]; const auto& [y,k]=a[i+1];
        need(h.bypass==0&&k.bypass==1&&pairkey(h)==pairkey(k),"unpaired witness");
        need(x.scope==y.scope&&canon(x.parent)==canon(y.parent)
             &&x.types.size()==y.types.size()&&x.n==y.n&&x.t==y.t,
             "pair changes other than the edge");
        for(int j=0;j<int(x.types.size());j++) {
            auto u=x.types[j],v=y.types[j];
            need(tie(u.s,u.d,u.cap)==tie(v.s,v.d,v.cap),"pair changes inventory");
        }
        for(int u=0;u<x.n;u++)
            need((x.adj[u]^y.adj[u])==(u==4?bit(5):u==5?bit(4):0),"pair changes extra edge");
        ++positive[h.kind=="M"];
    }
    need(positive==array{8,4},"incorrect closed denominator");
    return a;
}

struct Choice {
    int v,k,p;
    auto operator<=>(const Choice&) const = default;
};
struct Assets {
    vector<Job> pins;
    vector<int> left,vars;
    vector<U> pinned_occ;
    vector<Choice> tape;
    map<Choice,int> tape_id;
    vector<Key> keys;
    U tape_hash;
    int passes;
};
static Assets assets(const Book& b) {
    Assets x{};
    x.pins=pins_for(b,'J');
    x.left=stock_count(b,x.pins);
    for(int k=0;k<int(x.left.size());k++) x.left[k]=b.types[k].cap-x.left[k];
    x.pinned_occ.assign(b.n,0);
    U could_block=0;
    for(auto q:x.pins) {
        x.pinned_occ[q.v]|=months(q.p,b.types[q.type].d);
        could_block|=bit(q.v);
    }
    for(int v=0;v<b.n;v++) if(b.scope[v]=='1'){x.vars.push_back(v);could_block|=bit(v);}
    for(int k=0;k<int(x.left.size());k++)
        need(x.left[k]==0||x.left[k]>=int(x.vars.size()),"type could bind before any solve");
    x.passes=int(x.vars.size())*(b.t/2)+1;
    x.tape_hash=14695981039346656037ULL;
    for(int v:x.vars) for(int k=0;k<int(x.left.size());k++) if(x.left[k]>0)
        for(int p=1;p<=b.types[k].s;p++) if(!(x.pinned_occ[v]&months(p,b.types[k].d))) {
            Choice z{v,k,p};
            x.tape_id.emplace(z,int(x.tape.size()));
            x.tape.push_back(z);
            for(int f:{z.v,z.k,z.p}) {
                x.tape_hash^=U(f);
                x.tape_hash*=1099511628211ULL;
            }
        }
    need(!x.tape.empty(),"no declared candidate chronology");
    const U all=bit(b.n)-1;
    for(U sep=could_block;sep;sep=(sep-1)&could_block) {
        U missing=could_block&~sep&~flood(b,all^sep,bit(b.root));
        for(U p=missing;p;p&=p-1) {
            int u=countr_zero(p);
            for(int t=0;t<=b.t;t++) for(int k=0;k<2;k++) x.keys.push_back({t,u,k,sep});
        }
    }
    sort(x.keys.begin(),x.keys.end());
    need(adjacent_find(x.keys.begin(),x.keys.end())==x.keys.end(),"cut universe double");
    return x;
}
static int bad_at_focus(const Scan& s,int t) {
    int r=0;
    for(const auto& q:s.bad) if(q.k.t==t&&(q.k.u==2||q.k.u==8)) ++r;
    return r;
}
struct Oracle {
    long long leaves=0,legal=0,forced_mask_legal=0;
    int best=-1,forced_closed_best=-1;
    bool complete=true;
    vector<Job> optimum;
};
static Oracle independent_truth(const Book& b,const Hand& h,const Assets& x) {
    // Independent enumeration by type: all IDs of a type are identical in
    // feasible jobs and reward; exact counts and final ID witnesses are checked.
    Oracle r;
    vector<Job> selected=x.pins;
    vector<int> used=stock_count(b,selected);
    constexpr long long CAP=500000;
    vector<vector<char>> forbidden(b.n,vector<char>(b.t+1,0));
    for(auto p:selected)
        for(int m=p.p;m<=b.types[p.type].d;m++) forbidden[p.v][m]=1;
    vector<int> mutable_order;
    for(int v=0;v<b.n;v++) if(b.scope[v]=='1') mutable_order.push_back(v);
    auto dfs=[&](auto&& self,int site,int earliest,int reward)->void {
        if(!r.complete) return;
        if(site>=int(mutable_order.size())) {
            if(r.leaves==CAP){r.complete=false;return;}
            ++r.leaves;
            auto a=realize_ids(b,selected);
            if(!checked_legal(b,a,x.pins)) return;
            ++r.legal;
            U mask=0;
            for(auto z:a) if(z.p<=h.t&&h.t<b.types[z.type].d) mask|=bit(z.v);
            if((mask&h.cut)==h.cut) {
                ++r.forced_mask_legal;
                r.forced_closed_best=max(r.forced_closed_best,reward);
            }
            if(reward>r.best){r.best=reward;r.optimum=move(a);}
            return;
        }
        self(self,site+1,1,reward);
        const int v=mutable_order[site];
        for(int k=0;k<int(b.types.size())&&r.complete;k++) {
            const auto& u=b.types[k];
            if(used[k]>=u.cap) continue;
            for(int P=earliest;P<=u.s&&r.complete;P++) {
                bool blocked=false;
                for(int m=P;m<=u.d;m++) blocked|=forbidden[v][m];
                if(blocked) continue;
                ++used[k]; selected.push_back({-1,k,v,P});
                self(self,site,u.d+1,reward+u.d-u.s+1);
                selected.pop_back(); --used[k];
            }
        }
    };
    dfs(dfs,0,1,objective(b,x.pins));
    return r;
}
static pair<vector<Job>,vector<Job>> manual_witness(const Book& b,const Hand& h,const Assets& x) {
    vector<Job> high=x.pins;
    if(h.kind=="G") {
        high.push_back({-1,3,1,h.t+1});
        high.push_back({-1,1,7,h.t});
        for(int v:{2,8}) { high.push_back({-1,2,v,1});high.push_back({-1,3,v,h.t+1}); }
    } else {
        for(int v:{2,8}) high.push_back({-1,2,v,h.t});
    }
    auto low=high;
    for(auto& q:low) if(!q.pin && q.v==(h.kind=="G"?1:2)
                        &&q.type==(h.kind=="G"?3:2)) q.p=h.kind=="G"?h.t:h.t+1;
    return {realize_ids(b,high),realize_ids(b,low)};
}
static void witness_checks(const Book& b,const Hand& h,const Assets& x) {
    const U full=bit(b.n)-1;
    const U r=flood(b,full^h.cut,bit(b.root));
    for(int d:{2,8})
        need(bool(r&bit(d))==bool(h.bypass),"declared cut not separated exactly as expected");
    need(checked_legal(b,b.parent,x.pins),"fixture pinned parent invalid");
    const auto [good,bad]=manual_witness(b,h,x);
    need(shape_ok(b,bad,x.pins)&&checked_legal(b,good,x.pins),"bad hand witness structure");
    need(canon(good)!=canon(bad)&&stock_count(b,good)==stock_count(b,bad)
         &&objective(b,good)==h.wvalue&&objective(b,bad)==h.wvalue,"not iso-stock witness");
    need(checked_legal(b,bad,x.pins)==bool(h.bad_legal),"hand witness sign mismatch");
    const auto s=inspect(b,bad,true);
    need((bad_at_focus(s,h.t)>0)==!h.bypass,"different phase blocks the hand witness");
}
static bool truth_mode(const vector<pair<Book,Hand>>& data) {
    bool ok=true;
    for(const auto& [b,h]:data) {
        try {
            auto x=assets(b);
            witness_checks(b,h,x);
            const auto z=independent_truth(b,h,x);
            const bool pass=z.complete&&z.best==h.want;
            ok=ok&&pass;
            cout<<"truth\t"<<b.name<<'\t'<<h.kind<<'\t'<<h.t<<'\t'<<h.width<<'\t'<<h.bypass
                <<'\t'<<h.want<<'\t'<<z.best<<'\t'<<z.leaves<<'\t'<<z.legal<<'\t'
                <<z.forced_closed_best<<'\t'<<z.forced_mask_legal<<'\t'<<x.tape.size()<<'\t'
                <<hex<<x.tape_hash<<dec<<'\t'<<x.passes<<'\t'<<x.keys.size()
                <<'\t'<<pass<<'\t'<<canon(z.optimum)<<'\n';
        } catch(const exception& e) {
            ok=false;
            cout<<"truth_error\t"<<b.name<<'\t'<<e.what()<<'\n';
        }
    }
    cout<<"truth_end\t"<<data.size()<<'\t'<<ok<<'\n';
    return ok;
}
static map<string,array<long long,4>> load_truth(istream& in) {
    string s;
    map<string,array<long long,4>> ledger;
    bool tail=false;
    while(getline(in,s)) {
        istringstream p(s);
        string k; p>>k;
        if(k=="truth_end") {
            int n,ok;
            need(bool(p>>n>>ok)&&n==24&&ok==1&&!tail&&ledger.size()==24,"truth ledger incomplete");
            tail=true;
        } else {
            string name,kind,hash,plan;
            int t,width,bypass,planned,actual, best_closed,tape,passes,keys,ok;
            long long checked,legal,forced_count;
            need(!tail&&k=="truth"&&
                 bool(p>>name>>kind>>t>>width>>bypass>>planned>>actual>>checked>>legal>>
                      best_closed>>forced_count>>tape>>hash>>passes>>keys>>ok>>plan)&&
                 ok==1&&planned==actual&&checked>0&&legal>0,"truth receipt not pass");
            need(ledger.emplace(name,array<long long,4>{actual,tape,passes,keys}).second,
                 "truth receipt duplicate");
        }
    }
    need(tail&&ledger.size()==24,"truth ledger missing suffix");
    return ledger;
}

struct State {
    vector<I> eta,lambda;
    vector<char> known;
};
struct Count {
    int prices=0,gaps=0,dp=0,raw_scan=0,repair_pass=0,repair_slot=0,
        fill_pass=0,fill_slot=0,validations=0,inventory=0;
    auto operator<=>(const Count&) const=default;
};
static int total_scans(const Count& n) {
    return n.raw_scan+n.repair_pass+n.repair_slot+n.fill_pass+n.fill_slot;
}
static void stock_audit(const Book& b,const Assets& x,const vector<Job>& a,Count& n) {
    ++n.inventory;
    array<U,120> seen{};
    for(const auto& z:a) if(z.live&&!z.pin) {
        need(b.scope[z.v]=='1'&&x.left[z.type]>0,"placement outside the guaranteed free stock");
        need(!(seen[z.type]&bit(z.v)),"overlapping same-D jobs of the same type");
        seen[z.type]|=bit(z.v);
    }
    for(int k=0;k<int(x.left.size());k++)
        need(popcount(seen[k])<=x.left[k],"inventory not nonbinding in one of the stages");
}
static Prices priced(const Book& b,const Assets& x,const State& state,bool apply, Count& n) {
    auto z=price_plane(b,state.eta,{});
    for(int i=0;i<int(x.keys.size());i++) {
        auto k=x.keys[i]; I l=apply?state.lambda[i]:0;
        (k.kind?z.harvest:z.plant)[k.u][k.t]+=l;
        n.prices++;
        for(U a=k.cut;a;a&=a-1) {
            z.block[countr_zero(a)][k.t]+=l;
            n.prices++;
        }
    }
    return z;
}
static vector<Job> get_raw(const Book& b,const Assets& x,
                           const Prices& z,U salt,Count& n) {
    vector<Job> a=x.pins;
    Work w(-1);
    for(int v:x.vars) {
        auto m=x.pinned_occ[v];
        for(int l=1;l<=b.t;) {
            if(m&bit(l)) {++l; continue;}
            int r=l;
            while(r+1<=b.t&&!(m&bit(r+1))) ++r;
            auto q=one_gap(b,z,x.left,v,l,r,salt,w);
            ++n.gaps; n.dp+=int(q.transitions);
            for(const auto& j:q.jobs)
                need(x.tape_id.contains({v,j.type,j.p}),"lane backtrack outside frozen tape");
            a.insert(a.end(),q.jobs.begin(),q.jobs.end());
            l=r+1;
        }
    }
    stock_audit(b,x,a,n);
    return a;
}
static State update(const Book& b,const Assets& x,State p,const Scan& s,
                    const vector<Job>& a,Count& n) {
    auto actual=stock_count(b,a);
    for(int k=0;k<int(p.eta.size());k++) {
        p.eta[k]=max(I(0),p.eta[k]+STOCK_STEP*(actual[k]-b.types[k].cap));
        need(p.eta[k]==0,"nonbinding inventory acquired a price");
        ++n.prices;
    }
    for(const auto& miss:s.separate) {
        auto it=lower_bound(x.keys.begin(),x.keys.end(),miss.k);
        need(it!=x.keys.end()&&*it==miss.k,"raw violation absent from common static cuts");
        p.known[it-x.keys.begin()]=1;
    }
    for(int i=0;i<int(p.lambda.size());i++) {
        const Key k=x.keys[i];
        const U jobs=(k.kind?s.tasks_h:s.tasks_p)[k.t];
        const int error=popcount(k.cut&s.blocked[k.t])+int(bool(jobs&bit(k.u)))-popcount(k.cut);
        const I next=max(I(0),p.lambda[i]+CUT_STEP*error);
        p.lambda[i]=p.known[i]?next:0;
        ++n.prices;
    }
    return p;
}
static vector<char> allowed_deletion(const Book& b,const vector<Job>& a,const Scan& s) {
    vector<char> hit(a.size(),0);
    for(const auto& e:s.bad) {
        if(!a[e.who].pin) hit[e.who]=1;
        need(e.k.cut,"no separator for active repair");
        for(U z=e.k.cut;z;z&=z-1) {
            const int c=countr_zero(z),j=s.owner[e.k.t*b.n+c];
            need(j>=0,"empty cut vertex supplied as blocked");
            if(!a[j].pin) hit[j]=1;
        }
    }
    return hit;
}
struct Stage {
    string arm,raw_plan,repair_plan,finish_plan;
    int raw=0,raw_missed=0,raw_focus=0,repair=0,filled=0,drop=0,insert=0,
        repair_real_slots=0, fill_real_slots=0;
    int post_fail=0,fill_unfinished=0,plan_valid=0;
    I lambda_start=0,lambda_end=0,lambda_focus=0;
    Count count;
    State next;
};
static vector<Job> repair_all(const Book& b,const Assets& x,vector<Job> a,
                              U salt,Stage& z) {
    vector<int> index(x.tape.size(),-1);
    for(int i=0;i<int(a.size());i++) if(!a[i].pin&&a[i].live)
        index.at(x.tape_id.at({a[i].v,a[i].type,a[i].p}))=i;
    for(int j=0;j<x.passes;j++) {
        ++z.count.repair_pass;
        const Scan current=inspect(b,a,true);
        const auto may=allowed_deletion(b,a,current);
        int pick=-1, saved=0, loss=0;
        for(int id=0;id<int(x.tape.size());id++) {
            ++z.count.repair_slot;
            const int i=index[id];
            const bool try_edit=i>=0&&a[i].live&&may[i];
            if(try_edit){a[i].live=false;++z.repair_real_slots;}
            stock_audit(b,x,a,z.count);
            int now=inspect(b,a,false).failed;
            if(!try_edit) continue;
            a[i].live=true;
            const int gain=current.failed-now, pay=worth(b,a[i].type);
            need(gain>=0,"removing a job made access worse");
            if(pick<0||gain*loss>saved*pay||(gain*loss==saved*pay&&
               make_pair(pay,priority(salt,a[i].v,a[i].type,a[i].p,1))<
               make_pair(loss,priority(salt,a[pick].v,a[pick].type,a[pick].p,1)))) {
                pick=i;saved=gain;loss=pay;
            }
        }
        if(pick>=0) {a[pick].live=false; ++z.drop;}
    }
    ++z.count.raw_scan;
    z.post_fail=inspect(b,a,false).failed;
    stock_audit(b,x,a,z.count);
    return a;
}
static vector<Job> fill_all(const Book& b,const Assets& x,vector<Job> a, U salt,Stage& z) {
    vector<int> ord(x.tape.size()); iota(ord.begin(),ord.end(),0);
    sort(ord.begin(),ord.end(),[&](int i,int j) {
        auto key=[&](Choice d) {return tuple{-worth(b,d.k),priority(salt,d.v,d.k,d.p,2),d.v,d.p,d.k};};
        return key(x.tape[i])<key(x.tape[j]);
    });
    U occ[32]{};
    for(auto q:a) if(q.live) occ[q.v]|=months(q.p,b.types[q.type].d);
    for(int pass=0;pass<x.passes;pass++) {
        ++z.count.fill_pass;
        int chosen=-1;
        for(int i:ord) {
            ++z.count.fill_slot;
            auto q=x.tape[i];
            const bool fit=!(occ[q.v]&months(q.p,b.types[q.k].d));
            if(fit){a.push_back({-1,q.k,q.v,q.p});++z.fill_real_slots;}
            stock_audit(b,x,a,z.count);
            const int failed=inspect(b,a,false).failed;
            if(fit) a.pop_back();
            if(chosen<0&&fit&&!failed&&!z.post_fail) chosen=i;
        }
        if(chosen>=0) {
            auto q=x.tape[chosen];
            a.push_back({-1,q.k,q.v,q.p});occ[q.v]|=months(q.p,b.types[q.k].d);
            ++z.insert;
            if(pass==x.passes-1) z.fill_unfinished=1;
        }
    }
    stock_audit(b,x,a,z.count);
    return a;
}
static Stage sweep(const Book& b,const Hand& h,const Assets& x,const State& before,
                   bool lambda, string arm,int it) {
    Stage out; out.arm=move(arm);
    U salt=mix(U(it)+0x382d9a48cab77ffbULL);
    for(int i=0;i<int(before.lambda.size());i++) {
        I z=before.lambda[i]; out.lambda_start+=z;
        if(x.keys[i].t==h.t&&x.keys[i].cut==h.cut) out.lambda_focus+=z;
    }
    auto prices=priced(b,x,before,lambda,out.count);
    auto raw=get_raw(b,x,prices,salt,out.count);
    ++out.count.raw_scan;
    auto s=inspect(b,raw,true);
    out.raw=objective(b,raw);out.raw_missed=s.failed;out.raw_focus=bad_at_focus(s,h.t);
    out.raw_plan=canon(realize_ids(b,raw));
    out.next=update(b,x,before,s,raw,out.count);
    out.lambda_end=accumulate(out.next.lambda.begin(),out.next.lambda.end(),I(0));
    auto after=repair_all(b,x,move(raw),salt,out);
    out.repair=objective(b,after);
    ++out.count.validations;
    const auto legal=realize_ids(b,after);
    const bool repair_ok=checked_legal(b,legal,x.pins);
    if(repair_ok) out.repair_plan=canon(legal);
    auto last=fill_all(b,x,move(after),salt,out);
    ++out.count.validations;
    const auto answer=realize_ids(b,last);
    const bool final_ok=checked_legal(b,answer,x.pins);
    out.plan_valid=repair_ok&&final_ok&&!out.post_fail&&!out.fill_unfinished;
    out.filled=objective(b,answer);
    if(final_ok) out.finish_plan=canon(answer);
    need(total_scans(out.count)==2+x.passes*(1+2*int(x.tape.size())),"logical scans incomplete");
    need(out.count.inventory==3+out.count.repair_slot+out.count.fill_slot,"inventory misses stages");
    return out;
}
static void stage_row(const Book& b,int it,const Stage& z) {
    const Count& n=z.count;
    cout<<"sweep\t"<<b.name<<'\t'<<it<<'\t'<<z.arm<<'\t'<<z.raw<<'\t'<<z.raw_missed<<'\t'
        <<z.raw_focus<<'\t'<<z.repair<<'\t'<<z.filled<<'\t'<<z.drop<<'\t'<<z.insert
        <<'\t'<<z.plan_valid<<'\t'<<z.post_fail<<'\t'<<z.fill_unfinished
        <<'\t'<<z.lambda_start<<'\t'<<z.lambda_end<<'\t'<<z.lambda_focus
        <<'\t'<<z.repair_real_slots<<'\t'<<z.fill_real_slots
        <<'\t'<<n.prices<<'\t'<<n.gaps<<'\t'<<n.dp<<'\t'<<n.raw_scan
        <<'\t'<<n.repair_pass<<'\t'<<n.repair_slot<<'\t'<<n.fill_pass<<'\t'<<n.fill_slot
        <<'\t'<<n.validations<<'\t'<<n.inventory<<'\t'<<total_scans(n)
        <<'\t'<<z.raw_plan<<'\t'<<z.repair_plan<<'\t'<<z.finish_plan<<'\n';
}
static string cnv(string s) { return s.empty()?"-":s; }

static bool comparison(const vector<pair<Book,Hand>>& data,const map<string,array<long long,4>>& truth) {
    int pos_g1=0,pos_g2=0,pos_m=0,closed_sum=0,open_sum=0,maxim=0,both=0,errors=0;
    int strong_saturated=0, shadow_effect=0, shadow_same=0, identical_sj=0, integrity_cases=0;
    long long inv=0,scans=0,logical_equal=0;
    for(const auto& [b,h]:data) {
        const auto x=assets(b);
        auto y=truth.at(b.name);
        need(y==array<long long,4>{h.want,(long long)x.tape.size(),x.passes,(long long)x.keys.size()},
             "comparison not under the sealed truth roster");
        const int base=objective(b,b.parent);
        State ss,js;
        ss.eta.assign(b.types.size(),0);ss.lambda.assign(x.keys.size(),0);
        ss.known.assign(x.keys.size(),0);
        js=ss;
        array<int,3> best{base,base,base};
        array<string,3> plan{canon(b.parent),canon(b.parent),canon(b.parent)};
        int partial=0;
        for(int it=0;it<8;it++) {
            array<Stage,3> z;
            bool okay=true;
            for(int ord=0;ord<3;ord++) {
                int i=(it+ord)%3;
                string arm=i==0?"S":i==1?"J":"L0";
                try {
                    z[i]=sweep(b,h,x,i==0?ss:js,i==1,arm,it);
                    stage_row(b,it,z[i]);
                    if(!z[i].plan_valid) {
                        ++errors;++partial;okay=false;
                        cout<<"sweep_invalid\t"<<b.name<<'\t'<<it<<'\t'<<arm<<'\n';
                    }
                } catch(const exception& e) {
                    ++errors;++partial;okay=false;
                    cout<<"sweep_error\t"<<b.name<<'\t'<<it<<'\t'<<arm<<'\t'<<e.what()<<'\n';
                }
            }
            if(!okay) continue;
            const auto& s=z[0];const auto& j=z[1];const auto& k=z[2];
            if(!(s.count==j.count&&s.count==k.count)) {
                ++errors; ++partial;
                cout<<"logic_error\t"<<b.name<<'\t'<<it<<"\tcomputation count differs\n";
                continue;
            }
            ++logical_equal;
            bool same=s.raw_plan==k.raw_plan&&s.repair_plan==k.repair_plan&&s.finish_plan==k.finish_plan;
            if(!same) {
                ++errors;++partial; cout<<"shadow_error\t"<<b.name<<'\t'<<it<<'\n';continue;
            }
            ++shadow_same;
            const bool effect=!h.bypass&&j.filled>k.filled&&j.raw_focus<k.raw_focus;
            shadow_effect+=effect;
            cout<<"twin\t"<<b.name<<'\t'<<it<<'\t'<<s.filled<<'\t'<<j.filled<<'\t'<<k.filled
                <<'\t'<<j.raw_focus<<'\t'<<k.raw_focus<<'\t'<<effect<<'\t'<<same<<'\n';
            for(int arm=0;arm<3;arm++) {
                const auto& q=z[arm];
                inv+=q.count.inventory; scans+=total_scans(q.count);
                if(q.filled>h.want||q.repair>h.want) {
                    ++errors;++partial; cout<<"bound_error\t"<<b.name<<'\t'<<it<<'\t'<<q.arm<<'\n';
                    continue;
                }
                if(q.filled>best[arm]) { best[arm]=q.filled;plan[arm]=q.finish_plan; }
            }
            ss=s.next; js=j.next;
        }
        if(best[0]==h.want) ++strong_saturated;
        if(plan[0]==plan[1]) ++identical_sj;
        if(!partial) ++integrity_cases;
        const int delta=best[1]-best[0];
        if(h.bypass) open_sum+=delta;
        else {
            closed_sum+=delta;maxim=max(maxim,delta);
            if(delta>0) (h.kind=="M"?pos_m:h.width==1?pos_g1:pos_g2)++;
        }
        cout<<"case\t"<<b.name<<'\t'<<h.kind<<'\t'<<h.t<<'\t'<<h.width<<'\t'<<h.bypass<<'\t'
            <<base<<'\t'<<h.want<<'\t'<<best[0]<<'\t'<<best[1]<<'\t'<<best[2]<<'\t'<<delta
            <<'\t'<<partial<<'\t'<<cnv(plan[0])<<'\t'<<cnv(plan[1])<<'\t'<<cnv(plan[2])<<'\n';
    }
    both=((pos_g1+pos_g2>0)&&pos_m>0)||(pos_g1>0&&pos_g2>0);
    const bool quality=both&&closed_sum-maxim>0&&open_sum>=0&&shadow_effect>0;
    const bool integrity=!errors&&logical_equal==192&&shadow_same==192&&integrity_cases==24;
    cout<<"summary\tG1_wins\t"<<pos_g1<<"\tG2_wins\t"<<pos_g2<<"\tM_wins\t"<<pos_m
        <<"\tclosed_sum\t"<<closed_sum<<"\tmax_closed_gain\t"<<maxim<<"\tclosed_excluded\t"<<closed_sum-maxim
        <<"\topen_sum\t"<<open_sum<<"\tlogical_equal\t"<<logical_equal
        <<"\tshadow_same\t"<<shadow_same<<"\tshadow_rescue_effect\t"<<shadow_effect
        <<"\tstrong_S_truth\t"<<strong_saturated<<"\tS_J_identical_plan\t"<<identical_sj
        <<"\tinventory_checks\t"<<inv<<"\tphase_scans\t"<<scans
        <<"\tcase_integrity\t"<<integrity_cases<<"\terrors\t"<<errors
        <<"\tintegrity\t"<<integrity<<"\tgate\t"<<(integrity&&quality)<<'\n';
    return integrity;
}
int main(int argc,char** argv) {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    try {
        const string mode=argc>1?argv[1]:"";
        need((mode=="truth"&&argc==4)||(mode=="compare"&&argc==5),
             "phase_cut_24 <truth|compare> fixtures24.txt hand_truth.tsv [sealed_truth.tsv]");
        ifstream cf(argv[2]), hf(argv[3]);
        need(bool(cf)&&bool(hf),"fixture or hand truth failed to open");
        auto data=joined(load_books(cf),load_hand(hf));
        if(mode=="truth") return truth_mode(data)?0:3;
        ifstream tf(argv[4]);
        need(bool(tf),"read sealed independent truth first");
        return comparison(data,load_truth(tf))?0:4;
    } catch(const exception& e) {
        cerr<<"FAIL\t"<<e.what()<<'\n';
        return 1;
    }
}

