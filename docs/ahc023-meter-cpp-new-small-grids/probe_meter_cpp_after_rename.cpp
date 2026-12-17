#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include <filesystem>
using namespace std;
using U=uint64_t;
namespace fs=std::filesystem;

static void check(bool b,const string& what) { if(!b) throw runtime_error(what); }
static U bit(int i) {return U(1)<<i;}
static U period(int p,int d) {return bit(d+1)-bit(p);}
struct Type {int s,d,cap;};
struct Placement {int id,v,p; auto operator<=>(const Placement&) const=default;};
struct Fixture {
    string name;
    int h,w,t,root;
    vector<U> adjacent;
    vector<vector<int>> walk;
    vector<Type> types;
    vector<int> class_of;
    vector<Placement> basis,raw,fill;
    vector<int> repair;
    int n() const {return h*w;}
};
static vector<string> split(const string& s,char delim='\t') {
    vector<string> a;
    for(size_t k=0;;) {
        auto z=s.find(delim,k);
        a.push_back(s.substr(k,z==string::npos?z:z-k));
        if(z==string::npos) break;
        k=z+1;
    }
    return a;
}
static U hexhash(const string& bytes) {
    U h=14695981039346656037ULL;
    for(unsigned char c:bytes) {
        h^=c;
        h*=1099511628211ULL;
    }
    return h;
}
static string hexstr(U x) {
    ostringstream o;
    o<<hex<<setw(16)<<setfill('0')<<x;
    return o.str();
}
static vector<Fixture> load_fixtures(istream& in) {
    auto word=[&](const string& label) {
        string s;
        check(bool(in>>s)&&s==label,"fixture expected "+label);
    };
    int count;
    word("METER_NEW_GRID_V1");
    check(bool(in>>count)&&count==4,"new fixture count");
    vector<Fixture> out;
    for(int q=0;q<count;q++) {
        Fixture f{};word("CASE");
        check(bool(in>>f.name>>f.h>>f.w>>f.t>>f.root)&&
            ((f.h==2&&f.w==2)||(f.h==3&&f.w==2))&&
            f.t==6&&0<=f.root&&f.root<f.n(),"fixture geometry");
        f.walk.resize(f.n()); f.adjacent.assign(f.n(),0);
        int m; word("EDGES");check(bool(in>>m)&&0<m&&m<=9,"edge count");
        for(int i=0;i<m;i++) {
            int a,b;check(bool(in>>a>>b)&&0<=a&&a<f.n()&&0<=b&&b<f.n()
                   &&abs(a/f.w-b/f.w)+abs(a%f.w-b%f.w)==1&&!(f.adjacent[a]&bit(b)),
                   "not a new grid edge");
            f.walk[a].push_back(b);f.walk[b].push_back(a);
            f.adjacent[a]|=bit(b);f.adjacent[b]|=bit(a);
        }
        word("TYPES");check(bool(in>>m)&&1<=m&&m<=8,"type count");
        for(int i=0;i<m;i++) {
            Type t{};
            check(bool(in>>t.s>>t.d>>t.cap)&&1<=t.s&&t.s<t.d&&t.d<=f.t&&0<t.cap&&t.cap<=4,"stock type");
            f.types.push_back(t);
            f.class_of.insert(f.class_of.end(),t.cap,i);
        }
        auto plan=[&](const string& name) {
            word(name); int k;
            check(bool(in>>k)&&0<=k&&k<=int(f.class_of.size()),"tape size");
            vector<Placement> r;
            for(int i=0;i<k;i++) {
                Placement a{};
                check(bool(in>>a.id>>a.v>>a.p)&&0<=a.id&&a.id<int(f.class_of.size())&&
                      0<=a.v&&a.v<f.n()&&1<=a.p&&a.p<=f.types[f.class_of[a.id]].s,"plan slot");
                r.push_back(a);
            }
            return r;
        };
        f.basis=plan("BASE");f.raw=plan("RAW");
        word("REPAIR");check(bool(in>>m)&&m>=2&&m<=8,"repair tape");
        for(int i=0;i<m;i++) {
            int id;check(bool(in>>id)&&0<=id&&id<int(f.class_of.size()),"repair id");
            f.repair.push_back(id);
        }
        f.fill=plan("FILL");check(f.fill.size()>=2,"fault tests require two fill slots");
        word("END");
        out.push_back(move(f));
    }
    string tail;check(!(in>>tail),"fixture footer");
    for(int i=0;i<count;i+=2) {
        const auto& a=out[i]; const auto& b=out[i+1];
        check(a.h==b.h&&a.w==b.w&&a.basis==b.basis&&a.raw==b.raw&&a.repair==b.repair&&a.fill==b.fill,
              "paired tape changed");
        int different=0;
        for(int v=0;v<a.n();v++) different+=popcount(a.adjacent[v]^b.adjacent[v]);
        check(different==2,"matched pair must differ by one undirected edge");
        check(a.class_of==b.class_of&&a.types.size()==b.types.size(),"different stock across pair");
        for(int j=0;j<int(a.types.size());j++) {
            auto u=a.types[j],v=b.types[j];
            check(tie(u.s,u.d,u.cap)==tie(v.s,v.d,v.cap),"different actual stock across pair");
        }
    }
    return out;
}
struct Want {int raw,focus,cell,bad,calls;string repair,fill;};
static map<string,Want> load_wants(istream& in) {
    string line;
    getline(in,line);
    check(line=="case\traw_missed\tfocus_phase\tfocus_cell\tfocus_missed\texpected_scan_calls\trepair_plan\tfill_plan",
        "hand expectation schema");
    map<string,Want> a;
    while(getline(in,line)) {
        auto v=split(line);
        check(v.size()==8,"hand expected row");
        check(a.emplace(v[0],Want{stoi(v[1]),stoi(v[2]),stoi(v[3]),stoi(v[4]),stoi(v[5]),v[6],v[7]}).second,
            "hand expected row repeated");
    }
    check(a.size()==4,"hand expectations coverage");
    return a;
}

