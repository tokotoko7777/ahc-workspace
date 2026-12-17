#include <bits/stdc++.h>
#define AHC063_TEST
#include "incumbent.cpp"
#include "reverse3.inc"
using namespace std;
using namespace reverse3_63;

struct Seed {
    Drop d;
    string prefix;
    int when, duration, oldk;
};
struct Node {
    F f;
    string suffix;
    int inserted=0, dir=-1, split=-1, startDepth=0;
};
struct Stat {
    int cuts=0, pivots=0, enrich=0, orient=0, interleave=0, bridgeSecond=0,
        explored=0, improvements=0, score=0, err=0, missing=0, carry=0, direction=-1,
        phase=-1, at=0, depth=0, total=0, foundNative=0, stopCut=0, gainLength=0,
        baseE=0, baseMissing=0, e1Native=0, exactOrientation=0;
    int64_t paths=0,waves=0,auditWaves=0;
    int sameArrivals=0,earlyArrivals=0,newArrivals=0,novelRoots=0,macroNative=0,novelUsed=0;
};
struct Run {
    const Problem &p;
    Eng eng;
    const string before;
    string best;
    Stat st;
    vector<F> past;
    using Ledger=unordered_map<string,int>;
    string identity(const F& f) const {
        string s(1,char(f.k));
        s.reserve(1+2*f.k+p.n*p.n);
        for(int j=0;j<f.k;++j)s.push_back(char(f.at(j)));
        for(int j=0;j<f.k;++j)s.push_back(char(f.col[j]));
        for(int j=0;j<p.n*p.n;++j)s.push_back(char(f.food[j]));
        return s;
    }
    explicit Run(const Problem& q,string old):p(q),eng(p,INT_MAX,{}),before(move(old)),best(before){
        past.push_back(eng.root());
        for(unsigned d:best){auto a=past.back();assert(eng.apply(a,d));past.push_back(a);}
        st.baseE=st.err=past.back().e;
        st.baseMissing=st.missing=p.m-int(past.back().k);
        st.score=eng.cost(past.back());
        assert(st.score==truth(p,best));
    }
    // Shared, deterministic cut set. No case/seed-specific decisions.
    vector<Seed> origins(){
        Limit lim{0,32000,Clock::time_point::max(),true};
        vector<Seed> out;
        unordered_set<uint64_t> seen;
        for(int at=int(past.size())-1;at>=1&&st.pivots<7&&out.size()<28&&lim.alive;--at){
            const F& s=past[at];
            if(at!=int(past.size())-1&&(s.k<=past[at-1].k||s.k+12<past.back().k))continue;
            if(s.k<=8)continue;
            ++st.pivots;
            int local=0;
            for(int n:{3,4,2,5,7,6,8}){
                const int k=s.k-n;
                if(k<6||local>=5||out.size()>=28||!lim.alive)continue;
                for(int t=1;t<=11&&t<k&&out.size()<28&&lim.alive;++t){
                    int finish=s.at(k-t-1),dist=eng.taxi(s.head(),finish);
                    if(dist>t||((t^dist)&1))continue;
                    for(int rot:{1,3}){
                        Paths q(p,s,lim,CUT,finish,k,rot);
                        auto path=q.path(t,t);if(!path)continue;
                        auto d=cut(p,eng,s,*path,k);if(!d)continue;
                        if(!seen.insert(eng.seal(d->f)).second)continue;
                        out.push_back({move(*d),before.substr(0,at)+*path,at,t,s.k});
                        ++st.cuts;++local;
                        break;
                    }
                    if(local>=5)break;
                }
            }
        }
        st.stopCut=!lim.alive;
        st.paths+=lim.work;
        return out;
    }
    void save(const Seed& g,const Node& b,int phase) {
        const int score=eng.cost(b.f);
        if(score>=st.score)return;
        const string x=g.prefix+b.suffix;
        assert(truth(p,x)==score);
        st.score=score;best=x;++st.improvements;st.err=b.f.e;st.missing=p.m-b.f.k;
        st.gainLength=b.f.k>past.back().k;st.carry=b.inserted;st.phase=phase;
        st.direction=b.dir;st.at=g.when;st.depth=b.startDepth;st.total=g.d.route.size();
    }
    optional<Node> eat(const Node& a,int x,int rot,int max,Limit& lim){
        if(!a.f.food[x]||!lim.alive)return {};
        Node b=a;
        // Fast path for contiguous segments.
        const int dir0=dir(a.f.head(),x,p);
        if(dir0>=0) {
            if(!lim.step()||!eng.apply(b.f,dir0)||b.f.k!=a.f.k+1)return {};
            b.suffix.push_back(char(dir0));
            return b;
        }
        if(eng.taxi(a.f.head(),x)>max)return {};
        Paths q(p,a.f,lim,EAT,x,0,rot);
        auto path=q.path(1,max);
        if(!path||!play_neutral(eng,b.f,*path,EAT))return {};
        b.suffix+=*path;
        return b;
    }
    vector<Node> native_moves(const Seed& g,const Node& a,int rot,Limit& lim){
        if(a.f.k>=p.m)return {};
        array<int,256> drop{};
        for(int j:g.d.route)drop[j]=1;
        vector<tuple<int,int,int>> candidates;
        for(int x=0;x<p.n*p.n;++x)if(!drop[x]&&a.f.food[x]){
            const int d=eng.taxi(a.f.head(),x);
            if(d<=8)candidates.emplace_back(2*d+5*(a.f.food[x]!=p.goal[a.f.k]),d,x);
        }
        sort(candidates.begin(),candidates.end());
        vector<Node> out;
        for(int i=0;i<min(5,int(candidates.size()))&&lim.alive;++i){
            const int x=get<2>(candidates[i]);
            auto y=eat(a,x,rot,10,lim);
            if(!y)continue;
            ++y->inserted;out.push_back(move(*y));
            ++st.foundNative;
            if(out.size()>=2)break;
        }
        return out;
    }
    // Like normal solver, ordinary expansion chooses one meal at a time.
    // This suffix never uses any action or bait order from the original suffix.
    void continue_plain(const Seed& g,vector<Node> current,int type,int waveCap,int width,
            Ledger* record=nullptr,int bias=0) {
        const long long begin=eng.states;
        vector<Node> next;
        auto save_if=[&](const Node& b){
            if(!record){save(g,b,type);return;}
            string key=identity(b.f);
            auto [it,ok]=record->try_emplace(move(key),int(b.f.time));
            if(!ok)it->second=min(it->second,int(b.f.time));
        };
        for(int layer=0;layer<24&&!current.empty()&&eng.states-begin<waveCap;++layer){
            next.clear();
            unordered_set<uint64_t> seen;
            for(int j=0;j<int(current.size())&&eng.states-begin<waveCap;++j){
                const Node& a=current[j];save_if(a);
                if(a.f.k>=p.m)continue;
                vector<Eng::Route> rs;
                const int rot=(layer+2*j+bias)&3;
                eng.target(a.f,rot,17,5,rs,false,true);
                if(rs.empty())eng.target(a.f,rot,16,5,rs,true,true);
                if(rs.size()<3)eng.target(a.f,rot^2,14,5,rs,false,true,true);
                for(auto& r:rs){
                    if(!seen.insert(eng.seal(r.s)).second)continue;
                    Node b=a;b.f=r.s;b.suffix+=r.op;
                    assert(b.f.k==a.f.k+1);
                    ++st.explored;
                    save_if(b);
                    next.push_back(move(b));
                }
            }
            auto key=[&](const Node& a){
                return tuple{eng.cost(a.f),eng.rank(a.f,0),eng.seal(a.f)};
            };
            stable_sort(next.begin(),next.end(),[&](const Node&a,const Node&b){return key(a)<key(b);});
            if(int(next.size())>width)next.resize(width);
            current.swap(next);
        }
        if(record)st.auditWaves+=eng.states-begin;
        else st.waves+=eng.states-begin;
    }
    void visit(const Seed& g,int mode){
        Node start{g.d.f,{}};
        if(mode==0){continue_plain(g,{start},0,4400,7);return;}
        if(mode==3){continue_plain(g,{start},0,9000,12,nullptr,g.duration);return;}
        if(mode==4){
            Seed u=g;u.prefix=before.substr(0,g.when);
            Node b{past[g.when],{}};
            continue_plain(u,{b},0,9000,12,nullptr,g.duration);
            return;
        }
        Ledger normal;
        if(mode==5)continue_plain(g,{start},0,9000,12,&normal,g.duration);
        Limit lim{0,3400,Clock::time_point::max(),true};
        vector<Node> arrivals;
        const int n=g.d.route.size();
        for(int d=0;d<2&&lim.alive;++d){
            Node now=start;now.dir=d;
            vector<Node> pref{now};
            for(int j=0;j<n&&lim.alive;++j){
                const int idx=d?n-j-1:j;
                auto b=eat(now,g.d.route[idx],d?3:0,13,lim);
                if(!b)break;
                now=move(*b);now.startDepth=j+1;pref.push_back(now);
                if(now.f.k==g.oldk)++st.exactOrientation;
                save(g,now,1);
                ++st.orient;
                arrivals.push_back(now);
            }
            if(mode!=2&&mode!=5)continue;
            // An interleaved old-board bait either before first entry or
            // between two monotone runs. Take the remaining side from the
            // near or far remaining endpoint. Do not require all to be eaten.
            for(int split=0;split<int(pref.size())&&split<n&&lim.alive;++split){
                for(auto s:native_moves(g,pref[split],(d+split)&3,lim)){
                    s.split=split;
                    if(split)++st.bridgeSecond;
                    save(g,s,2);arrivals.push_back(s);++st.interleave;
                    for(int rev=0;rev<2&&lim.alive;++rev){
                        Node q=s;
                        for(int j=split;j<n&&lim.alive;++j){
                            const int idx0=rev?n-1-(j-split):j;
                            const int idx=d?n-1-idx0:idx0;
                            auto x=eat(q,g.d.route[idx],(d+rev+1)&3,12,lim);
                            if(!x)break;
                            q=move(*x);q.startDepth=j+1;
                            ++st.interleave;
                            save(g,q,2);arrivals.push_back(q);
                        }
                    }
                }
            }
        }
        st.paths+=lim.work;
        auto key=[&](const Node& a){
            return tuple{eng.cost(a.f),eng.rank(a.f,0),eng.seal(a.f)};
        };
        stable_sort(arrivals.begin(),arrivals.end(),[&](const Node&a,const Node&b){return key(a)<key(b);});
        if(mode==5){
            bool novel=false;
            for(const Node&a:arrivals){
                const auto it=normal.find(identity(a.f));
                if(it==normal.end()){
                    novel=true;++st.newArrivals;st.macroNative+=a.inserted>0;
                }else if(it->second>a.f.time)++st.earlyArrivals;
                else ++st.sameArrivals;
            }
            st.novelRoots+=novel;
        }
        uint64_t previous=0;
        int expanded=0;
        for(const Node &a:arrivals){
            const auto code=eng.seal(a.f);
            if(code==previous)continue;
            previous=code;
            if(mode==5){
                const auto it=normal.find(identity(a.f));
                if(it!=normal.end()&&it->second<=a.f.time)continue;
            }
            if(expanded++==2)break;
            st.novelUsed+=mode==5;
            ++st.enrich;
            continue_plain(g,{a},mode+2,1900,5);
        }
    }
};
static string read_ops(const char* f) {
    ifstream z(f);assert(z);string a;
    for(char c;z>>c;){auto x=string_view("UDLR").find(c);assert(x<4);a.push_back(char(x));}
    return a;
}
int main(int argc,char** argv) {
    ios::sync_with_stdio(false);cin.tie(nullptr);assert(argc==3);
    Problem p;assert(p.read());
    const auto name=string_view(argv[2]);
    int mode=name=="plain"?0:name=="oriented"?1:name=="bridged"?2:
        name=="cut_strong"?3:name=="uncut_strong"?4:name=="novel_bridge"?5:-1;
    assert(mode>=0);
    Run r(p,read_ops(argv[1]));const auto roots=r.origins();
    for(const auto &g:roots)r.visit(g,mode);
    assert(truth(p,r.best)==r.st.score);
    for(unsigned c:r.best)cout<<Problem::letters[c]<<'\n';
    const auto a=r.st;
    cerr<<"old "<<truth(p,r.before)<<" new "<<a.score<<" cuts "<<a.cuts<<" pivots "<<a.pivots
        <<" stopCut "<<a.stopCut<<" finished "<<a.exactOrientation<<" oriented "<<a.orient<<" bridge "<<a.interleave
        <<" native "<<a.foundNative<<" inside "<<a.bridgeSecond<<" enrich "<<a.enrich
        <<" chosenPhase "<<a.phase<<" direction "<<a.direction<<" splitNative "<<a.carry<<" chosenDepth "<<a.depth
        <<" chosenAt "<<a.at<<" chosenBait "<<a.total<<" paths "<<a.paths<<" waves "<<a.waves<<" states "<<a.explored
        <<" gained "<<a.gainLength<<" improvements "<<a.improvements<<" errOld "<<a.baseE<<" err "<<a.err
        <<" missingOld "<<a.baseMissing<<" missing "<<a.missing
        <<" same "<<a.sameArrivals<<" quicker "<<a.earlyArrivals<<" absent "<<a.newArrivals
        <<" novelRoots "<<a.novelRoots<<" nativeNovel "<<a.macroNative<<" novelUsed "<<a.novelUsed
        <<" auditWaves "<<a.auditWaves<<'\n';
}
