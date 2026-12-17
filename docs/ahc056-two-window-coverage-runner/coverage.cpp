#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include "geometry.hpp"
using namespace std;
using namespace geometry056;
constexpr string_view DIR="UDLRS";

void need(bool ok,const char* msg) { if(!ok) throw runtime_error(msg); }
template<class T> T take(istream& in) {
    T x;
    need(bool(in>>x),"bad or missing token");
    return x;
}
bool range(int x,int n) { return 0<=x&&x<n; }
void no_extra(istream& in) {
    string x; need(!(in>>x),"unexpected trailing token");
}
struct Rule {
    int a,s,d;
    bool operator==(const Rule&)const=default;
};
struct Event {
    int p,np,c,q,a,s,d,k,nk;
};
struct Grid {
    int n,k,T,X=0;
    vector<array<int,5>> adj;
    vector<int> goals,arr;
    vector<vector<int>> bfs;
    i64 grid_edges=0;
    const vector<int>& dist(int start) {
        auto& row=bfs[start];
        if(!row.empty()) return row;
        row.assign(n*n,-1);
        vector<int> work{start};
        row[start]=0;
        for(size_t ii=0;ii<work.size();++ii){
            int p=work[ii];
            for(int dir=0;dir<4;++dir){
                ++grid_edges;
                int v=adj[p][dir];
                if(row[v]<0){
                    row[v]=row[p]+1;
                    work.push_back(v);
                }
            }
        }
        return row;
    }
};
Grid input(istream& in,bool fake) {
    Grid g;
    g.n=take<int>(in); g.k=take<int>(in); g.T=take<int>(in);
    int n=g.n;
    need((fake?2:10)<=n&&n<=20&&g.k>=(fake?2:n)&&g.k<=n*n&&g.T>=1,"input bounds");
    vector<string> v(n),h(n-1);
    auto wall=[&](auto& parts,int len){
        for(auto& s:parts){
            s=take<string>(in);
            need(int(s.size())==len&&s.find_first_not_of("01")==string::npos,"wall");
        }
    };
    wall(v,n-1); wall(h,n);
    g.adj.resize(n*n);
    g.bfs.resize(n*n);
    for(int i=0;i<n;++i) for(int j=0;j<n;++j) {
        int p=i*n+j;
        g.adj[p]={i>0&&h[i-1][j]=='0'?p-n:p,
                  i+1<n&&h[i][j]=='0'?p+n:p,
                  j>0&&v[i][j-1]=='0'?p-1:p,
                  j+1<n&&v[i][j]=='0'?p+1:p,p};
    }
    vector<bool> seen(n*n);
    for(int t=0;t<g.k;++t){
        int i=take<int>(in),j=take<int>(in);
        need(range(i,n)&&range(j,n)&&!seen[i*n+j],"goals");
        int p=i*n+j; seen[p]=true; g.goals.push_back(p);
    }
    no_extra(in);
    const auto& first=g.dist(g.goals.front());
    need(find(first.begin(),first.end(),-1)==first.end(),"disconnected");
    g.arr.push_back(0);
    for(int j=1;j<g.k;++j){
        g.X+=g.dist(g.goals[j-1])[g.goals[j]];
        g.arr.push_back(g.X);
    }
    need(g.X<=g.T&&g.T<=2*g.X,"T/X");
    return g;
}
struct Parent {
    int C,Q;
    vector<int> init;
    unordered_map<i64,Rule> table;
    i64 key(int c,int q)const { return i64(q)*C+c; }
};
Parent program(istream& in,const Grid& g) {
    Parent p;
    p.C=take<int>(in); p.Q=take<int>(in);
    int M=take<int>(in), lim=g.n*g.n*g.n*g.n;
    need(p.C>=1&&p.C<=lim&&p.Q>=1&&p.Q<=lim&&M>=0&&M<=g.T,"output bounds");
    for(int i=0;i<g.n*g.n;++i) {
        int c=take<int>(in);
        need(range(c,p.C),"initial color bounds");
        p.init.push_back(c);
    }
    p.table.reserve(M);
    for(int i=0;i<M;++i) {
        int c=take<int>(in),q=take<int>(in),a=take<int>(in),s=take<int>(in);
        string cmd=take<string>(in);
        need(range(c,p.C)&&range(q,p.Q)&&range(a,p.C)&&range(s,p.Q)&&
             cmd.size()==1&&DIR.find(cmd[0])!=string_view::npos,"rule bounds");
        auto [it,ok]=p.table.emplace(p.key(c,q),Rule{a,s,int(DIR.find(cmd[0]))});
        need(ok,"duplicate transition");
    }
    no_extra(in);
    return p;
}
struct Trace {
    vector<Event> step;
    vector<int> visits;
    string status;
};
Trace trace(const Grid& g,const Parent& p) {
    vector<int> colors=p.init;
    Trace t; t.visits.push_back(0);
    int q=0,i=g.goals.front(),k=1;
    for(int time=0;time<g.T&&k<g.k;++time) {
        int c=colors[i];
        auto r=p.table.find(p.key(c,q));
        if(r==p.table.end()) break;
        auto [a,s,d]=r->second;
        int ni=g.adj[i][d], nk=k+(ni==g.goals[k]);
        t.step.push_back({i,ni,c,q,a,s,d,k,nk});
        colors[i]=a; q=s; i=ni;
        if(k!=nk)t.visits.push_back(time+1);
        k=nk;
    }
    t.status=k!=g.k?"incomplete":
             t.visits!=g.arr?"legal_nonshortest":"shortest";
    if(t.status=="shortest") for(auto e:t.step) need(e.p!=e.np,"nonmove in shortest");
    return t;
}
int pi(int old,int i,int j) { return old==j?i:old-(old>j); }
struct Observed {
    Rule r{};
    vector<int> time;
};
struct PKey {
    int lb,conflicts,i,j;
    bool operator<(const PKey& other)const {
        return tie(lb,conflicts,i,j)<tie(other.lb,other.conflicts,other.i,other.j);
    }
};
struct Screen {
    i64 visited=0,total=0,e0=0,lb_reject=0,support_reject=0,eligible=0,checks=0;
    int best_lb=INT_MAX;
    vector<PKey> rank;
    bool full=false;
};
struct Analysis {
    Grid& g;
    const Parent& p;
    const Trace& t;
    int width;
    Budget b;
    i64 check_cap=1000000;
    static constexpr int keep=32;
    unordered_map<i64,Observed> obs;
    vector<vector<int>> departures;
    map<Win,vector<vector<int>>> geometry_cache;
    Analysis(Grid& gg,const Parent& pp,const Trace& tt,int w)
        :g(gg),p(pp),t(tt),width(w),departures(gg.n*gg.n) {
        for(int time=0;time<int(t.step.size());++time) {
            Event e=t.step[time];
            auto& o=obs[p.key(e.c,e.q)];
            o.r={e.a,e.s,e.d};
            o.time.push_back(time);
            departures[e.p].push_back(time);
        }
    }
    pair<const Observed*,const Observed*> incompatible(int c,int i,int j) const {
        auto a=obs.find(p.key(c,i)), d=obs.find(p.key(c,j));
        if(a==obs.end()||d==obs.end()) return {nullptr,nullptr};
        Rule aa=a->second.r,bb=d->second.r;
        aa.s=pi(aa.s,i,j);bb.s=pi(bb.s,i,j);
        return aa==bb?pair<const Observed*,const Observed*>{nullptr,nullptr}:
               pair{&a->second,&d->second};
    }
    Screen screen() const {
        Screen a;
        a.total=i64(p.Q)*(p.Q-1)/2;
        for(int i=0;i<p.Q;++i) for(int j=i+1;j<p.Q;++j) {
            if(a.checks+p.C>check_cap) return a;
            a.checks+=p.C; ++a.visited;
            int lb=0,num=0; bool support=false;
            for(int c=0;c<p.C;++c) {
                auto [a_side,b_side]=incompatible(c,i,j);
                if(!a_side) continue;
                ++num;
                lb+=int(min(a_side->time.size(),b_side->time.size()));
                if(!support&&support_cover_relaxed(a_side->time,width)>2&&
                   support_cover_relaxed(b_side->time,width)>2) support=true;
            }
            if(!num){ ++a.e0; continue; }
            a.best_lb=min(a.best_lb,lb);
            if(lb>2*width){ ++a.lb_reject; continue; }
            if(support){ ++a.support_reject; continue; }
            ++a.eligible;
            PKey key{lb,num,i,j};
            if(a.rank.size()==keep&&!(key<a.rank.back())) continue;
            a.rank.insert(lower_bound(a.rank.begin(),a.rank.end(),key),key);
            if(a.rank.size()>keep) a.rank.pop_back();
        }
        a.full=true;
        return a;
    }
    vector<Conflict> conflicts(PKey k) const {
        vector<Conflict> out;
        for(int c=0;c<p.C;++c) {
            auto [a,b]=incompatible(c,k.i,k.j);
            if(a)out.push_back({c,{a->time,b->time}});
        }
        need(int(out.size())==k.conflicts,"screen reconstruction");
        return out;
    }
    int position(int time) const {
        return time==g.X?t.step.back().np:t.step.at(time).p;
    }
    const vector<vector<int>>& dag(Win w) {
        auto got=geometry_cache.find(w);
        if(got!=geometry_cache.end()) return got->second;
        vector<vector<int>> wdays(w.second-w.first+1);
        vector<int> anchors{w.first};
        for(auto it=upper_bound(g.arr.begin(),g.arr.end(),w.first);
            it!=g.arr.end()&&*it<w.second;++it)anchors.push_back(*it);
        anchors.push_back(w.second);
        for(size_t h=1;h<anchors.size();++h) {
            int first=anchors[h-1],last=anchors[h],duration=last-first;
            const auto& given=g.dist(position(first));
            const auto& end=g.dist(position(last));
            need(given[position(last)]==duration,"old piece not shortest");
            vector<vector<int>> layers(duration+1);
            layers[0].push_back(position(first));
            vector<char> marked(g.n*g.n);
            marked[position(first)]=1;
            for(int tt=0;tt<duration;++tt)
                for(int x:layers[tt]) for(int d=0;d<4;++d) {
                    b.edge();
                    int y=g.adj[x][d];
                    if(!marked[y]&&given[y]==tt+1&&end[y]==duration-tt-1) {
                        marked[y]=1;
                        layers[tt+1].push_back(y);
                    }
                }
            for(int tt=0;tt<=duration;++tt) {
                auto& layer=wdays[first-w.first+tt];
                std::sort(layers[tt].begin(),layers[tt].end());
                need(!layers[tt].empty(),"empty distance layer");
                if(!layer.empty()) need(layer==layers[tt],"inconsistent checkpoint");
                layer=std::move(layers[tt]);
            }
        }
        return geometry_cache.emplace(w,std::move(wdays)).first->second;
    }
    optional<int> old_next(int pos,int time) const {
        const auto& ts=departures[pos];
        auto it=upper_bound(ts.begin(),ts.end(),time);
        return it==ts.end()?nullopt:optional<int>(*it);
    }
    struct Witness {
        Windows w;
        int fork=0, add=0, drop=0;
        vector<array<int,4>> links; // [type (0 insert/1 remove), t,u,p]
    };
    Witness witness(Windows w) {
        Witness e{w};
        const auto& a=dag(w.first);
        const auto& d=dag(w.second);
        auto diff=[](const auto& layers){
            return any_of(layers.begin(),layers.end(),[](const auto& x){return x.size()>1;});
        };
        e.fork=int(diff(a))+int(diff(d));
        for(int t=w.first.first;t<w.first.second;++t) {
            const auto& cells=a[t-w.first.first];
            if(cells.size()<2)continue;
            for(int v:cells) {
                b.edge(); // Count branch/bridge inspections against the same cap.
                auto u=old_next(v,t);
                if(!u||!has(w.second,*u))continue;
                int type=(v==position(t))?1:0;
                if(type)++e.drop; else ++e.add;
                e.links.push_back({type,t,*u,v});
            }
        }
        sort(e.links.begin(),e.links.end());
        return e;
    }
    vector<Windows> next_windows(const Result& r,const vector<Windows>& seen,size_t limit) {
        vector<Windows> out;
        for(Win I:r.ones){
            if(out.size()>=limit)break;
            const auto& layer=dag(I);
            set<int> targets;
            for(int t=I.first;t<I.second;++t) if(layer[t-I.first].size()>1)
                for(int v:layer[t-I.first]) {
                    b.edge();
                    auto u=old_next(v,t);
                    if(u&&*u>=I.second+1)targets.insert(*u);
                }
            for(int u:targets) {
                if(out.size()>=limit)break;
                for(auto J:anchored(u,sides(I,g.X,1)[1],width,true)){
                    auto w=ordered(I,J);
                    if(find(seen.begin(),seen.end(),w)==seen.end())distinct_add(out,w,limit);
                }
            }
        }
        return out;
    }
};
void jwin(Win w){cout<<"["<<w.first<<","<<w.second<<"]";}
void jwins(Windows w){cout<<"[";jwin(w.first);cout<<",";jwin(w.second);cout<<"]";}
void sgeo(const Result& r) {
    cout<<"\"one\":\""<<r.status1()<<"\",\"two\":\""<<r.status2()<<"\",\"geometry_completed\":"<<r.done;
    cout<<",\"one_certificate\":";if(r.one)jwin(*r.one);else cout<<"null";
    cout<<",\"two_certificate\":";if(r.two)jwins(*r.two);else cout<<"null";
}
template<class T> void jrow(const vector<T>& x) {
    cout<<"[";
    for(size_t i=0;i<x.size();++i){if(i)cout<<",";cout<<x[i];}
    cout<<"]";
}
int batch(bool fake) {
    if(!fake)throw runtime_error("batch reserved for synthetic");
    int n=take<int>(cin);
    for(int ri=0;ri<n;++ri){
        int X=take<int>(cin), width=take<int>(cin), gap=take<int>(cin), K=take<int>(cin);
        Budget b;
        b.limits_geo=take<i64>(cin); b.limits_touches=take<i64>(cin);
        need(X>=1&&X<=4096&&K>=0&&b.limits_geo>=0&&b.limits_touches>=0,"batch bounds");
        vector<Conflict> cs;
        for(int c=0;c<K;++c){
            Conflict a; a.color=c;
            for(int d=0;d<2;++d){
                int m=take<int>(cin);
                need(m>=1&&m<=X,"batch support size");
                while(m--)a.time[d].push_back(take<int>(cin));
            }
            cs.push_back(std::move(a));
        }
        auto res=search(cs,X,width,gap,b);
        cout<<"{";sgeo(res);
        cout<<",\"starts\":"<<b.geo<<",\"updates\":"<<b.counter<<",\"witness_reads\":"<<b.witness<<"}\n";
    }
    no_extra(cin);
    return 0;
}
int solve(const char* in_path,const char* old_path,bool fake,int width) {
    ifstream in(in_path), out(old_path);
    Grid g; Parent p;
    try { g=input(in,fake); }
    catch(const runtime_error& e) { cout<<"{\"replay_status\":\"input_invalid\"}\n"; cerr<<e.what()<<'\n'; return 0; }
    try { p=program(out,g); }
    catch(const runtime_error& e) { cout<<"{\"replay_status\":\"parent_invalid\"}\n"; cerr<<e.what()<<'\n'; return 0; }
    auto t=trace(g,p);
    cout<<"{\"replay_status\":\""<<t.status<<"\",\"N\":"<<g.n<<",\"K\":"<<g.k<<",\"T\":"<<g.T
        <<",\"X\":"<<g.X<<",\"C\":"<<p.C<<",\"Q\":"<<p.Q<<",\"width\":"<<width<<",\"gap\":1";
    cout<<",\"arrivals\":";jrow(t.visits);
    cout<<",\"trace\":[";
    for(int i=0;i<int(t.step.size());++i) {
        if(i)cout<<",";
        auto [p0,p1,c,q,a,s,d,k,nk]=t.step[i];
        cout<<"["<<i<<","<<p0<<","<<p1<<","<<c<<","<<q<<","<<a<<","<<s<<","<<d<<","<<k<<","<<nk<<"]";
    }
    cout<<"]";
    if(t.status!="shortest"){cout<<"}\n";return 0;}
    Analysis a(g,p,t,width);
    auto screen=a.screen();
    cout<<",\"total_pairs\":"<<screen.total<<",\"visited_pairs\":"<<screen.visited
        <<",\"pair_screen_complete\":"<<screen.full<<",\"e0_pairs\":"<<screen.e0
        <<",\"edit_lb_min\":"<<(screen.best_lb==INT_MAX?-1:screen.best_lb)
        <<",\"rejected_L48\":"<<screen.lb_reject<<",\"rejected_support\":"<<screen.support_reject
        <<",\"eligible_pairs\":"<<screen.eligible;
    vector<pair<PKey,Result>> tries;
    for(auto k:screen.rank){
        auto cs=a.conflicts(k);
        auto r=search(cs,g.X,width,1,a.b);
        bool done=r.done;
        tries.emplace_back(k,std::move(r));
        if(!done)break;
    }
    bool G=false,F=false,L=false,dag_capped=false;
    i64 two_cnt=0,one_cnt=0,no_cnt=0,two_necessary=0,num_checked=0,add_sum=0,drop_sum=0;
    cout<<",\"attempted_pairs\":[";
    for(size_t ri=0;ri<tries.size();++ri){
        if(ri)cout<<",";
        const auto& [k,geom]=tries[ri];
        G|=geom.two.has_value();
        two_cnt+=geom.two.has_value(); one_cnt+=geom.one.has_value();
        no_cnt+=(geom.done&&!geom.two);
        two_necessary+=(geom.done&&!geom.one&&geom.two);
        cout<<"{\"i\":"<<k.i<<",\"j\":"<<k.j<<",\"lb\":"<<k.lb<<",\"conflicts\":"<<k.conflicts<<",";
        sgeo(geom);
        cout<<",\"witnesses\":[";
        int witnesses=0;
        auto check=[&](Windows w) {
            auto d=a.witness(w);
            F|=d.fork>0; L|=(d.add+d.drop)>0;
            add_sum+=d.add; drop_sum+=d.drop;
            ++num_checked;
            if(witnesses++)cout<<",";
            cout<<"{\"windows\":";jwins(w);
            cout<<",\"fork\":"<<d.fork<<",\"add\":"<<d.add<<",\"drop\":"<<d.drop<<",\"links\":[";
            for(size_t q=0;q<d.links.size();++q) {
                if(q)cout<<",";
                const auto& x=d.links[q];
                cout<<"["<<x[0]<<","<<x[1]<<","<<x[2]<<","<<x[3]<<"]";
            }
            cout<<"]}";
        };
        if(geom.two&&!dag_capped)try{
            vector<Windows> work=geom.twos;
            for(auto w:work)check(w);
            auto others=a.next_windows(geom,work,12-work.size());
            for(auto w:others)check(w);
            if(work.empty()&&others.empty())check(*geom.two);
        }catch(const Cap&){dag_capped=true;}
        cout<<"]}";
    }
    cout<<"],\"full_1win_true\":"<<one_cnt<<",\"full_2win_true\":"<<two_cnt
        <<",\"exact_geometry_no\":"<<no_cnt<<",\"geometry_unknown\":"<<screen.eligible-two_cnt-no_cnt
        <<",\"two_required\":"<<two_necessary<<",\"tested_window_pairs\":"<<num_checked
        <<",\"G_case\":"<<G<<",\"F_case\":"<<F<<",\"L_case\":"<<L
        <<",\"bridge_add\":"<<add_sum<<",\"bridge_drop\":"<<drop_sum
        <<",\"geometry_capped\":"<<(!tries.empty()&&!tries.back().second.done)
        <<",\"dag_capped\":"<<dag_capped<<",\"work_pair_colour\":"<<screen.checks
        <<",\"work_geo_start\":"<<a.b.geo<<",\"work_occurrence_touches\":"<<a.b.counter
        <<",\"work_witness_reads\":"<<a.b.witness<<",\"work_dag_edges\":"<<a.b.dag
        <<",\"work_grid_bfs_edges\":"<<g.grid_edges<<"}\n";
    return 0;
}

int main(int argc,char**argv){
    ios::sync_with_stdio(false); cin.tie(nullptr);
    try {
        if(argc==2&&string_view(argv[1])=="--synthetic-batch")return batch(true);
        if(argc>=4) {
            bool fake=string_view(argv[1])=="--fixture-case";
            need(fake||string_view(argv[1])=="--natural-case","mode");
            need(argc==4||(fake&&argc==5),"argument count");
            int width=argc==5?stoi(argv[4]):24;
            need(width>=1&&width<=24,"width");
            return solve(argv[2],argv[3],fake,width);
        }
        throw runtime_error("usage: --synthetic-batch or --fixture-case/--natural-case input incumbent.out");
    } catch(const exception& e){cerr<<e.what()<<"\n";return 2;}
}