struct State {
    const Fixture& f;
    vector<optional<Placement>> live;
    vector<int> used;
    vector<U> occupancy;
    explicit State(const Fixture& g):f(g),live(g.class_of.size()),used(g.types.size()),occupancy(g.n()){}
    bool fits(Placement a) const {
        int k=f.class_of[a.id];
        return !live[a.id]&&used[k]<f.types[k].cap
               &&!(occupancy[a.v]&period(a.p,f.types[k].d));
    }
    void add(Placement a) {
        check(fits(a),"placement exceeds unique stock or occupied time");
        int k=f.class_of[a.id];
        live[a.id]=a; used[k]++; occupancy[a.v]|=period(a.p,f.types[k].d);
    }
    void remove(int id) {
        check(live[id].has_value(),"remove nonexistent crop ID");
        auto a=*live[id]; int k=f.class_of[id];
        live[id].reset(); used[k]--; occupancy[a.v]&=~period(a.p,f.types[k].d);
    }
    string ids() const {
        string s;
        for(const auto& a:live) if(a)
            s+=to_string(a->id)+":"+to_string(a->v)+":"+to_string(a->p)+";";
        return s.empty()?"-":s;
    }
    string stock() const {
        string s;
        for(int k=0;k<int(used.size());k++) {
            if(k) s+=",";
            s+=to_string(f.types[k].cap-used[k]);
        }
        return s;
    }
    string whole() const {
        string s=ids()+"|"+stock()+"|";
        for(U m:occupancy) s+=to_string(m)+",";
        return s;
    }
    void audit() const {
        vector<int> counts(used.size(),0);
        vector<U> all(occupancy.size(),0);
        for(int k=0;k<int(live.size());k++) if(live[k]) {
            auto a=*live[k]; const auto t=f.types[f.class_of[k]];
            check(a.id==k&&0<=a.v&&a.v<f.n()&&1<=a.p&&a.p<=t.s,"ID/site/deadline mismatch");
            ++counts[f.class_of[k]];
            const U m=period(a.p,t.d);
            check(!(all[a.v]&m),"independent closed interval overlap");
            all[a.v]|=m;
        }
        check(counts==used&&all==occupancy,"incremental inventory or occupancy drift");
        for(int k=0;k<int(used.size());k++) check(0<=used[k]&&used[k]<=f.types[k].cap,"stock outside caps");
    }
};
struct Edit {
    State& s;
    int id=-1,k=-1,v=-1,old_count=0;
    U old_occ=0;
    optional<Placement> old;
    explicit Edit(State& a):s(a){}
    void save(Placement a) {
        check(id<0,"one proposal must edit at most one crop");
        id=a.id;k=s.f.class_of[id];v=a.v;
        old=s.live[id];old_count=s.used[k];old_occ=s.occupancy[v];
    }
    void add(Placement a) {save(a);s.add(a);}
    void remove(Placement a) {save(a);s.remove(a.id);}
    ~Edit() noexcept {
        if(id>=0) {s.live[id]=old;s.used[k]=old_count;s.occupancy[v]=old_occ;}
    }
};
struct Event {int phase,kind,v,id;};
struct Report {
    vector<Event> denied;
    int count_at(int t,int v) const {
        return count_if(denied.begin(),denied.end(),[&](auto a){return a.phase==t&&a.v==v;});
    }
};
struct AbortProbe {};
static U reachable_mask(const Fixture& g,U open) {
    U seen=open&bit(g.root),q=seen;
    while(q) {
        const int u=countr_zero(q);
        q&=q-1;
        const U newer=g.adjacent[u]&open&~seen;
        seen|=newer; q|=newer;
    }
    return seen;
}
static Report inspect_actual(const State& s,bool cut_after_phase) {
    const auto& f=s.f;
    Report r;
    for(int d=0;d<=f.t;d++) {
        U blocked=0;
        vector<Event> wanted;
        for(auto x:s.live) if(x) {
            const auto q=*x; const auto t=f.types[f.class_of[q.id]];
            if(q.p<=d&&d<t.d) blocked|=bit(q.v);
            if(q.p==d+1) wanted.push_back({d,0,q.v,q.id});
            if(t.d==d) wanted.push_back({d,1,q.v,q.id});
        }
        const U reach=reachable_mask(f,(bit(f.n())-1)^blocked);
        for(auto x:wanted) if(!(reach&bit(x.v))) r.denied.push_back(x);
        if(cut_after_phase&&d==1) throw AbortProbe{};
    }
    return r;
}
static pair<int,int> independent_ops(const State& s,int t0,int v0) {
    // Deliberately separate each planting and harvest, use adjacency lists.
    const auto& f=s.f;
    int fail=0,focus=0;
    for(int m=1;m<=f.t;m++) for(bool end:{false,true}) {
        vector<char> occupied(f.n()),seen(f.n());
        for(auto a:s.live) if(a) {
            int D=f.types[f.class_of[a->id]].d;
            if(end?(a->p<=m&&m<D):(a->p<m&&m<=D)) occupied[a->v]=1;
        }
        vector<int> q;
        if(!occupied[f.root]) {q.push_back(f.root);seen[f.root]=1;}
        for(size_t it=0;it<q.size();it++) for(int v:f.walk[q[it]])
            if(!seen[v]&&!occupied[v]){seen[v]=1;q.push_back(v);}
        for(auto y:s.live) if(y) {
            int day=end?f.types[f.class_of[y->id]].d:y->p;
            if(day==m&&!seen[y->v]) {++fail;focus+=y->v==v0&&m-int(!end)==t0;}
        }
    }
    return {fail,focus};
}

