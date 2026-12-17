#pragma GCC optimize("O3")
#define AHC017_NO_MAIN
#include "frozen14.cpp"
#include <limits>
#include <memory>
#include <string>
#include <tuple>
#include <cstdint>
#include <fstream>
#include <cassert>
#include <climits>
using namespace std;

namespace reserve17 {
constexpr int R=AHC017_MONO_ROOTS, O=12, F=3, W=AHC017_MONO_VISITS;
static_assert(R==12 && W==4, "This fixed diagnostic expects the chosen formal construction.");
struct Paths {
    int source,target,weight,x0,x1;
    vector<int> first,second;
};
struct Portfolio {
    vector<Paths> od;
    vector<vector<int>> edge_path;  // id = 2*OD + side; no OD can occur twice on one edge.
    int requested=0, have_disjoint=0;
    I64 eligible_weight=0;
    Portfolio(int m):edge_path(m){}
    void keep(Paths p){
        int b=int(od.size())*2;
        assert(!p.first.empty()&&!p.second.empty());
        for(int e:p.first)edge_path[e].push_back(b);
        for(int e:p.second)edge_path[e].push_back(b+1);
        eligible_weight+=p.weight;od.push_back(std::move(p));
    }
};
vector<int> route(const Graph& g,int s,int t,const int* parent){
    vector<int> out;
    for(int v=t;v!=s;){
        int e=parent[v];assert(e>=0);
        const auto a=g.e[e];
        assert(a.a==v||a.b==v);
        out.push_back(e);v^=a.a^a.b;
        assert(int(out.size())<=g.n-1);
    }
    return out;
}
using Pair=array<I64,2>;  // last route lost, then a spare route lost.
struct Reserve {
    const Portfolio* p=nullptr;
    int n=0,d=0;
    vector<int> b;
    Reserve()=default;
    Reserve(const Portfolio& po,int days):p(&po),n(int(po.od.size())*2),d(days),b(n*d){}
    Pair delta(int e,int day)const{
        Pair x{};
        for(int h:p->edge_path[e]){
            if(b[day*n+h])continue;
            x[b[day*n+(h^1)]==0]+=p->od[h/2].weight;
        }
        return x;
    }
    void commit(int e,int day){
        for(int h:p->edge_path[e])++b[day*n+h];
    }
    array<I64,3> kept()const {
        array<I64,3> x{};
        for(int j=0;j<d;++j)for(int i=0;i<n;i+=2)
            x[(b[j*n+i]==0)+(b[j*n+i+1]==0)]+=p->od[i/2].weight;
        return x;
    }
};
Portfolio paths(const Graph& g,const array<int,R>& roots,const array<int,R>& weights,const vector<Tree>& base){
    Portfolio p(g.m);
    vector<int> mask(g.m,0);
    vector<int> td(g.n),tp(g.n);
    int epoch=0;
    using E=pair<int,int>;
    for(int j=0;j<R;++j){
        const auto& tree=base[j];
        int s=roots[j];
        vector<int> targets;
        for(int a=0;a<g.n;++a)if(a!=s)targets.push_back(a);
        sort(targets.begin(),targets.end(),[&](int a,int b){return pair(tree.dist[a],a)<pair(tree.dist[b],b);});
        const int nt=min(O,int(targets.size()));
        for(int i=1;i<=nt;++i){
            ++p.requested;
            const int t=targets[i*int(targets.size())/(nt+1)],d0=tree.dist[t];
            auto A=route(g,s,t,tree.parent);
            ++epoch;
            for(int e:A)mask[e]=epoch;
            fill(td.begin(),td.end(),INF_D);fill(tp.begin(),tp.end(),-1);
            priority_queue<E,vector<E>,greater<E>> q;
            td[s]=0;q.emplace(0,s);
            while(!q.empty()){
                auto [d,u]=q.top();q.pop();
                if(d!=td[u])continue;
                if(u==t)break;
                for(int a=g.off[u];a<g.off[u+1];++a){
                    auto ed=g.adj[a];
                    if(mask[ed.id]!=epoch&&d+ed.w<td[ed.to]){
                        td[ed.to]=d+ed.w;tp[ed.to]=ed.id;
                        q.emplace(td[ed.to],ed.to);
                    }
                }
            }
            if(td[t]==INF_D)continue;
            ++p.have_disjoint;
            if(5LL*td[t]>6LL*d0)continue;
            auto B=route(g,s,t,tp.data());
            assert(all_of(B.begin(),B.end(),[&](int e){return mask[e]!=epoch;}));
            assert(accumulate(A.begin(),A.end(),0LL,[&](I64 a,int e){return a+g.e[e].w;})==d0);
            assert(accumulate(B.begin(),B.end(),0LL,[&](I64 a,int e){return a+g.e[e].w;})==td[t]);
            p.keep({s,t,weights[j],d0,td[t],std::move(A),std::move(B)});
        }
    }
    return p;
}
struct Candidate {int day=-1,load=0,q=0;I64 cost=0;Pair secondary{};bool valid=false;};
struct Stat {
    int calls=0,valid=0,zero=0,ties=0,variation_last=0,variation_spare=0;
    int switch_last=0,switch_spare=0,assign_change=0;
    I64 objective=0,lost_last=0,lost_spare=0;
    vector<array<I64,9>> witnesses;
};
using Slot=array<::Patch,R>;
struct Arm {
    vector<int> colors,load,day_order;
    vector<Tree> table;
    Distances work;
    UpdateStats updates;
    Slot storage[2]{};
    Slot *accepted=&storage[0],*tested=&storage[1];
    vector<Candidate> options;
    Candidate best;
    bool selected=false;
    int policy;
    Stat stat;
    Reserve reserve;
    Arm(const Graph& g,const Portfolio& p,int mode,const vector<Tree>& vintage):
        colors(g.m,-1),load(g.d),table(vintage),work(g,colors),policy(mode),reserve(p,g.d){}
    I64 damage(const array<int,R>& wt,int e,int day)const{
        const Graph& g=work.g;
        const auto q=g.e[e];
        I64 value=0;
        for(int i=0;i<R;++i){
            const auto& t=table[day*R+i];
            int v=t.parent[q.a]==e?q.a:t.parent[q.b]==e?q.b:-1;
            if(v<0)continue;
            const I64 cnt=t.tout[v]-t.tin[v];
            int alt=INF_D;
            for(int z=g.off[v];z<g.off[v+1];++z){
                auto a=g.adj[z];
                if(a.id!=e&&colors[a.id]!=day&&(t.tin[a.to]<t.tin[v]||t.tin[a.to]>=t.tout[v]))
                    alt=min(alt,t.dist[a.to]+a.w);
            }
            const int proxy=alt>=INF_D?20'000:min(20'000,alt-t.dist[v]);
            value+=(proxy+1)*cnt*wt[i];
        }
        return value;
    }
    void shortlist(const array<int,R>& wt,int e) {
        const Graph& g=work.g;
        vector<I64> risk(g.d);
        day_order.clear();options.clear();selected=false;
        for(int d=0;d<g.d;++d)if(load[d]<g.k){
            day_order.push_back(d);risk[d]=damage(wt,e,d);
        }
        sort(day_order.begin(),day_order.end(),[&](int a,int b){
            return tuple(risk[a],load[a],a)<tuple(risk[b],load[b],b);
        });
    }
    auto key(const Candidate& c,int h)const{
        return tuple(c.cost,c.load,h>0?c.secondary[0]:0LL,h>1?c.secondary[1]:0LL,c.q);
    }
    void test(const array<int,R>& wt,int e,int j){
        const int d=day_order[j];assert(colors[e]==-1);
        Candidate c{d,load[d],j,0,reserve.delta(e,d),true};
        colors[e]=d;
        ++stat.calls;
        // Fixed work: no early cutoff even after a first zero or a disconnect.
        for(int i=0;i<R;++i){
            auto& old=table[d*R+i];
            sparse17::ledger(work,old,d,-1,e,(*tested)[i],updates);
            c.valid&=(*tested)[i].connected;
            const I64 v=(*tested)[i].sum-old.sum;
            assert(v>=0);
            c.cost+=I64(wt[i])*v;
        }
        colors[e]=-1;
        if(!c.valid)return;
        ++stat.valid;stat.zero+=(c.cost==0);
        options.push_back(c);
        if(!selected||key(c,policy)<key(best,policy)){
            best=c;selected=true;std::swap(accepted,tested);
        }
    }
    void assign(int e,int pos,int plain_day){
        assert(selected&&colors[e]==-1);const int d=best.day;
        std::array<Candidate,3> pref{best,best,best};
        int size=0;I64 loL=LLONG_MAX,hiL=-1,loS=LLONG_MAX,hiS=-1;
        for(auto c:options)if(c.cost==best.cost&&c.load==best.load){
            ++size;loL=min(loL,c.secondary[0]);hiL=max(hiL,c.secondary[0]);
            for(int h=0;h<3;++h)if(key(c,h)<key(pref[h],h))pref[h]=c;
        }
        for(auto c:options)if(c.cost==best.cost&&c.load==best.load&&c.secondary[0]==loL){
            loS=min(loS,c.secondary[1]);hiS=max(hiS,c.secondary[1]);
        }
        stat.ties+=size>=2;stat.variation_last+=loL!=hiL;stat.variation_spare+=loS!=hiS;
        stat.switch_last+=pref[1].day!=pref[0].day;
        stat.switch_spare+=pref[2].day!=pref[1].day;
        if(pref[2].day!=pref[1].day&&stat.witnesses.size()<16){
            stat.witnesses.push_back({pos,e,best.cost,best.load,pref[1].day,pref[2].day,
                                    pref[1].secondary[0],pref[1].secondary[1],pref[2].secondary[1]});
        }
        stat.assign_change+=d!=plain_day;
        stat.objective+=best.cost;
        stat.lost_last+=best.secondary[0];stat.lost_spare+=best.secondary[1];
        colors[e]=d;++load[d];reserve.commit(e,d);
        for(int i=0;i<R;++i)work.commit(table[d*R+i],(*accepted)[i]);
    }
};
bool connected(const Roads& r,const vector<int>& plan){
    if(int(plan.size())!=r.m)return false;
    vector<int> counts(r.d);
    for(int d:plan)if(d<0||d>=r.d||++counts[d]>r.k)return false;
    for(int d=0;d<r.d;++d){
        vector<int> reach{0};
        vector<bool> seen(r.n,false);seen[0]=true;
        for(size_t j=0;j<reach.size();++j)for(auto [v,e]:r.adj[reach[j]])if(plan[e]!=d&&!seen[v]){
            seen[v]=true;reach.push_back(v);
        }
        if(int(reach.size())!=r.n)return false;
    }
    return true;
}
I64 sampled(const Graph& g,const vector<int>& z,const array<int,R>& src,const array<int,R>& wt){
    if(int(z.size())!=g.m)return -1;
    Distances o(g,z);I64 c=0;
    for(int d=0;d<g.d;++d)for(int i=0;i<R;++i)c+=wt[i]*o.full_sum(src[i],d);
    return c;
}
void dump(const string& p,const vector<int>& days){
    ofstream o(p);assert(o);
    for(int i=0;i<int(days.size());++i)o<<days[i]+1<<(i+1==int(days.size())?'\n':' ');
}
void unit(){
    mt19937 rng(172026);
    int calls=0;
    for(int t=0;t<400;++t){
        const int n=2+rng()%8,m=4+rng()%15;
        Portfolio p(m);
        for(int i=0;i<n;++i){
            vector<int> elems(m);iota(elems.begin(),elems.end(),0);
            shuffle(elems.begin(),elems.end(),rng);
            const int a=1+rng()%(m-1), b=1+rng()%(m-a);
            p.keep({0,1,int(1+rng()%200),1,1,{elems.begin(),elems.begin()+a},{elems.begin()+a,elems.begin()+a+b}});
        }
        const int d=2+rng()%5;
        Reserve model(p,d);
        vector<int> ps(m);iota(ps.begin(),ps.end(),0);
        shuffle(ps.begin(),ps.end(),rng);
        vector<int> col(m,-1);
        auto brute=[&](int k){
            array<I64,3> act{};
            for(auto& o:p.od){
                int open=0;
                open+=none_of(o.first.begin(),o.first.end(),[&](int e){return col[e]==k;});
                open+=none_of(o.second.begin(),o.second.end(),[&](int e){return col[e]==k;});
                act[open]+=o.weight;
            }
            return act;
        };
        for(int e:ps){
            for(int i=0;i<d;++i){
                auto a=brute(i);
                col[e]=i;
                auto b=brute(i);
                col[e]=-1;
                const Pair expected{b[0]-a[0],a[2]-b[2]};
                assert(model.delta(e,i)==expected);
                ++calls;
            }
            const int i=rng()%d;model.commit(e,i);col[e]=i;
            array<I64,3> expected{};
            for(int j=0;j<d;++j){auto a=brute(j);for(int h=0;h<3;++h)expected[h]+=a[h];}
            assert(expected==model.kept());
        }
    }
    cout<<"{\"unit_hypergraphs\":400,\"exact_counterfactual_checks\":"<<calls<<"}\n";
}
}
int main(int argc,char**argv) {
    using namespace reserve17;
    ios::sync_with_stdio(false);cin.tie(nullptr);
    if(argc==2&&string(argv[1])=="unit"){unit();return 0;}
    if(argc!=2)return 1;
    const string prefix=argv[1];
    Roads r;if(!r.read())return 2;
    vector<pair<int,int>> xy(r.n);
    for(auto& p:xy)if(!(cin>>p.first>>p.second))return 2;
    if(r.n<AHC017_LANDMARKS)return 3;
    Graph g(r);
    auto sites=sparse17::balanced(xy);
    array<int,R> src{},wt{};
    for(int i=0;i<R;++i){int j=i*sites.count/R;src[i]=sites.source[j];wt[i]=sites.weight[j];}
    vector<int> initial(r.m,-1);
    vector<Tree> all(r.d*R);
    Distances initial_dist(g,initial);
    for(int j=0;j<R;++j){
        assert(initial_dist.initialize(all[j],src[j],0));
        for(int d=1;d<r.d;++d)all[d*R+j]=all[j];
    }
    auto port=paths(g,src,wt,all);
    vector<unique_ptr<Arm>> arms;
    for(int i=0;i<F;++i)arms.emplace_back(make_unique<Arm>(g,port,i,all));
    vector<int> order(r.m);iota(order.begin(),order.end(),0);
    vector<I64> priority(r.m);
    for(int e:order)priority[e]=arms[0]->damage(wt,e,0);
    sort(order.begin(),order.end(),[&](int u,int v){return pair(priority[u],u)>pair(priority[v],v);});
    uint64_t ord_sha=1469598103934665603ULL;
    for(auto e:order)ord_sha=(ord_sha^uint64_t(e+1))*1099511628211ULL;
    int steps=0,short_row=0,extended=0,early_missing=0;
    bool complete=true;
    for(int e:order){
        int available=r.d;
        for(auto& a:arms){
            a->shortlist(wt,e);
            available=min(available,int(a->day_order.size()));
        }
        if(!available){complete=false;break;}
        const int width=min(W,available);short_row+=width<W;
        int j=0;
        auto lacking=[&]{return any_of(arms.begin(),arms.end(),[](auto& a){return !a->selected;});};
        for(; j<width; ++j)for(auto& a:arms)a->test(wt,e,j);
        if(lacking()){
            ++extended;
            for(;j<available&&lacking();++j)for(auto& a:arms)a->test(wt,e,j);
        }
        if(lacking()){
            ++early_missing;
            complete=false;break;
        }
        const int plain=arms[0]->best.day;
        for(auto& a:arms)a->assign(e,steps,plain);
        ++steps;
    }
    for(auto& a:arms){
        assert(a->stat.calls==arms[0]->stat.calls&&a->updates.calls==a->stat.calls*R);
        assert(!complete||connected(r,a->colors));
    }
    I64 open_sum=0;
    for(int i=0;i<R;++i)open_sum+=I64(wt[i])*all[i].sum*r.d;
    auto legacy=monotone17::build(r,g,sites,TP::max());
    const bool legacy_ok=connected(r,legacy);
    if(legacy_ok)dump(prefix+".early.out",legacy);
    if(complete){
        const string nn[]={"equal","last","reserve"};
        for(int i=0;i<F;++i)dump(prefix+"."+nn[i]+".out",arms[i]->colors);
    }
    cout<<"{\"N\":"<<r.n<<",\"M\":"<<r.m<<",\"D\":"<<r.d<<",\"K\":"<<r.k
        <<",\"requested\":"<<port.requested<<",\"disjoint\":"<<port.have_disjoint<<",\"eligible\":"<<port.od.size()
        <<",\"eligible_weight\":"<<port.eligible_weight<<",\"edge_fingerprint\":\""<<ord_sha<<"\""
        <<",\"steps\":"<<steps<<",\"short_row\":"<<short_row<<",\"extended\":"<<extended<<",\"empty_pair\":"<<early_missing
        <<",\"complete\":"<<int(complete)<<",\"legacy_ok\":"<<int(legacy_ok)
        <<",\"legacy_calls\":"<<monotone17::stat.choices<<",\"legacy_partial_breaks\":"<<monotone17::stat.partial
        <<",\"full_open_sampled\":"<<open_sum<<",\"legacy_sampled\":"<<sampled(g,legacy,src,wt)
        <<",\"arms\":[";
    for(int i=0;i<F;++i){
        const auto& a=*arms[i];const auto& s=a.stat;auto keep=a.reserve.kept();
        I64 d_acc=0;int diff_early=0;
        for(int d=0;d<g.d;++d)for(int j=0;j<R;++j)d_acc+=I64(wt[j])*a.table[d*R+j].sum;
        assert(d_acc-open_sum==s.objective && keep[0]==s.lost_last && keep[0]+keep[1]==s.lost_spare);
        if(legacy_ok)for(int e=0;e<r.m;++e)diff_early+=a.colors[e]!=legacy[e];
        if(i)cout<<',';
        cout<<"{\"policy\":"<<i<<",\"calls\":"<<s.calls<<",\"root_calls\":"<<a.updates.calls
            <<",\"pops\":"<<a.updates.pops<<",\"valid\":"<<s.valid<<",\"zero\":"<<s.zero
            <<",\"ties\":"<<s.ties<<",\"last_varied\":"<<s.variation_last<<",\"reserve_varied\":"<<s.variation_spare
            <<",\"last_switch\":"<<s.switch_last<<",\"spare_switch\":"<<s.switch_spare
            <<",\"assign_diff\":"<<s.assign_change<<",\"diff_early\":"<<(legacy_ok?diff_early:-1)<<",\"weighted_delta\":"<<s.objective
            <<",\"lost_last\":"<<s.lost_last<<",\"lost_spare\":"<<s.lost_spare
            <<",\"kept\":["<<keep[0]<<','<<keep[1]<<','<<keep[2]<<"],\"witness\":[";
        for(size_t k=0;k<s.witnesses.size();++k){
            if(k)cout<<',';
            cout<<'[';
            for(int j=0;j<9;++j)cout<<s.witnesses[k][j]<<(j==8?']':',');
        }
        cout<<"]}";
    }
    cout<<"]}\n";
}
