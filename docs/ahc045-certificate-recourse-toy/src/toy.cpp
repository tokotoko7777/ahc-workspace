#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;
using Tree=uint64_t;
using Masks=vector<int>;
using ReplyKey=vector<Tree>;
static constexpr int INF=1'000'000'000;
struct Edge { int w,u,v; };
struct Answer { int mask; Tree edges; };
struct World { vector<pair<int,int>> coord; vector<int> cost; vector<Tree> mst; };
struct Fixture {
    string name;
    int n,k,L;
    Masks sizes,old,fixed,prior,budgets;
    vector<Masks> plans;
    vector<World> worlds;
    vector<Answer> prior_answers;
};
struct Best {
    int value=INF;
    Masks groups;
    bool valid() const {return value<INF;}
};
struct Interrupted {};
struct Gate {
    size_t left;
    void step(){ if(!left) throw Interrupted{}; --left; }
};
struct Plan {
    Masks q;
    int soft=0,hard=0; // "hard" here is the finite-panel value, even if emergency proof is absent.
    Best safe;
    map<ReplyKey,Best> leaves;
};
vector<Fixture> read_fixture(istream& in) {
    vector<Fixture> result;
    int count; if(!(in>>count)) throw runtime_error("fixture count");
    auto read=[&](int n) { Masks x(n); for(int& i:x) if(!(in>>i)) throw runtime_error("fixture data"); return x;};
    for(int i=0;i<count;++i) {
        Fixture f;
        int W,G,F,P,H,B;
        if(!(in>>f.name>>f.n>>f.k>>f.L>>W>>G>>F>>P>>H>>B))
            throw runtime_error("fixture header");
        assert(1<=f.k&&f.k<=f.n&&f.n<=8&&2<=f.L&&f.L<=f.n&&W>0&&G>0);
        f.sizes=read(G); f.old=read(G); f.fixed=read(F); f.prior=read(P); f.budgets=read(B);
        for(int h=0;h<H;++h) {int len; in>>len; assert(0<=len&&len<=2); f.plans.push_back(read(len));}
        for(int w=0;w<W;++w){
            World x;
            for(int v=0;v<f.n;++v){ int a,b; in>>a>>b; assert(0<=a&&a<=10000&&0<=b&&b<=10000); x.coord.emplace_back(a,b);}
            f.worlds.push_back(move(x));
        }
        assert(in&&f.plans.size()&&!f.plans.front().size());
        assert(set<Masks>(f.plans.begin(),f.plans.end()).size()==f.plans.size());
        int all=(1<<f.n)-1, movable=(1<<f.k)-1, seen=0;
        assert(is_sorted(f.sizes.begin(),f.sizes.end()));
        for(size_t j=0;j<f.sizes.size();++j){
            int g=f.old[j];
            assert((g&movable)==g&&!(g&seen)&&popcount((unsigned)g)==f.sizes[j]&&g);
            if(j&&f.sizes[j]==f.sizes[j-1]) assert(f.old[j-1]<g);
            seen|=g;
        }
        assert(seen==movable);
        for(int g:f.fixed) {assert(g&&(g&all)==g&&!(seen&g)); seen|=g;}
        assert(seen==all);
        auto check_queries=[&](const Masks& xs){
            assert(set<int>(xs.begin(),xs.end()).size()==xs.size());
            for(int q:xs) assert((q&all)==q&&2<=popcount((unsigned)q)&&popcount((unsigned)q)<=f.L);
        };
        check_queries(f.prior);
        for(auto q:f.plans) {
            check_queries(q);
            for(int x:q) assert(find(f.prior.begin(),f.prior.end(),x)==f.prior.end());
        }
        for(int b:f.budgets) assert(0<=b&&b<=3);
        result.push_back(move(f));
    }
    string tail; assert(!(in>>tail));
    return result;
}
static int root(int x,array<int,8>& ds){ return ds[x]==x?x:ds[x]=root(ds[x],ds); }
static bool join(int u,int v,array<int,8>& ds){
    u=root(u,ds); v=root(v,ds);
    if(u==v) return false;
    ds[v]=u;
    return true;
}
static Tree eb(int n,int u,int v){return 1ULL<<(u*n+v);}
static int distance(int a,int b){
    int l=0,r=20001;
    const long long x=1LL*a*a+1LL*b*b;
    while(r-l>1){int m=(l+r)/2;if(1LL*m*m<=x) l=m;else r=m;}
    return l;
}
static void prepare(Fixture& f){
    for(World& w:f.worlds){
        vector<Edge> es;
        for(int u=0;u<f.n;++u) for(int v=u+1;v<f.n;++v)
            es.push_back({distance(w.coord[u].first-w.coord[v].first,w.coord[u].second-w.coord[v].second),u,v});
        sort(es.begin(),es.end(),[](Edge a,Edge b){return tie(a.w,a.u,a.v)<tie(b.w,b.u,b.v);});
        w.cost.resize(1<<f.n); w.mst.resize(1<<f.n);
        for(int m=1;m<(1<<f.n);++m){
            array<int,8> ds; iota(ds.begin(),ds.end(),0);
            int remaining=popcount((unsigned)m)-1;
            for(Edge e:es){
                if(!remaining) break;
                if(!(m>>e.u&1)||!(m>>e.v&1)||!join(e.u,e.v,ds)) continue;
                w.cost[m]+=e.w; w.mst[m]|=eb(f.n,e.u,e.v); --remaining;
            }
            assert(remaining==0);
        }
    }
    for(int q:f.prior){
        const Tree e=f.worlds.front().mst[q];
        for(const World& w:f.worlds) assert(w.mst[q]==e);
        f.prior_answers.push_back({q,e});
    }
}
static Tree induced(int n,int g,Tree source){
    Tree out=0;
    for(int u=0;u<n;++u) if(g>>u&1) for(int v=u+1;v<n;++v) if(g>>v&1) out|=source&eb(n,u,v);
    return out;
}
static bool is_tree(int n,int mask,Tree e){
    if(induced(n,mask,e)!=e||popcount(e)!=popcount((unsigned)mask)-1) return false;
    array<int,8> ds; iota(ds.begin(),ds.end(),0);
    for(int u=0;u<n;++u) for(int v=u+1;v<n;++v)
        if((e&eb(n,u,v))&&!join(u,v,ds)) return false;
    return true;
}
static optional<Tree> certificate(const Fixture& f,int g,const vector<Answer>& obs){
    if(popcount((unsigned)g)<=2){
        Tree t=0;
        if(popcount((unsigned)g)==2){
            int u=countr_zero((unsigned)g),v=countr_zero((unsigned)(g&(g-1)));
            t=eb(f.n,u,v);
        }
        return t;
    }
    for(Answer a:obs) if((a.mask&g)==g){
        Tree t=induced(f.n,g,a.edges);
        // A subgraph induced on a subset of a tree is a forest.
        if(popcount(t)==popcount((unsigned)g)-1) return t;
    }
    return nullopt;
}
static vector<Answer> collect(const Fixture& f,const Masks& q,const ReplyKey& response){
    assert(response.size()<=q.size());
    vector<Answer> out=f.prior_answers;
    for(size_t i=0;i<response.size();++i){
        assert(is_tree(f.n,q[i],response[i]));
        out.push_back({q[i],response[i]});
    }
    return out;
}
static ReplyKey answer(const World& x,const Masks& seq){
    ReplyKey r;
    for(int q:seq) r.push_back(x.mst[q]);
    return r;
}
static Masks allgroups(const Fixture& f,Masks inside){
    inside.insert(inside.end(),f.fixed.begin(),f.fixed.end());return inside;
}
static bool better(const Best& a,const Best& b){
    return tie(a.value,a.groups)<tie(b.value,b.groups);
}
static Best optimize(const Fixture& f,const vector<int>& world_ids,int b,
                     const vector<Answer>& obs,const Masks& guaranteed,bool relaxed,Gate* gate=nullptr){
    if(b<0&&!relaxed) return {};
    const int S=1<<f.n;
    vector<int> weight(S),reserve(S);
    for(int g=1;g<S;++g){
        if(gate)gate->step();
        for(int w:world_ids) weight[g]+=f.worlds[w].cost[g];
        if(!relaxed&&!certificate(f,g,obs)&&find(guaranteed.begin(),guaranteed.end(),g)==guaranteed.end())
            reserve[g]=(popcount((unsigned)g)<=f.L?1:9);
    }
    int base=0;
    if(relaxed)b=0;
    for(int g:f.fixed){b-=reserve[g];base+=weight[g];}
    if(b<0)return {};
    const int G=f.sizes.size(),M=1<<f.k;
    vector<Best> memo(G*M*(b+1));
    vector<char> has(memo.size(),false);
    const int C=b+1;
    auto dp=[&](auto&& go,int i,int rem,int r)->Best{
        if(i==G) return rem?Best{}:Best{0,{}};
        int at=(i*M+rem)*C+r;
        if(has[at]) return memo[at];
        has[at]=true;
        Best best;
        for(int g=rem;g;g=(g-1)&rem){
            if(gate)gate->step();
            if(popcount((unsigned)g)!=f.sizes[i]||reserve[g]>r) continue;
            Best v=go(go,i+1,rem^g,r-reserve[g]);
            if(!v.valid())continue;
            v.value+=weight[g]; v.groups.insert(v.groups.begin(),g);
            if(better(v,best))best=move(v);
        }
        return memo[at]=best;
    };
    Best result=dp(dp,0,M-1,b);
    if(result.valid())result.value+=base;
    return result;
}
static int num_partitions(const Fixture& f){
    auto count=[&](auto&& go,size_t i,int rem,int prev)->int{
        if(i==f.sizes.size())return rem==0;
        int n=0;
        for(int m=rem;m;m=(m-1)&rem)
            if(popcount((unsigned)m)==f.sizes[i]&&(i==0||f.sizes[i]!=f.sizes[i-1]||prev<m))
                n+=go(go,i+1,rem^m,m);
        return n;
    };
    return count(count,0,(1<<f.k)-1,0);
}
static Plan design(const Fixture& f,int b,const Masks& q,Gate* gate=nullptr){
    if(gate)gate->step();
    Plan p;
    p.q=q;
    const int left=b-(int)q.size();
    vector<int> all(f.worlds.size()); iota(all.begin(),all.end(),0);
    map<ReplyKey,vector<int>> branches;
    for(int w:all) branches[answer(f.worlds[w],q)].push_back(w);
    // Q itself supplies an unconditional proof for g=Q, but only an actually connected
    // induced observed answer supplies a proof for a proper subset.
    p.safe=optimize(f,all,left,f.prior_answers,q,false,gate);
    for(const auto& [r,ids]:branches){
        vector<Answer> obs=collect(f,q,r);
        Best sl=optimize(f,ids,0,obs,{},true,gate),hl=optimize(f,ids,left,obs,{},false,gate);
        assert(sl.valid());
        p.soft+=sl.value;
        if(hl.valid()&&p.hard<INF) p.hard+=hl.value;
        else p.hard=INF;
        p.leaves.emplace(r,move(hl));
    }
    if(p.safe.valid()) assert(p.hard<INF);
    return p;
}
static void basic_groups(const Fixture& f,const Masks& inside){
    assert(inside.size()==f.sizes.size());
    int rem=(1<<f.k)-1;
    for(size_t i=0;i<inside.size();++i){
        int g=inside[i];
        assert((g&rem)==g&&popcount((unsigned)g)==f.sizes[i]);
        if(i&&f.sizes[i]==f.sizes[i-1])assert(inside[i-1]<g);
        rem^=g;
    }
    assert(!rem);
}
static int needed(const Fixture& f,const Masks& inside,const vector<Answer>& obs){
    basic_groups(f,inside);
    int reserve=0;
    for(int g:allgroups(f,inside)) if(!certificate(f,g,obs)){
        if(popcount((unsigned)g)>f.L)return INF;
        ++reserve;
    }
    return reserve;
}
static const Masks& dispatch(const Plan& p,const ReplyKey& received,bool stop){
    assert(p.safe.valid()&&received.size()<=p.q.size());
    if(!stop&&received.size()==p.q.size()){
        auto it=p.leaves.find(received);
        if(it!=p.leaves.end()&&it->second.valid())return it->second.groups;
    }
    return p.safe.groups;
}
template <class T> static string packed(const vector<T>& v){
    if(v.empty())return "_";
    ostringstream out;
    for(size_t i=0;i<v.size();++i){if(i)out<<',';out<<v[i];}
    return out.str();
}
static string maybe(int x){return x<INF?to_string(x):"_";}
struct Played {Masks assignment,finish; vector<Tree> trees; int value,used;};
static Played play(const Fixture& f,const World& world,int b,const Masks& inside,const Masks& prefix,
                    const ReplyKey& r){
    assert(prefix.size()==r.size());
    auto obs=collect(f,prefix,r);
    assert((int)r.size()+needed(f,inside,obs)<=b);
    for(Answer a:obs)assert(a.edges==world.mst[a.mask]);
    Played out{allgroups(f,inside),{},{},0,(int)r.size()};
    for(int g:out.assignment){
        auto proof=certificate(f,g,obs);
        if(!proof){
            assert(2<=popcount((unsigned)g)&&popcount((unsigned)g)<=f.L);
            assert(find(prefix.begin(),prefix.end(),g)==prefix.end());
            assert(find(out.finish.begin(),out.finish.end(),g)==out.finish.end());
            ++out.used; out.finish.push_back(g);
            proof=world.mst[g];
            obs.push_back({g,*proof});
        }
        assert(*proof==world.mst[g]&&is_tree(f.n,g,*proof));
        out.value+=world.cost[g];out.trees.push_back(*proof);
    }
    assert(out.used<=b);
    return out;
}
static vector<Tree> all_trees(const Fixture& f,int q){
    vector<Tree> es,out;
    for(int u=0;u<f.n;++u) if(q>>u&1) for(int v=u+1;v<f.n;++v)if(q>>v&1)es.push_back(eb(f.n,u,v));
    auto choose=[&](auto&& self,int start,int left,Tree e)->void{
        if(!left){
            if(is_tree(f.n,q,e))out.push_back(e);
            return;
        }
        for(int i=start;i+left<=(int)es.size();++i)self(self,i+1,left-1,e|es[i]);
    };
    int k=popcount((unsigned)q);
    choose(choose,0,k-1,0);
    size_t cayley=1; for(int j=0;j<k-2;++j)cayley*=k;
    assert(out.size()==cayley);
    return out;
}
static size_t select_plan(const vector<Plan>& p,bool cert,size_t stop_before){
    // Only return a computed plan if the entire candidate loop completed.
    size_t best=0;
    for(size_t i=0;i<p.size();++i){
        if(i==stop_before)return 0;
        if(!p[i].safe.valid())continue;
        const auto key=[&](size_t j){
            return tuple<int,size_t,const Masks&>{cert?p[j].hard:p[j].soft,p[j].q.size(),p[j].q};
        };
        if(key(i)<key(best))best=i;
    }
    return best;
}
static size_t assemble_and_select(const Fixture& f,int b,const Plan& complete_baseline,bool cert,Gate* gate){
    assert(complete_baseline.safe.valid()&&complete_baseline.q.empty());
    vector<Plan> ready{complete_baseline};
    try {
        for(size_t i=1;i<f.plans.size();++i) ready.push_back(design(f,b,f.plans[i],gate));
    } catch(const Interrupted&) {
        // Any new objects are local; keep already completed no-query plan unchanged.
        return 0;
    }
    return select_plan(ready,cert,ready.size());
}
static void lemma(const Fixture& f){
    set<int> questions(f.prior.begin(),f.prior.end());
    for(const auto& s:f.plans)questions.insert(s.begin(),s.end());
    int considered=0,connected=0,substantive=0;
    for(int q:questions) for(const World& w:f.worlds)
        for(int g=(q-1)&q;g;g=(g-1)&q) if(popcount((unsigned)g)>=2){
            Tree e=induced(f.n,g,w.mst[q]);
            ++considered;
            if(!is_tree(f.n,g,e)) continue;
            ++connected;
            substantive+=popcount((unsigned)g)>=3;
            assert(e==w.mst[g]);
        }
    cout<<"LEMMA\t"<<f.name<<'\t'<<considered<<'\t'<<connected<<'\t'<<substantive<<'\n';
}
static void run(Fixture& f){
    prepare(f);
    lemma(f);
    map<int,vector<Tree>> trees;
    for(const Masks& s:f.plans) for(int q:s) if(!trees.contains(q)) trees.emplace(q,all_trees(f,q));
    const int partitions=num_partitions(f);
    for(int b:f.budgets){
        vector<Plan> p;
        cout<<"CASE\t"<<f.name<<'\t'<<b<<'\t'<<f.worlds.size()<<'\t'<<partitions<<'\t'<<f.plans.size()<<'\n';
        for(const Masks& s:f.plans) p.push_back(design(f,b,s));
        assert(p.front().safe.valid());
        for(const Plan& a:p){
            string status=a.safe.valid()?"OK":(b<(int)a.q.size()?"TOO_MANY":"NO_SAFE");
            int assigned_questions=INF,forced_fixed=INF,forced_questions=INF;
            if(a.safe.valid()){
                assigned_questions=0;
                int fixed_necessary=0;
                for(int g:allgroups(f,f.old))
                    if(!certificate(f,g,f.prior_answers)&&find(a.q.begin(),a.q.end(),g)==a.q.end())
                        fixed_necessary+=(popcount((unsigned)g)<=f.L?1:9);
                const bool old_fits=fixed_necessary+(int)a.q.size()<=b;
                if(old_fits)forced_fixed=forced_questions=0;
                for(const World& w:f.worlds){
                    const auto r=answer(w,a.q);
                    assigned_questions+=play(f,w,b,dispatch(a,r,false),a.q,r).used;
                    if(old_fits){
                        Played z=play(f,w,b,f.old,a.q,r);
                        forced_fixed+=z.value; forced_questions+=z.used;
                    }
                }
            }
            cout<<"PLAN\t"<<f.name<<'\t'<<b<<'\t'<<packed(a.q)<<'\t'<<status<<'\t'<<a.soft<<'\t'<<maybe(a.hard)
                <<'\t'<<packed(a.safe.groups)<<'\t'<<a.leaves.size()<<'\t'<<maybe(assigned_questions)
                <<'\t'<<maybe(forced_fixed)<<'\t'<<maybe(forced_questions)<<'\n';
        }
        const size_t eager=select_plan(p,false,p.size()),cert=select_plan(p,true,p.size());
        const size_t safe=p[eager].hard<p.front().hard?eager:0;
        assert(assemble_and_select(f,b,p.front(),true,nullptr)==cert);
        if(p.size()>1){
            // No wall clock. Also inject at integer-work stops inside the actual policy builder:
            // before bank construction, inside its first DP, and between first/second candidates.
            constexpr size_t complete_allowance=1ULL<<25;
            Gate count{complete_allowance};
            (void)design(f,b,f.plans[1],&count);
            size_t full_first=complete_allowance-count.left;
            assert(full_first>2);
            for(size_t cut:array<size_t,4>{0,2,full_first/2,full_first}){
                Gate gate{cut};
                if(cut==full_first&&p.size()==2) continue;
                assert(assemble_and_select(f,b,p.front(),true,&gate)==0&&gate.left==0);
            }
        }
        const array<pair<string,size_t>,4> arms={{{"FIXED",0},{"GEO_EAGER",eager},{"GEO_SAFE",safe},{"CERT",cert}}};
        for(const auto& [name,ind]:arms){
            const Plan& a=p[ind];
            int sum=0,spent=0;
            for(size_t w=0;w<f.worlds.size();++w){
                const World& x=f.worlds[w];
                const auto r=answer(x,a.q);
                const Masks& inside=name=="FIXED"?f.old:dispatch(a,r,false);
                Played q=play(f,x,b,inside,a.q,r);
                sum+=q.value;spent+=q.used;
                cout<<"PLAY\t"<<f.name<<'\t'<<b<<'\t'<<name<<'\t'<<w<<'\t'<<packed(a.q)<<'\t'<<packed(r)
                    <<'\t'<<packed(q.assignment)<<'\t'<<packed(q.trees)<<'\t'<<packed(q.finish)<<'\t'<<q.value<<'\t'<<q.used<<'\n';
            }
            if(name!="FIXED")assert(sum==a.hard);
            cout<<"ARM\t"<<f.name<<'\t'<<b<<'\t'<<name<<'\t'<<packed(a.q)<<'\t'<<sum<<'\t'<<spent<<'\n';
        }
        int stop_count=0,actual_prefix=0,hyp_prefix=0,unseen=0,deny_without_prior=0;
        for(size_t stop=0;stop<p.size();++stop) for(bool mechanism:{false,true}){
            assert(select_plan(p,mechanism,stop)==0);
            ++stop_count;
        }
        for(const Plan& a:p) if(a.safe.valid()){
            for(const World& x:f.worlds) for(size_t k=0;k<=a.q.size();++k){
                Masks prefix(a.q.begin(),a.q.begin()+k);
                ReplyKey r=answer(x,prefix);
                // Interrupt after the prefix: undo no query; reroute only permitted remaining quota.
                assert(dispatch(a,r,true)==a.safe.groups);
                play(f,x,b,dispatch(a,r,true),prefix,r);
                ++actual_prefix;
            }
            ReplyKey rr;
            auto test=[&](auto&& self)->void{
                size_t k=rr.size();
                auto obs=collect(f,a.q,rr);
                const Masks& fallback=dispatch(a,rr,true);
                assert((int)k+needed(f,fallback,obs)<=b);
                ++hyp_prefix;
                if(k==a.q.size()){
                    if(!a.leaves.contains(rr)){
                        assert(dispatch(a,rr,false)==fallback);
                        ++unseen;
                    }
                    return;
                }
                for(Tree t:trees.at(a.q[k])){rr.push_back(t);self(self);rr.pop_back();}
            };
            test(test);
        }else if(a.hard<INF){++deny_without_prior;}
        cout<<"CHECK\t"<<f.name<<'\t'<<b<<'\t'<<stop_count<<'\t'<<actual_prefix<<'\t'<<hyp_prefix<<'\t'<<unseen
            <<'\t'<<deny_without_prior<<'\n';
    }
}
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    auto fixtures=read_fixture(cin);
    for(auto& f:fixtures)run(f);
}