struct Key {
    string stage;
    int pass,slot;
    auto operator<=>(const Key&) const=default;
};
static constexpr int n_pass=2;
static vector<Key> expected_keys(const Fixture& f) {
    vector<Key> a{{"raw",-1,-1}};
    // This is an independent description of the known tape.
    for(int z=0;z<n_pass;z++) {
        a.push_back({"repair_base",z,-1});
        for(int slot=0;slot<int(f.repair.size());slot++) a.push_back({"repair_slot",z,slot});
    }
    a.push_back({"post_repair",-1,-1});
    for(int z=0;z<n_pass;z++)
        for(int slot=0;slot<int(f.fill.size());slot++) a.push_back({"fill_slot",z,slot});
    return a;
}
struct Journal {
    const fs::path file;
    ofstream log;
    explicit Journal(const fs::path& a):file(a),log(a) {check(bool(log),"open journal");}
    void row(initializer_list<string> a) {
        for(const auto& x:a){check(x.find('\t')==string::npos&&x.find('\n')==string::npos,"unsafe journal field");log<<x<<'\t';}
        log<<"END\n"<<flush; check(bool(log),"durable draft write failed");
    }
    void break_tail() {
        log<<"pre_guard_partial\tunfinished"<<flush;
        check(bool(log),"write controlled tail");
    }
};
struct Meter {
    Journal& j;
    string fault;
    int next_id=0,attempt=0,completed=0;
    explicit Meter(Journal& a,string f):j(a),fault(move(f)){}
    Report scan(Key k, const State& p) {
        const Key physical=k;
        const bool first_fill=physical.stage=="fill_slot"&&physical.pass==0&&physical.slot==0;
        const bool first_repair=physical.stage=="repair_slot"&&physical.pass==0&&physical.slot==0;
        if(fault=="offset_slots"&&k.stage=="fill_slot"&&k.pass==0&&k.slot==1) k.slot=0;
        const bool stop=(fault=="cut_repair"&&first_repair)||(fault=="cut_fill"&&first_fill);
        int id=++next_id;
        if(fault=="ticket_collision"&&first_fill) id--;
        const auto i=to_string(id),r=to_string(k.pass),s=to_string(k.slot);
        j.row({"scan_start",i,k.stage,r,s,hexstr(hexhash(p.whole()))});
        ++attempt;
        auto q=inspect_actual(p,stop);
        ++completed;
        j.row({"scan_finish",i,k.stage,r,s,to_string(q.denied.size())});
        return q;
    }
};
static void draft(Journal& j,string tag,const State& p,int count) {
    p.audit();
    j.row({"draft",tag,p.ids(),p.stock(),hexstr(hexhash(p.whole())),to_string(count),"uncommitted"});
}
static Report slot_trial(Meter& meter,Key k,State& a,optional<Placement> edit,bool add) {
    const string before=a.whole();
    string attempt=before;
    auto log_back=[&](bool completed) {
        a.audit();
        const string recovered=a.whole();
        check(recovered==before&&bool(edit)==(attempt!=before),"transaction did not restore state");
        meter.j.row({"rollback",k.stage,to_string(k.pass),to_string(k.slot),
                     edit?"active":"padding",completed?"complete":"cut",
                     before,attempt,recovered});
    };
    Report q;
    try {
        Edit undo(a);
        if(edit) {
            if(add) undo.add(*edit); else undo.remove(*edit);
        }
        a.audit();
        attempt=a.whole();
        q=meter.scan(k,a);
    } catch(...) {
        log_back(false);
        throw;
    }
    log_back(true);
    return q;
}
static void verify_tape_on_disk(const Fixture& f,const fs::path& path,int stated) {
    ifstream in(path);check(bool(in),"read independent event tape");
    map<int,Key> beginnings;
    set<int> endings;
    vector<Key> chronological;
    int observed=0;
    string line;
    while(getline(in,line)) {
        auto z=split(line);
        check(z.size()>=2&&z.back()=="END","torn row");
        if(z[0]!="scan_start"&&z[0]!="scan_finish") continue;
        check(z.size()==7,"malformed BFS event");
        const int id=stoi(z[1]); const Key k{z[2],stoi(z[3]),stoi(z[4])};
        if(z[0]=="scan_start") {
            check(beginnings.emplace(id,k).second,"duplicate actual call ID");
            chronological.push_back(k);
        } else {
            auto it=beginnings.find(id);
            check(it!=beginnings.end()&&it->second==k&&endings.insert(id).second,
                 "BFS completion not matched to unique start");
            ++observed;
        }
    }
    check(beginnings.size()==endings.size(),"unfinished actual BFS call");
    check(chronological==expected_keys(f),"proposal coordinate duplicate or missing");
    check(observed==stated,"BFS count includes non-BFS iteration");
}
struct Outcome {string selected,reason;int attempted,completed,accepted;};
static Outcome one_fixture(const Fixture& f,const Want& want,const fs::path& file,const string& fault) {
    Journal j(file);
    State parent(f),active(f);
    for(auto z:f.basis) parent.add(z);
    parent.audit();
    check(independent_ops(parent,want.focus,want.cell).first==0,"fallback parent illegal");
    const string baseline=parent.whole();
    const auto assume=expected_keys(f);
    check(int(assume.size())==want.calls,"hand expected BFS count differs");
    j.row({"edition","new-synthetic-Cpp-meter-v1",f.name,fault,parent.ids()});
    for(auto p:f.raw) active.add(p);
    active.audit();
    Meter mm(j,fault);
    try {
        auto scan=mm.scan({"raw",-1,-1},active);
        const auto expect=pair{want.raw,want.bad};
        const auto direct=independent_ops(active,want.focus,want.cell);
        draft(j,"raw",active,int(scan.denied.size()));
        check(direct==expect&&make_pair(int(scan.denied.size()),scan.count_at(want.focus,want.cell))==expect,
              "actual vs separate phases or manual raw misses");
        for(int pass=0;pass<n_pass;pass++) {
            int base=mm.scan({"repair_base",pass,-1},active).denied.size(),choose=-1;
            for(int slot=0;slot<int(f.repair.size());slot++) {
                int id=f.repair[slot];
                auto trial=base>0?active.live[id]:optional<Placement>{};
                auto rr=slot_trial(mm,{"repair_slot",pass,slot},active,trial,false);
                if(choose<0&&trial&&int(rr.denied.size())<base) choose=id;
            }
            if(choose>=0) {active.remove(choose);active.audit();}
        }
        const auto repaired=mm.scan({"post_repair",-1,-1},active);
        draft(j,"after_repair",active,int(repaired.denied.size()));
        check(repaired.denied.empty() && active.ids()==want.repair,"hand repair plan mismatch");
        for(int pass=0;pass<n_pass;pass++) {
            j.row({"fill_pass",to_string(pass)});
            optional<Placement> staged;
            for(int slot=0;slot<int(f.fill.size());slot++) {
                const auto z=f.fill[slot];
                auto trial=active.fits(z)?optional(z):optional<Placement>{};
                const auto q=slot_trial(mm,{"fill_slot",pass,slot},active,trial,true);
                if(!staged&&trial&&q.denied.empty()) staged=z;
            }
            if(staged){active.add(*staged);active.audit();}
        }
        const auto final_direct=independent_ops(active,want.focus,want.cell);
        draft(j,"after_fill",active,final_direct.first);
        j.row({"independent_validation",to_string(final_direct.first),to_string(final_direct.second),
               active.ids(),active.stock()});
        check(final_direct==pair{0,0}&&active.ids()==want.fill,"hand final plan mismatch");
        if(fault=="torn_guard") j.break_tail();
        try {
            int reported=mm.completed;
            if(fault=="double_count") reported+=n_pass;
            verify_tape_on_disk(f,j.file,reported);
        } catch(const exception& e) {
            check(parent.whole()==baseline,"rejected attempt mutated parent");
            if(fault!="torn_guard") j.row({"refusal",e.what(),parent.ids()});
            return {parent.ids(),e.what(),mm.attempt,mm.completed,0};
        }
        check(fault=="normal","fault escaped independent guard");
        check(parent.whole()==baseline,"successful attempt mutated parent");
        j.row({"commit",active.ids(),active.stock()});
        return {active.ids(),"ok",mm.attempt,mm.completed,1};
    } catch(const AbortProbe&) {
        check(fault=="cut_repair"||fault=="cut_fill","unexpected cut");
        check(parent.whole()==baseline,"midway cut mutated parent");
        j.row({"refusal","intentional in-scan stop; no completion",parent.ids()});
        return {parent.ids(),"intentional in-scan stop; no completion",mm.attempt,mm.completed,0};
    }
}
int main(int argc,char** argv) {
    ios::sync_with_stdio(false);cin.tie(nullptr);
    try {
        check(argc==4,"usage: probe_meter_cpp fixtures.txt hand_expected.tsv empty-output-dir");
        ifstream fi(argv[1]),hi(argv[2]);check(bool(fi)&&bool(hi),"open preregistered input");
        auto fixtures=load_fixtures(fi);auto wants=load_wants(hi);
        fs::path dest(argv[3]);
        check(fs::is_directory(dest)&&fs::is_empty(dest),"journals must go in an empty directory");
        const map<string,string> expected_reason{
            {"normal","ok"},{"double_count","BFS count includes non-BFS iteration"},
            {"offset_slots","proposal coordinate duplicate or missing"},
            {"ticket_collision","duplicate actual call ID"},
            {"cut_repair","intentional in-scan stop; no completion"},
            {"cut_fill","intentional in-scan stop; no completion"},
            {"torn_guard","torn row"}};
        const vector<string> modes{"normal","double_count","offset_slots","ticket_collision",
                                   "cut_repair","cut_fill","torn_guard"};
        int all=0,commits=0;
        for(const auto& f:fixtures) for(const auto& m:modes) {
            auto ans=one_fixture(f,wants.at(f.name),dest/(f.name+"__"+m+".tsv"),m);
            ++all;commits+=ans.accepted;
            cout<<"run\t"<<f.name<<'\t'<<m<<'\t'<<ans.attempted<<'\t'<<ans.completed<<'\t'
                <<ans.accepted<<'\t'<<ans.reason<<'\t'<<ans.selected<<'\n'<<flush;
            check(ans.reason==expected_reason.at(m)&&ans.accepted==int(m=="normal"),
                "result did not match the preregistered harness condition");
        }
        check(all==28&&commits==4,"fixed test suite coverage");
        cout<<"suite\t"<<all<<'\t'<<commits<<'\t'<<(all-commits)<<'\n';
        return 0;
    } catch(const exception& e) {
        cerr<<"FAIL\t"<<e.what()<<'\n';
        return 1;
    }
}

