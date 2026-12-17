#define SKIP_PROOF_MODE 2
#ifndef DENSE_LIVE_MODE
#define DENSE_LIVE_MODE 1
#endif
#define AHC030_POSTERIOR_STATS 1
#define AHC030_EARLY_DIAG 1
#define AHC030_SIGNATURE_NODES 30000
#define AHC030_SIGNATURE_MS 7
#define AHC030_EXACT_JOIN_MS 22
#define AHC030_WORLD_CAP 144000
#pragma GCC optimize("O3")
// Own frozen baseline https://github.com/tokotoko7777/ahc-workspace/tree/ff4f0b02b3b5d35bb7a63748604649304e7c5d15
#ifndef AHC030_WORLD_JOIN
#define AHC030_WORLD_JOIN 2
#endif
#ifndef AHC030_NOISY_WEIGHTED
#define AHC030_NOISY_WEIGHTED 0
#endif
#ifndef AHC030_POSTERIOR
#define AHC030_POSTERIOR 1
#endif
#ifndef AHC030_POSTERIOR_VALUE
#define AHC030_POSTERIOR_VALUE 1
#endif
#ifndef AHC030_WORLD_CAP
#define AHC030_WORLD_CAP 108000
#endif
#ifndef AHC030_POSTERIOR_STATS
#define AHC030_POSTERIOR_STATS 0
#endif
#ifndef AHC030_MODE
#define AHC030_MODE 3
#endif
#include <bits/stdc++.h>
using namespace std;
namespace component30 {void report();}
namespace skip_proof30 {void print();}
namespace dense_live30 {void report();}
namespace signatures30 {void print();}
#ifndef AHC030_PROPAGATE
#define AHC030_PROPAGATE 1
#endif
namespace {
using Clock=chrono::steady_clock;
constexpr int Limit=400;
struct Placement{bitset<Limit> mask;vector<int> cells;bool active=true;};
struct Shape{
  vector<Placement> pos;
  array<int,Limit> cover{};
  int active_count=0;
  void filter(int cell,bool contains){
    for(auto& p:pos)if(p.active&&p.mask[cell]!=contains){
      p.active=false;--active_count;
      for(int hit:p.cells)--cover[hit];
    }
    assert(active_count>0);
  }
};
struct Solver{
  int n,m,L,total=0,spent=0,operations=0;
  double eps;
  vector<Shape> shapes;
  array<int,Limit> observed,lower{},upper{};
  void read(){
    cin>>n>>m>>eps;L=n*n;
    observed.fill(-1);
    shapes.resize(m);
    for(auto& s:shapes){
      int size;cin>>size;total+=size;
      vector<pair<int,int>> offset(size);
      int h=0,w=0;
      for(auto& [r,c]:offset){cin>>r>>c;h=max(h,r);w=max(w,c);}
      for(int y=0;y+h<n;++y)for(int x=0;x+w<n;++x){
        Placement p;
        for(auto [r,c]:offset){
          int i=(y+r)*n+x+c;
          p.mask[i]=1;p.cells.push_back(i);++s.cover[i];
        }
        s.pos.push_back(std::move(p));
      }
      s.active_count=int(s.pos.size());
    }
  }
  int dig(int i){
    ++operations;assert(operations<=2*L);
    cout<<"q 1 "<<i/n<<' '<<i%n<<endl;
    int v;if(!(cin>>v)||v<0)exit(0);
    assert(observed[i]<0);
    ++spent;
    return observed[i]=v;
  }
  int survey(const vector<int>& cells){
    ++operations;assert(operations<=2*L);
    cout<<"q "<<cells.size();
    for(int c:cells)cout<<' '<<c/n<<' '<<c%n;
    cout<<endl;
    int v;if(!(cin>>v)||v<0)exit(0);
    return v;
  }
  bool answer(const vector<int>& cells){
    component30::report();signatures30::print();skip_proof30::print();
    if constexpr(DENSE_LIVE_MODE)dense_live30::report();
    ++operations;assert(operations<=2*L);
    cout<<"a "<<cells.size();
    for(int c:cells)cout<<' '<<c/n<<' '<<c%n;
    cout<<endl;
    int val;if(!(cin>>val))exit(0);
    return val==1;
  }
  void propagate(Clock::time_point deadline){
    bool changed;
    do{
      if(Clock::now()>=deadline)return;
      changed=false;
      for(int i=0;i<L;++i)if(observed[i]>=0){
        int lo=0,hi=0;
        for(auto& s:shapes){lo+=s.cover[i]==s.active_count;hi+=s.cover[i]>0;}
        assert(lo<=observed[i]&&observed[i]<=hi);
        if(lo==hi)continue;
        if(observed[i]==lo||observed[i]==hi){
          for(auto& s:shapes)if(s.cover[i]>0&&s.cover[i]<s.active_count)
            s.filter(i,observed[i]==hi);
          changed=true;
        }
      }
    }while(changed);
    for(int i=0;i<L;++i){
      int lo=0,hi=0;
      for(auto& s:shapes){lo+=s.cover[i]==s.active_count;hi+=s.cover[i]>0;}
      lower[i]=observed[i]<0?lo:observed[i];
      upper[i]=observed[i]<0?hi:observed[i];
    }
  }
  int next_dig()const{
    int best=-1;
    double best_score=-1;
    for(int i=0;i<L;++i)if(observed[i]<0&&lower[i]<upper[i]){
      double score=0;
      for(auto& s:shapes){
        double p=double(s.cover[i])/s.active_count;
        score+=p*(1-p);
      }
      // A support-ambiguous cell is immediately useful even if it does not
      // distinguish placements as well as a cell already known to contain oil.
      if(lower[i]==0)score*=1.18;
      if(score>best_score){best_score=score;best=i;}
    }
    return best;
  }
  void finish_scan(){
    vector<int> found;
    int accumulated=0;
    for(int i=0;i<L;++i)if(observed[i]>0){found.push_back(i);accumulated+=observed[i];}
    for(int i=0;i<L&&accumulated<total;++i)if(observed[i]<0){
      if(int v=dig(i);v>0){found.push_back(i);accumulated+=v;}
    }
    if(!answer(found))throw logic_error("scan must recover the true support");
  }
  void solve(bool active,Clock::time_point deadline){
    if(!active){finish_scan();return;}
    for(int i=0;i<L;++i){
      propagate(deadline);
      if(Clock::now()>=deadline)break;
      int lo_total=accumulate(lower.begin(),lower.begin()+L,0);
      int hi_total=accumulate(upper.begin(),upper.begin()+L,0);
      assert(lo_total<=total&&total<=hi_total);
      if(lo_total==total||hi_total==total){
        const auto& exact=lo_total==total?lower:upper;
        vector<int> found;
        for(int c=0;c<L;++c)if(exact[c]>0)found.push_back(c);
        if(!answer(found))throw logic_error("mass equality must recover the support");
        return;
      }
      bool known=true;
      vector<int> found;
      for(int c=0;c<L;++c){
        if(lower[c]>0)found.push_back(c);
        else if(upper[c]>0)known=false;
      }
      if(known){
        if(!answer(found))throw logic_error("support is certified");
        return;
      }
      int p=next_dig();
      assert(p>=0);
      dig(p);
    }
    finish_scan();
  }
};
}

namespace terminal {
using Mask=bitset<Limit>;
using Assignment=array<uint16_t,20>;
constexpr int K=12;
constexpr uint64_t MAX_PRODUCT=48000;
constexpr int INF=1'000'000'000;
struct Constraint{int cell,remaining;unsigned variables;};
struct World {array<uint8_t,Limit> counts{};Mask support;};
struct Component {
    vector<int> var;
    vector<Constraint> cons;
    vector<Assignment> small;
    Mask possible,certain;
    int count=0;
    bool complete=false;
};
struct Work{
    long long phases=0,components=0,complete=0,nodes=0,eliminated=0;
    int joint_proof=0,pool=0,pool_size=0,pool_questions=0,answer_actions=0;
    int binary_visits=0,surveys=0,scan=0;
    int survey_k=0,gain_micros=0;
};
struct DSU{
    array<int,20> p;
    DSU(){iota(p.begin(),p.end(),0);}
    int get(int i){return p[i]==i?i:(p[i]=get(p[i]));}
    void merge(int i,int j){p[get(j)]=get(i);}
};

vector<Component> separate(const Solver& s){
    DSU ds;
    vector<Constraint> constraints;
    for(int c=0;c<s.L;++c)if(s.observed[c]>=0){
        unsigned vars=0;
        int r=s.observed[c];
        for(int i=0;i<s.m;++i){
            const auto& v=s.shapes[i];
            if(v.cover[c]==v.active_count)--r;
            else if(v.cover[c]>0)vars|=1u<<i;
        }
        if(!vars){assert(r==0);continue;}
        assert(r>=0&&r<=popcount(vars));
        int first=countr_zero(vars);
        for(auto rem=vars&(vars-1);rem;rem&=rem-1)
            ds.merge(first,countr_zero(rem));
        constraints.push_back({c,r,vars});
    }
    array<int,20> index;index.fill(-1);
    vector<Component> out;
    for(int q=0;q<s.m;++q){
        auto& i=index[ds.get(q)];
        if(i<0){i=out.size();out.emplace_back();}
        out[i].var.push_back(q);
    }
    for(auto c:constraints)out[index[ds.get(countr_zero(c.variables))]].cons.push_back(c);
    return out;
}

void process(Solver& s,Component& out,Work& stats,Clock::time_point stop,bool prune){
    ++stats.components;
    const int n=out.var.size();
    if(n==1&&out.cons.empty()){
        const auto& part=s.shapes[out.var[0]];
        for(int c=0;c<s.L;++c){
            if(part.cover[c]>0)out.possible.set(c);
            if(part.cover[c]==part.active_count)out.certain.set(c);
        }
        out.count=part.active_count;out.complete=true;++stats.complete;
        if(out.count<=K)for(int j=0;j<int(part.pos.size());++j)if(part.pos[j].active){
            Assignment a{};a[0]=j;out.small.push_back(a);
        }
        return;
    }
    uint64_t product=1;
    for(int i:out.var){
        product*=s.shapes[i].active_count;
        if(product>MAX_PRODUCT)break;
    }
    if(product>MAX_PRODUCT||Clock::now()>=stop){
        for(int i:out.var){
            const auto& i0=s.shapes[i];
            for(int c=0;c<s.L;++c){
                if(i0.cover[c])out.possible.set(c);
                if(i0.cover[c]==i0.active_count)out.certain.set(c);
            }
        }
        return;
    }
    sort(out.var.begin(),out.var.end(),[&](int a,int b){
        return pair{s.shapes[a].active_count,a}<pair{s.shapes[b].active_count,b};
    });
    vector<vector<int>> active(n);
    vector<vector<uint8_t>> good(n);
    vector<vector<pair<int,int>>> checks(n);
    vector<int> rest(out.cons.size());
    for(int q=0;q<int(out.cons.size());++q){
        const auto c=out.cons[q];
        int after=popcount(c.variables);
        rest[q]=c.remaining;
        for(int i=0;i<n;++i)if((c.variables>>out.var[i])&1)
            checks[i].emplace_back(q,--after);
        assert(!after);
    }
    for(int i=0;i<n;++i){
        const auto& s0=s.shapes[out.var[i]];
        good[i].assign(s0.pos.size(),0);
        for(int j=0;j<int(s0.pos.size());++j)if(s0.pos[j].active)active[i].push_back(j);
    }
    Assignment chosen{};
    bool abort=false;
    unsigned work=0;
    out.certain.set();
    auto dfs=[&](auto& self,int at,const Mask& mask)->void{
        if((++work&255)==0&&Clock::now()>=stop){abort=true;return;}
        if(at==n){
            ++out.count;
            if(out.count<=K)out.small.push_back(chosen);
            out.possible|=mask;out.certain&=mask;
            for(int i=0;i<n;++i)good[i][chosen[i]]=1;
            return;
        }
        const int r=out.var[at];
        for(int id:active[at]){
            const auto& m=s.shapes[r].pos[id].mask;
            bool valid=true;
            for(auto [j,left]:checks[at]){
                const int v=rest[j]-m[out.cons[j].cell];
                if(v<0||v>left){valid=false;break;}
            }
            if(!valid)continue;
            for(auto [j,left]:checks[at])rest[j]-=m[out.cons[j].cell];
            chosen[at]=id;
            self(self,at+1,mask|m);
            for(auto [j,left]:checks[at])rest[j]+=m[out.cons[j].cell];
            if(abort)return;
        }
    };
    dfs(dfs,0,Mask{});
    stats.nodes+=work;
    if(abort){
        out.count=0;out.small.clear();
        out.possible.reset();out.certain.reset();
        for(int i:out.var){
            const auto& z=s.shapes[i];
            for(int c=0;c<s.L;++c){
                if(z.cover[c]>0)out.possible.set(c);
                if(z.cover[c]==z.active_count)out.certain.set(c);
            }
        }
        return;
    }
    assert(out.count>0);
    out.complete=true;
    ++stats.complete;
    if(prune)for(int i=0;i<n;++i){
        auto& v=s.shapes[out.var[i]];
        for(int x:active[i])if(!good[i][x]){
            auto& p=v.pos[x];p.active=false;
            --v.active_count;++stats.eliminated;
            for(int c:p.cells)--v.cover[c];
        }
        assert(v.active_count>0);
    }
}

vector<World> assemble(const Solver& s,const vector<Component>& z){
    int prod=1;
    for(const auto& c:z){
        if(!c.complete||c.count>K||prod*c.count>K)return {};
        prod*=c.count;
    }
    assert(prod>=1);
    vector<World> out;
    out.reserve(prod);
    World w;
    auto rec=[&](auto& f,int i)->void{
        if(i==int(z.size())){
            for(int c=0;c<s.L;++c)w.support[c]=w.counts[c]>0;
            out.push_back(w);
            return;
        }
        const auto& v=z[i];
        for(const auto& comb:v.small){
            for(int q=0;q<int(v.var.size());++q)
                for(int c:s.shapes[v.var[q]].pos[comb[q]].cells)++w.counts[c];
            f(f,i+1);
            for(int q=0;q<int(v.var.size());++q)
                for(int c:s.shapes[v.var[q]].pos[comb[q]].cells)--w.counts[c];
        }
    };
    rec(rec,0);
    assert(int(out.size())==prod);
    return out;
}

struct Query{int cell;vector<unsigned> parts;};
struct Planner {
    const vector<World>& w;
    bool guess;
    vector<Mask> const_sets;
    vector<unsigned> groups;
    vector<Query> queries;
    vector<int> memo,how;
    Planner(const vector<World>& w,int cells,bool guess):w(w),guess(guess),memo(1u<<w.size(),-1),how(memo.size(),0){
        assert(!w.empty()&&w.size()<=K);
        for(int i=0;i<int(w.size());++i){
            auto it=find(const_sets.begin(),const_sets.end(),w[i].support);
            if(it==const_sets.end()){
                const_sets.push_back(w[i].support);
                groups.push_back(1u<<i);
            }else groups[it-const_sets.begin()]|=1u<<i;
        }
        set<vector<unsigned>> seen;
        for(int c=0;c<cells;++c){
            array<unsigned,21> box{};
            for(int i=0;i<int(w.size());++i)box[w[i].counts[c]]|=1u<<i;
            vector<unsigned> p;
            for(unsigned b:box)if(b)p.push_back(b);
            if(p.size()<2)continue;
            sort(p.begin(),p.end());
            if(seen.insert(p).second)queries.push_back({c,std::move(p)});
        }
    }
    int solve(unsigned a){
        if(memo[a]>=0)return memo[a];
        int best=INF,act=0;
        for(int j=0;j<int(groups.size());++j)if((a&groups[j])==a){
            how[a]=-j-1;
            return memo[a]=0;
        }
        // Compute the best drill before comparisons with guesses. A tie keeps
        // the exact observation. A false guess costs one; a correct one is free.
        for(int j=0;j<int(queries.size());++j){
            int opt=popcount(a);
            bool cuts=true;
            for(unsigned part:queries[j].parts){
                const unsigned b=part&a;
                if(!b)continue;
                if(b==a){cuts=false;break;}
                opt+=solve(b);
                if(opt>=best){cuts=false;break;}
            }
            if(cuts&&opt<best){best=opt;act=j+1;}
        }
        if(guess)for(int j=0;j<int(groups.size());++j)if(groups[j]&a){
            const unsigned b=a&~groups[j];
            const int opt=popcount(b)+solve(b);
            if(opt<best){best=opt;act=-j-1;}
        }
        assert(act!=0&&best<INF);
        how[a]=act;
        return memo[a]=best;
    }
};

double response(int y,double mean,double sigma){
    const double den=1.4142135623730950488*sigma;
    if(!y)return .5*erfc((mean-.5)/den);
    const double l=(y-.5-mean)/den,h=(y+.5-mean)/den;
    if(l>=0.)return .5*(erfc(l)-erfc(h));
    if(h<=0.)return .5*(erfc(-h)-erfc(-l));
    return 1.-.5*(erfc(h)+erfc(-l));
}
struct Survey{
    vector<int> cells;
    array<int,K> sums{};
    double gain=0;
};
Survey design(const Planner& d,unsigned state,int g,int h,int l,double eps,int prior_paid_actions,
              Clock::time_point stop){
    Survey best;
    const unsigned a=state&d.groups[g],b=state&d.groups[h];
    const int na=popcount(a),nb=popcount(b);
    const double prior_err=double(min(na,nb))/(na+nb);
    const double floor=prior_paid_actions?0.:1./sqrt(l);
    const double direct=prior_err+(1.-prior_err)*floor;
    double current=direct;
    vector<pair<int,int>> deltas;
    for(int c=0;c<l;++c){
        int x=0,y=0;
        for(unsigned r=a;r;r&=r-1)x+=d.w[countr_zero(r)].counts[c];
        for(unsigned r=b;r;r&=r-1)y+=d.w[countr_zero(r)].counts[c];
        deltas.emplace_back(x*nb-y*na,c);
    }
    sort(deltas.begin(),deltas.end(),[](auto x,auto y){return x>y;});
    vector<int> ids;
    for(unsigned t=state;t;t&=t-1)ids.push_back(countr_zero(t));
    for(int polarity=0;polarity<2;++polarity){
        if(polarity)reverse(deltas.begin(),deltas.end());
        array<int,K> sum{};
        for(int i=0;i<l;++i){
            if((i&15)==0&&Clock::now()>=stop)return best;
            const auto [rank,q]=deltas[i];
            for(int j:ids)sum[j]+=d.w[j].counts[q];
            const int k=i+1;
            if(k<2)continue;
            const double cost=1./sqrt(k);
            if(cost+1e-9>=current)continue;
            const double sigma=sqrt(k*eps*(1.-eps));
            double mu[K];
            double lo=1e9,hi=-1e9;
            for(int j:ids){
                mu[j]=k*eps+(1.-2.*eps)*sum[j];
                lo=min(lo,mu[j]);hi=max(hi,mu[j]);
            }
            double err=0.;
            const int lout=max(0,int(floorl(lo-8.*sigma))),rout=int(ceill(hi+8.*sigma));
            for(int r=lout;r<=rout;++r){
                double pa=0.,pb=0.;
                for(int j:ids){
                    const double p=response(r,mu[j],sigma);
                    if((a>>j)&1)pa+=p;
                    else pb+=p;
                }
                err+=min(pa,pb);
                if(err/(na+nb)+cost>=current)break;
            }
            const double score=cost+err/(na+nb);
            if(score+1e-9<current){
                current=score;
                best.cells.clear();best.cells.reserve(k);
                for(int j=0;j<k;++j)best.cells.push_back(deltas[j].second);
                best.sums=sum;best.gain=direct-current;
            }
        }
    }
    return best;
}

int choose_binary(const Planner& d,unsigned state,int g,int h,const Survey& q,int y,double eps){
    const int k=q.cells.size();
    const double sigma=sqrt(k*eps*(1.-eps));
    double a=0.,b=0.;
    for(unsigned s=state;s;s&=s-1){
        int j=countr_zero(s);
        const double mu=k*eps+(1.-2.*eps)*q.sums[j];
        if((d.groups[g]>>j)&1)a+=response(y,mu,sigma);
        else b+=response(y,mu,sigma);
    }
    return a>=b?g:h;
}

vector<int> cells(const Mask& x,int l){
    vector<int> v;
    for(int c=0;c<l;++c)if(x[c])v.push_back(c);
    return v;
}

bool submit(Solver& s,const Mask& mask,Work& w){
    ++w.answer_actions;
#ifdef AHC030_STATS
    cout<<"#COST "<<w.phases<<' '<<w.components<<' '<<w.complete<<' '<<w.nodes<<' '<<w.eliminated
        <<' '<<w.joint_proof<<' '<<w.pool<<' '<<w.pool_size<<' '<<w.pool_questions<<' '
        <<w.answer_actions<<' '<<w.binary_visits<<' '<<w.surveys<<' '<<w.scan<<' '
        <<w.survey_k<<' '<<w.gain_micros<<'\n';
#endif
    return s.answer(cells(mask,s.L));
}

void finish_solver(Solver& s,const vector<World>& w,int mode,Work& z,Clock::time_point stop){
    ++z.pool;z.pool_size=w.size();
    Planner d(w,s.L,mode>=2);
    unsigned alive=(1u<<w.size())-1;
    bool surveyed=false;
    for(;;){
        if(mode==3&&!surveyed&&Clock::now()<stop){
            int a=-1,b=-1;
            for(int j=0;j<int(d.groups.size());++j)if(d.groups[j]&alive){
                if(a<0)a=j;
                else if(b<0)b=j;
                else{b=-1;break;}
            }
            if(b>=0){
                ++z.binary_visits;
                const auto q=design(d,alive,a,b,s.L,s.eps,s.operations,stop);
                surveyed=true;
                if(!q.cells.empty()){
                    ++z.surveys;z.survey_k=q.cells.size();
                    z.gain_micros=int(lround(q.gain*1e6));
                    const int value=s.survey(q.cells);
                    const int g=choose_binary(d,alive,a,b,q,value,s.eps);
                    if(submit(s,d.const_sets[g],z))return;
                    if(!submit(s,d.const_sets[a+b-g],z))throw logic_error("binary support proof");
                    return;
                }
            }
        }
        if(Clock::now()>=stop&&mode>=2){
            int u=-1,best=-1;
            for(int i=0;i<int(d.groups.size());++i){
                int count=popcount(alive&d.groups[i]);
                if(count>best){best=count;u=i;}
            }
            assert(best>0);
            if(submit(s,d.const_sets[u],z))return;
            alive&=~d.groups[u];
            assert(alive);
            continue;
        }
        d.solve(alive);
        const int action=d.how[alive];
        if(action<0){
            const int g=-action-1;
            if(submit(s,d.const_sets[g],z))return;
            alive&=~d.groups[g];
        }else{
            ++z.pool_questions;
            const int c=d.queries[action-1].cell;
            assert(s.observed[c]<0);
            const int value=s.dig(c);
            for(unsigned a=alive;a;a&=a-1){
                const int j=countr_zero(a);
                if(w[j].counts[c]!=value)alive&=~(1u<<j);
            }
        }
        assert(alive);
    }
}
void backup(Solver& s,Work& w){
    ++w.scan;
    int score=0;
    Mask found;
    for(int c=0;c<s.L;++c)if(s.observed[c]>0){score+=s.observed[c];found.set(c);}
    for(int c=0;c<s.L&&score<s.total;++c)if(s.observed[c]<0){
        const int x=s.dig(c);score+=x;
        if(x)found.set(c);
    }
    if(!submit(s,found,w))throw logic_error("scan proof");
}

} // namespace terminal
using terminal::World;
using terminal::Mask;
#ifndef AHC030_WEIGHTED_CUT
#define AHC030_WEIGHTED_CUT 0
#endif
#ifndef AHC030_WEIGHTED_CUT_K
#define AHC030_WEIGHTED_CUT_K 15
#endif
namespace weightedcut30 {
struct Block {array<uint8_t,Limit> counts{};Mask support;double weight=0.;int group=-1;};
struct Move {int cell=-1,group=-1;double cost=1e100;};
struct Tree{
    vector<Mask> supports;
    vector<Block> b;
    vector<unsigned> groups;
    vector<pair<int,vector<unsigned>>> q;
    vector<double> mass,memo;
    vector<int> pick;
    bool guess=true,timeout=false;
    int nodes=0;
    Clock::time_point stop;
    Tree(vector<Block> w,int L,bool g,Clock::time_point e):b(move(w)),guess(g),stop(e){
        const int K=b.size();mass.assign(1u<<K,0.);memo.assign(1u<<K,-1.);pick.resize(1u<<K);memo[0]=0.;
        for(int i=0;i<K;++i){
            auto a=find(supports.begin(),supports.end(),b[i].support);
            if(a==supports.end()){b[i].group=supports.size();supports.push_back(b[i].support);groups.push_back(0);}
            else b[i].group=a-supports.begin();
            groups[b[i].group]|=1u<<i;
        }
        for(unsigned s=1;s<mass.size();++s)mass[s]=mass[s&(s-1)]+b[countr_zero(s)].weight;
        set<vector<unsigned>> used;
        for(int c=0;c<L;++c){
            array<unsigned,21> a{};
            for(int i=0;i<K;++i)a[b[i].counts[c]]|=1u<<i;
            vector<unsigned> w;for(auto x:a)if(x)w.push_back(x);
            if(w.size()<2)continue;
            sort(w.begin(),w.end());
            if(used.insert(w).second)q.emplace_back(c,move(w));
        }
    }
    double solve(unsigned m){
        if(memo[m]>=0.)return memo[m];
        if((++nodes&127)==0&&Clock::now()>=stop){timeout=true;return 1e99;}
        for(int i=0;i<int(groups.size());++i)if((m&groups[i])==m){
            pick[m]=-i-1;return memo[m]=0.;
        }
        double best=1e99;int key=0;
        if(guess){
            vector<double> order;
            for(unsigned a:groups)if(m&a)order.push_back(mass[m&a]);
            sort(order.begin(),order.end(),greater<double>());
            best=0.;for(int i=0;i<int(order.size());++i)best+=i*order[i];
            for(int i=0;i<int(groups.size());++i)if(mass[m&groups[i]]==order[0]){key=-i-1;break;}
        }
        for(int i=0;i<int(q.size());++i){
            double v=mass[m];bool ok=v<best;
            if(!ok)continue;
            for(unsigned a:q[i].second)if(a&m){
                if((a&m)==m){ok=false;break;}
                v+=solve(a&m);if(v>=best){ok=false;break;}
            }
            if(timeout)return 1e99;
            if(ok){best=v;key=i+1;}
        }
        if(guess)for(int i=0;i<int(groups.size());++i)if(m&groups[i]){
            unsigned left=m&~groups[i];double v=mass[left];
            if(v>=best)continue;
            v+=solve(left);if(v<best){best=v;key=-i-1;}
            if(timeout)return 1e99;
        }
        assert(key!=0);pick[m]=key;return memo[m]=best;
    }
    Move plan(){
        unsigned m=mass.size()-1;double cost=solve(m);
        if(timeout)return {};
        const int r=pick[m];
        if(r<0)return {-1,-r-1,cost};
        return {q[r-1].first,-1,cost};
    }
};
struct Answer{double cost=1e100;int cell=-1,group=-1,work=0;};
template<class B> Answer select(const B& b,const Solver&s,bool can_guess,Clock::time_point t){
    vector<Block> w;vector<int> b_index;
    unordered_map<string,int> ids;
    for(int i:b.live){
        const auto& x=b.w[i].w;
        string sig((char*)x.counts.data(),s.L);
        auto [it,yes]=ids.try_emplace(move(sig),w.size());
        if(yes){
            w.push_back({x.counts,x.support,b.prob[i],-1});
            b_index.push_back(i);
        }else w[it->second].weight+=b.prob[i];
        if(w.size()>AHC030_WEIGHTED_CUT_K)return {};
    }
    if(w.empty())return {};
    auto end=min(t,Clock::now()+chrono::milliseconds(6));
    Tree plan(move(w),s.L,can_guess,end);
    auto a=plan.plan();
    int g=-1;
    if(a.group>=0){
        const Mask& support=plan.supports[a.group];
        auto q=find(b.masks.begin(),b.masks.end(),support);
        assert(q!=b.masks.end());
        g=q-b.masks.begin();
    }
    return {a.cost,a.cell,g,plan.nodes};
}
}

namespace posterior30 {
struct Hidden { World w; array<uint16_t,20> at{}; int group=-1;};
struct Study {int entry=0,survey=0,dig=0,guess=0,wrong=0,fall=0,soft=0,steps=0,join=0; double tail=0.;};
Study st;
struct Belief {
    vector<Hidden> w;
    vector<Mask> masks;
    vector<int> live;
    vector<double> logw,prob,group;
    int L=0;
    void finish(){
        unordered_map<Mask,int> ids;ids.reserve(w.size());
        for(auto& a:w){
            auto [it,ins]=ids.try_emplace(a.w.support,masks.size());
            if(ins)masks.push_back(a.w.support);
            a.group=it->second;
        }
        live.resize(w.size());iota(live.begin(),live.end(),0);
        logw.assign(w.size(),0.);
        prob.resize(w.size());group.resize(masks.size());
    }
    int normalize(){
        fill(group.begin(),group.end(),0.);
        double mx=-1e100,total=0;
        for(int i:live)mx=max(mx,logw[i]);
        for(int i:live)total+=(prob[i]=exp(logw[i]-mx));
        for(int i:live)group[w[i].group]+=(prob[i]/=total);
        return max_element(group.begin(),group.end())-group.begin();
    }
    void dig(int c,int x){
        erase_if(live,[&](int i){return w[i].w.counts[c]!=x;});
        assert(!live.empty());
    }
    void wrong(int g){
        erase_if(live,[&](int i){return w[i].group==g;});
        assert(!live.empty());
    }
};
Belief enumerate(const Solver&s,int cap,Clock::time_point stop){
    Belief b; b.L=s.L;
    int product=1;
    for(const auto& a:s.shapes){
        if(a.active_count<=0||product>cap/a.active_count)return {};
        product*=a.active_count;
    }
    if(product<=1)return {};
    vector<vector<int>> domain(s.shapes.size());
    for(int i=0;i<int(s.shapes.size());++i){
        for(int j=0;j<int(s.shapes[i].pos.size());++j)
          if(s.shapes[i].pos[j].active)domain[i].push_back(j);
        assert(!domain[i].empty());
    }
    vector<int> order(domain.size());iota(order.begin(),order.end(),0);
    sort(order.begin(),order.end(),[&](int a,int c){return domain[a].size()<domain[c].size();});
    vector<int> observed;
    for(int c=0;c<s.L;++c)if(s.observed[c]>=0)observed.push_back(c);
    b.w.reserve(product);
    Hidden x;
    bool finished=true;
    int tick=0;
    auto dfs=[&](auto&& self,int at,Mask mask)->void{
        if((++tick&127)==0&&Clock::now()>=stop){finished=false;return;}
        if(at==int(order.size())){
            for(int c:observed)if(x.w.counts[c]!=s.observed[c])return;
            x.w.support=mask;
            b.w.push_back(x);return;
        }
        int f=order[at];
        for(int j:domain[f]){
            const auto& v=s.shapes[f].pos[j];
            bool ok=true;
            for(int c:v.cells){++x.w.counts[c];if(s.observed[c]>=0&&x.w.counts[c]>s.observed[c])ok=false;}
            x.at[f]=j;
            if(ok)self(self,at+1,mask|v.mask);
            for(int c:v.cells)--x.w.counts[c];
            if(!finished)break;
        }
    };
    dfs(dfs,0,{});
    if(!finished||b.w.empty())return {};
    b.finish();return b;
}
Belief enumerate_join(const Solver& s,int cap,Clock::time_point deadline,int budget_ms=10){
    const int m=s.shapes.size();
    uint64_t product=1,gate=uint64_t(cap)*uint64_t(400);
    for(const auto& f:s.shapes){
        if(product>gate/f.active_count)return {};
        product*=f.active_count;
    }
    if(product<=cap||s.operations<2||m>9)return {};
    const Clock::time_point stop=min(deadline,Clock::now()+chrono::milliseconds(budget_ms));
    Mask observed_mask;
    vector<int> observed;
    for(int c=0;c<s.L;++c)if(s.observed[c]>=0){
        observed_mask[c]=1;observed.push_back(c);
    }
    struct Signature {Mask Seen;vector<int> positions;vector<int> changed;};
    vector<vector<Signature>> layer(m);
    vector<int> order(m);iota(order.begin(),order.end(),0);
    for(int i=0;i<m;++i){
        unordered_map<Mask,int> ids;
        for(int j=0;j<int(s.shapes[i].pos.size());++j){
            const auto& p=s.shapes[i].pos[j];if(!p.active)continue;
            const Mask u=p.mask&observed_mask;
            auto [it,ins]=ids.try_emplace(u,layer[i].size());
            if(ins)layer[i].push_back({u,{},{}});
            layer[i][it->second].positions.push_back(j);
        }
    }
    // First assign fields with more informative footprints.
    stable_sort(order.begin(),order.end(),[&](int a,int b){return layer[a].size()>layer[b].size();});
    vector<vector<int8_t>> lo(m+1,vector<int8_t>(observed.size())),hi=lo;
    for(int i=m-1;i>=0;--i){
        const int j=order[i];lo[i]=lo[i+1];hi[i]=hi[i+1];
        for(auto& sg:layer[j])for(int k=0;k<int(observed.size());++k)if(sg.Seen[observed[k]])sg.changed.push_back(k);
        for(int k=0;k<int(observed.size());++k){
            int c=observed[k];
            bool all=true,any=false;
            for(const auto& g:layer[j]){all&=g.Seen[c];any|=g.Seen[c];}
            lo[i][k]+=all;hi[i][k]+=any;
        }
    }
    Belief b;b.L=s.L;
    array<int,20> marks{};
    Hidden x;
    vector<int> left;for(int c:observed)left.push_back(s.observed[c]);
    int tick=0,solutions=0; bool valid=true;
    auto expand=[&](auto&& self,int at,Mask mask)->void{
        if((++tick&255)==0&&(tick>160000||Clock::now()>=stop)){valid=false;return;}
        if(at==m){x.w.support=mask;b.w.push_back(x);return;}
        const int f=order[at];
        for(int j:layer[f][marks[at]].positions){
            const auto& p=s.shapes[f].pos[j];x.at[f]=j;
            for(int u:p.cells)++x.w.counts[u];
            self(self,at+1,mask|p.mask);
            for(int u:p.cells)--x.w.counts[u];
            if(!valid)return;
        }
    };
    auto visit=[&](auto&& self,int at,int factor)->void{
        if((++tick&127)==0&&(tick>160000||Clock::now()>=stop)){valid=false;return;}
        for(int j=0;j<int(left.size());++j)
            if(left[j]<lo[at][j]||left[j]>hi[at][j])return;
        if(at==m){
            if(factor>cap-solutions){valid=false;return;}
            solutions+=factor;
            expand(expand,0,{});
            return;
        }
        int f=order[at];
        for(int j=0;j<int(layer[f].size());++j){
            const auto& g=layer[f][j];
            for(int c:g.changed)--left[c];
            marks[at]=j;
            int sz=g.positions.size();
            self(self,at+1,factor>cap/sz?cap+1:factor*sz);
            for(int c:g.changed)++left[c];
            if(!valid)return;
        }
    };
    visit(visit,0,1);
    if(!valid||b.w.empty())return {};
    assert(int(b.w.size())==solutions);
    b.finish();return b;
}

using Site=pair<int,double>;
vector<Site> sample(const Belief& b,int maximum,double shift){
    vector<Site> z;
    if(int(b.live.size())<=maximum){
        for(int i:b.live)if(b.prob[i]>0)z.emplace_back(i,b.prob[i]);
        return z;
    }
    int n=0;double w=0.;
    for(int i:b.live){
        w+=b.prob[i];
        int count=0;
        while(n<maximum && (n+shift)/maximum<=w){++n;++count;}
        if(count)z.emplace_back(i,double(count)/maximum);
    }
    if(n<maximum){
        if(z.empty()||z.back().first!=b.live.back())z.emplace_back(b.live.back(),0.);
        z.back().second+=double(maximum-n)/maximum;
    }
    return z;
}
struct Probe{
    vector<int> cs;
    Mask mask;
    double price=0,gain=0,risk=1e100;
    explicit Probe(vector<int> v):cs(std::move(v)){
        for(int q:cs)mask[q]=1;
        price=cs.size()>=2?1./sqrt(cs.size()):1.;
    }
};
double guesses(vector<double> x,int cap=64){
    sort(x.begin(),x.end(),greater<double>());
    double gain=0;
    for(int i=1;i<int(x.size());++i)gain+=min(i,cap)*x[i];
    return gain;
}
struct Scorer{
    const Belief& b;
    vector<Site> small;
    vector<int> relevant;
    vector<int> compact;
    int groups=0;
    int total;
    double eps;
    Scorer(const Belief& v,vector<Site> t,int tot,double e):b(v),small(std::move(t)),compact(b.group.size(),-1),total(tot),eps(e) {
        vector<int> used;
        for(auto [i,p]:small)used.push_back(b.w[i].group);
        sort(used.begin(),used.end());used.erase(unique(used.begin(),used.end()),used.end());
        for(int i:used){compact[i]=groups++;relevant.push_back(i);}
    }
    vector<int> values(const Probe&q)const{
        vector<int> v;v.reserve(small.size());
        for(auto [j,p]:small){
            int y=0;const auto& w=b.w[j].w.counts;
            for(int c:q.cs)y+=w[c];
            v.push_back(y);
        }
        return v;
    }
    void coarse(Probe& q,const vector<int>& v)const{
        double mu=0,sq=0;
        vector<double> mass(groups),sum(groups);
        for(int i=0;i<int(v.size());++i){
            const auto [j,p]=small[i];
            double z=v[i];int k=compact[b.w[j].group];
            mu+=p*z;sq+=p*z*z;
            mass[k]+=p;sum[k]+=p*z;
        }
        double marginal=0;
        for(int i=0;i<groups;++i)if(mass[i]>0) marginal+=sum[i]*sum[i]/mass[i];
        const double between=max(0.,marginal-mu*mu), within=max(0.,sq-marginal);
        if(q.cs.size()>1){
            double noise=double(q.cs.size())*eps*(1-eps)/((1-2*eps)*(1-2*eps));
            q.gain=.5*log1p(between/(noise+within))/q.price;
        }else{
            vector<double> joint((total+1)*groups),sum_v(total+1);
            const auto add=[&](int bin,int g){return bin*groups+g;};
            for(int i=0;i<int(v.size());++i){
                auto [j,p]=small[i];
                joint[add(v[i],compact[b.w[j].group])]+=p;sum_v[v[i]]+=p;
            }
            for(int u=0;u<=total;++u)if(sum_v[u]>0)for(int g=0;g<groups;++g){
                const double p=joint[add(u,g)];
                if(p>0)q.gain+=p*log(p/(mass[g]*sum_v[u]));
            }
        }
    }
    double fine(const Probe& q,const vector<int>& v,int cap)const{
        const int k=q.cs.size();
        vector<double> joint((total+1)*groups);
        vector<int> active;
        vector<unsigned char> mark(total+1);
        for(int i=0;i<int(v.size());++i){
            const auto [j,p]=small[i];const int z=v[i];
            joint[z*groups+compact[b.w[j].group]]+=p;
            if(!mark[z]){active.push_back(z);mark[z]=1;}
        }
        double expected=q.price;
        vector<double> y(groups);
        if(k==1){
            for(int z:active){
                copy_n(joint.begin()+z*groups,groups,y.begin());
                expected+=guesses(y,cap);
            }
            return expected;
        }
        double sig=sqrt(k*eps*(1-eps));
        int lo=*min_element(active.begin(),active.end()),hi=*max_element(active.begin(),active.end());
        int minout=max(0,int(floor(k*eps+(1-2*eps)*lo-7.5*sig)));
        int maxout=int(ceil(k*eps+(1-2*eps)*hi+7.5*sig));
        for(int r=minout;r<=maxout;++r){
            fill(y.begin(),y.end(),0.);
            for(int z:active){
                const double p=terminal::response(r,k*eps+(1-2*eps)*z,sig);
                if(p<1e-16)continue;
                for(int g=0;g<groups;++g)y[g]+=p*joint[z*groups+g];
            }
            expected+=guesses(y,cap);
        }
        return expected;
    }
};
struct Guard {
    int survey_bound=0, guess_bound=0;
    double spent=0;
};
struct Xor {uint64_t x=931694105391ULL;
 unsigned operator()(){x^=x<<7;x^=x>>9;return unsigned(x^(x>>32));}
 double uniform(){return double((*this)())*(1./4294967296.);}
};
void condition(Solver& s,Belief& b,const Probe& q,const int total,int y){
    const int k=q.cs.size();
    const double sigma=sqrt(k*s.eps*(1.-s.eps));
    vector<double> loglike(total+1);
    for(int t=0;t<=total;++t)loglike[t]=log(max(1e-280,terminal::response(y,k*s.eps+(1-2*s.eps)*t,sigma)));
    vector<vector<int>> sums(s.shapes.size());
    for(int i=0;i<int(s.shapes.size());++i){
        sums[i].reserve(s.shapes[i].pos.size());
        for(const auto& p:s.shapes[i].pos)sums[i].push_back((p.mask&q.mask).count());
    }
    for(int j:b.live){
        int sum=0;
        for(int i=0;i<int(sums.size());++i)sum+=sums[i][b.w[j].at[i]];
        b.logw[j]+=loglike[sum];
    }
}
void ask_survey(Solver& s,Belief& b,const Probe& q,const int total){
    const int y=s.survey(q.cs);condition(s,b,q,total,y);
}
void trace() {
#if AHC030_POSTERIOR_STATS
    auto z=st;
    cout<<"#POST "<<z.entry<<' '<<z.steps<<' '<<z.survey<<' '<<z.dig<<' '
        <<z.guess<<' '<<z.wrong<<' '<<z.fall<<' '<<z.soft<<' '<<z.join<<'\n';
#endif
}
bool decide(Solver&s,Belief& b,terminal::Work&w,Clock::time_point stop){
    st.entry++;st.steps=b.w.size();
    Guard guard;
    guard.survey_bound=s.operations<12?42:25;
    guard.guess_bound=5;
    Xor rng;
    for(int turn=0;turn<s.L+70;++turn){
        if(Clock::now()>=stop){++st.fall;return false;}
        const int best=b.normalize();
        int group_count=0;
        for(double p:b.group)group_count+=p>1e-15;
        // Completion requires exact observed feasibility, not zero floating-point weight.
        bool exactly=true;
        for(int j:b.live)if(b.w[j].group!=best){exactly=false;break;}
        if(exactly){trace();if(!terminal::submit(s,b.masks[best],w))throw logic_error("posterior proof");return true;}
        bool do_survey=st.survey<guard.survey_bound && s.operations<s.L;
        auto subset=sample(b,220,rng.uniform());
        vector<double> pm(s.L),stat(s.L),skipped;
        for(auto [j,p]:subset){
            const auto& v=b.w[j].w.counts;
            for(int c=0;c<s.L;++c){pm[c]+=p*v[c];stat[c]+=p*v[c]*v[c];}
        }
        vector<pair<double,int>> interesting;
        for(int c=0;c<s.L;++c)if(s.observed[c]<0){
            double v=stat[c]-pm[c]*pm[c];
            if(v>1e-12)interesting.emplace_back(-v,c);
        }
        sort(interesting.begin(),interesting.end());
        if(interesting.empty()){
            // If weighted particles are too peaked, exact possible worlds still
            // contain the answer. Find any unobserved differing count.
            for(int c=0;c<s.L;++c)if(s.observed[c]<0){
                const int x0=b.w[b.live[0]].w.counts[c];
                for(int j:b.live)if(b.w[j].w.counts[c]!=x0){interesting.emplace_back(0.,c);break;}
            }
        }
        assert(!interesting.empty());
        Scorer scorer(b,subset,s.total,s.eps);
        vector<Probe> pool;
        set<vector<int>> seen;
        auto offer=[&](vector<int> cs){
            if(cs.empty())return;
            sort(cs.begin(),cs.end());
            if(seen.insert(cs).second)pool.emplace_back(std::move(cs));
        };
        for(int i=0;i<min(9,int(interesting.size()));++i)offer({interesting[i].second});
        if(do_survey){
            // Spatial bisections and masks focused on a difference of two valid worlds.
            for(int xy=0;xy<2;++xy)for(int i:{1,2,3})for(int flip=0;flip<2;++flip){
                vector<int> v;
                for(int c=0;c<s.L;++c)if((((xy?c%s.n:c/s.n)*4<i*s.n)?1:0)^flip)v.push_back(c);
                if(v.size()>1)offer(std::move(v));
            }
            for(int i=0;i<9;++i){
                vector<int> v;int c0=i%3;
                for(int c=0;c<s.L;++c)if(rng()%10<2+2*c0)v.push_back(c);
                if(v.size()>1)offer(std::move(v));
            }
            for(int i=0;i<10;++i){
                int j=subset[rng()%subset.size()].first;
                int k=subset[rng()%subset.size()].first;
                if(i%3==0)for(int t:b.live)if(b.w[t].group==best){j=t;break;}
                if(j==k)continue;
                vector<pair<int,int>> v;
                for(int c=0;c<s.L;++c){
                    int diff=int(b.w[j].w.counts[c])-int(b.w[k].w.counts[c]);
                    if(diff>0)v.emplace_back(-diff,c);
                }
                if(v.size()>1){
                    sort(v.begin(),v.end());
                    const int len=v.size();
                    for(int count:{max(2,len/2),len}){
                        vector<int> q;
                        for(int z=0;z<count;++z)q.push_back(v[z].second);
                        offer(std::move(q));
                    }
                }
            }
        }
        bool fine=do_survey&&AHC030_POSTERIOR_VALUE>0&&(group_count<=24 || (group_count<=70&&b.group[best]>=.24));
        for(auto& q:pool) {
            const auto sums=scorer.values(q);
            scorer.coarse(q,sums);
        }
        if(Clock::now()>=stop){++st.fall;return false;}
        sort(pool.begin(),pool.end(),[](const Probe&a,const Probe&b){return a.gain>b.gain;});
        int k=0;
        bool guess=false;
        const bool can_guess=st.wrong<guard.guess_bound;
        weightedcut30::Answer exact;
        int guess_group=best;
        if constexpr(AHC030_WEIGHTED_CUT){
            if(group_count<=AHC030_WEIGHTED_CUT_K&&b.live.size()<=240&&Clock::now()<stop)
                exact=weightedcut30::select(b,s,can_guess,stop);
        }
        auto select_exact=[&](){
            if(exact.group>=0){guess=true;guess_group=exact.group;}
            else if(exact.cell>=0){
                guess=false;
                auto it=find_if(pool.begin(),pool.end(),[&](auto& q){return q.cs.size()==1&&q.cs[0]==exact.cell;});
                if(it==pool.end())pool.emplace_back(vector<int>{exact.cell}),k=pool.size()-1;
                else k=it-pool.begin();
            }
        };
        if(fine){
            vector<double> local(scorer.groups);
            for(auto [j,p]:scorer.small)local[scorer.compact[b.w[j].group]]+=p;
            const double blind=guesses(local,18);
            double risk=blind;
            guess=can_guess;
            bool got=exact.cost<blind||(exact.cost<1e90&&!can_guess);
            if(got){select_exact();risk=exact.cost;}
            int checked=0,digs=0;
            for(int i=0;i<int(pool.size());++i){
                const bool dig=pool[i].cs.size()==1;
                if(dig)++digs;
                else if(checked>=15)continue;
                if(Clock::now()>=stop)break;
                if(!dig)++checked;
                pool[i].risk=scorer.fine(pool[i],scorer.values(pool[i]),18);
                if(pool[i].risk+(dig?0.00001:.012)<risk||(!got&&!can_guess)){
                    risk=pool[i].risk;k=i;guess=false;got=true;
                }
            }
        }else if(exact.cost<1e90)select_exact();
        else if(can_guess&&b.group[best]>=(AHC030_POSTERIOR_VALUE==0?.65:.70))guess=true;
        if(guess){
            ++st.guess;trace();
            if(terminal::submit(s,b.masks[guess_group],w))return true;
            ++st.wrong;b.wrong(guess_group);continue;
        }
        if(pool[k].cs.size()>1){
            ++st.survey;
            if(fine)++st.soft;
            guard.spent+=pool[k].price;
            ask_survey(s,b,pool[k],s.total);
        }else{
            ++st.dig;
            int c=pool[k].cs[0];assert(s.observed[c]<0);
            int h=s.dig(c);b.dig(c,h);
        }
    }
    ++st.fall;return false;
}
} // namespace posterior30

#ifndef AHC030_ANNEAL
#define AHC030_ANNEAL 0
#endif
#ifndef AHC030_ANNEAL_STEPS
#define AHC030_ANNEAL_STEPS 72000
#endif
namespace assignment30{
struct Fit{Mask support;double score=1e100;int visits=0;};
struct Counts{int tries=0,legal=0,guesses=0,wrong=0,proposals=0,same=0,exact=0;};
Counts stats;
template<class M>
Fit refine(const Solver& s,M& mod,Clock::time_point stop,unordered_set<Mask>* ignored=nullptr,int cap=AHC030_ANNEAL_STEPS) {
    ++stats.tries;
    const auto& tab=mod.factors;
    const int m=s.m,n=tab.size();
    if(n<7||m<=1)return {};
    // Shape/placement major keeps the complete contribution vector contiguous.
    vector<vector<uint16_t>> data(m);
    vector<vector<int>> domain(m);
    vector<vector<double>> prop(m);
    vector<int> weight(n);vector<vector<double>> cost(n);
    for(int j=0;j<n;++j){
        const auto& a=tab[j];weight[j]=a.dig;cost[j].resize(s.total+1);
        if(!a.dig){
            double ma=*max_element(a.likelihood.begin(),a.likelihood.end());
            for(int t=0;t<=s.total;++t)cost[j][t]=log(ma)-log(a.likelihood[t]);
        }
    }
    for(int i=0;i<m;++i){
        const int z=s.shapes[i].pos.size();
        data[i].resize(z*n);
        double f=0;
        for(int j=0;j<z;++j)if(s.shapes[i].pos[j].active){
            domain[i].push_back(j);
            f+=mod.prob[i][j];
            prop[i].push_back(f);
            for(int k=0;k<n;++k)data[i][j*n+k]=tab[k].statistic[i][j];
        }
        assert(!domain[i].empty());
    }
    auto weighted=[&](int i,double u){
        int q=lower_bound(prop[i].begin(),prop[i].end(),u)-prop[i].begin();
        return domain[i][min(q,int(domain[i].size())-1)];
    };
    posterior30::Xor rnd;
    rnd.x^=9676312310711ULL*(1+s.operations);
    vector<Fit> top;
    vector<int> saved;
    double best=1e100;
    int total_steps=cap,restarts=min(7,max(3,total_steps/15000));
    const int seg=total_steps/restarts;
    int lim=seg;
    for(int rt=0;rt<restarts&&Clock::now()<stop;++rt){
        vector<int> base(n),next(n),pos(m);
        for(int i=0;i<m;++i){
            int j=rt>0&&!saved.empty()&&rnd()%5!=0?saved[i]:weighted(i,rnd.uniform());
            if(rt%4==3)j=domain[i][rnd()%domain[i].size()];
            pos[i]=j;
            for(int k=0;k<n;++k)base[k]+=data[i][j*n+k];
        }
        auto full_cost=[&](){
            double sum=0;int fail=0;
            for(int k=0;k<n;++k){
                if(weight[k])fail+=abs(base[k]-tab[k].o.y);
                else sum+=cost[k][base[k]];
            }
            return pair{sum,fail};
        };
        auto [val,viol]=full_cost();
        auto save=[&](){
            if(viol!=0)return;
            if(val>best+9.)return;
            Mask w;
            for(int i=0;i<m;++i)w|=s.shapes[i].pos[pos[i]].mask;
            if(ignored&&ignored->contains(w))return;
            auto f=find_if(top.begin(),top.end(),[&](const Fit&q){return q.support==w;});
            if(f==top.end()){if(top.size()<96)top.push_back({w,val,1});}
            else{f->score=min(f->score,val);++f->visits;}
            if(val<best){best=val;saved=pos;}
        };
        save();
        int q=0;
        for(int it=0;it<lim;++it){
            ++q;
            if((it&255)==0&&Clock::now()>=stop)break;
            const int a=rnd()%m;
            if(domain[a].size()<2)continue;
            const int b=(rt>=2&&rnd()%9==0)?int(rnd()%m):-1;
            const int t=rnd()%3?weighted(a,rnd.uniform()):domain[a][rnd()%domain[a].size()];
            int u=-1;
            if(b>=0&&b!=a)u=rnd()%3?weighted(b,rnd.uniform()):domain[b][rnd()%domain[b].size()];
            if(t==pos[a]&&(u<0||u==pos[b]))continue;
            const uint16_t *inc=data[a].data()+t*n,*dec=data[a].data()+pos[a]*n;
            int bad=0;double sum=0.;
            if(u<0)for(int k=0;k<n;++k){
                int x=base[k]+inc[k]-dec[k];next[k]=x;
                if(weight[k])bad+=abs(x-tab[k].o.y);
                else sum+=cost[k][x];
            }else{
                const uint16_t *q0=data[b].data()+u*n,*q1=data[b].data()+pos[b]*n;
                for(int k=0;k<n;++k){
                    int x=base[k]+inc[k]-dec[k]+q0[k]-q1[k];next[k]=x;
                    if(weight[k])bad+=abs(x-tab[k].o.y);
                    else sum+=cost[k][x];
                }
            }
            double f=double(it)/lim,tau=(rt<2?3.2:2.1)*(1.-f)+.18;
            double jump=sum-val+(1.8+8.*f)*(bad-viol);
            if(jump<=0.||(jump<tau*15.&&rnd.uniform()<exp(-jump/tau))){
                base.swap(next);pos[a]=t;if(u>=0)pos[b]=u;
                val=sum;viol=bad;
                if(viol==0&&(val<=best+1e-11||(it&127)==0))save();
            }
        }
        stats.proposals+=q;
        if(best<1e100)++stats.legal;
    }
    if(top.empty())return {};
    sort(top.begin(),top.end(),[](const Fit&a,const Fit&b){return a.score<b.score;});
    Fit b=top.front();
    double alternative=top.size()>1?top[1].score-b.score:30.;
    // Repeated convergence and a separated runner-up are *screening*
    // heuristics; neither is used as proof or to eliminate other placements.
    if(b.visits>=5&&alternative>=1.5){++stats.exact;return b;}
    if(b.visits>=2&&alternative>=6.)return b;
    return {};
}
}

#ifndef AHC030_COMPONENT_EARLY
#define AHC030_COMPONENT_EARLY 0
#endif
#ifndef AHC030_EARLY_MIN_M
#define AHC030_EARLY_MIN_M 4
#endif
#ifndef AHC030_EARLY_SURVEYS
#define AHC030_EARLY_SURVEYS 34
#endif
#ifndef AHC030_EARLY_BUDGET
#define AHC030_EARLY_BUDGET 660
#endif
#ifndef AHC030_EARLY_DIAG
#define AHC030_EARLY_DIAG 0
#endif
#ifndef AHC030_EXACT_JOIN_MS
#define AHC030_EXACT_JOIN_MS 15
#endif
#ifndef AHC030_EXACT_FAST
#define AHC030_EXACT_FAST 0
#endif
namespace component30{
using Vector=vector<double>;
struct Dist{int first=0;Vector mass;};
struct Stat{int surveys=0,drills=0,prop=0,messages=0,off=0,dirs=0,complete=0,rebuilds=0,informed=0;};
Stat stats;
Dist step(const Dist&a,const Dist&b){
    Dist out{a.first+b.first,Vector(a.mass.size()+b.mass.size()-1)};
    for(int j=0;j<int(b.mass.size());++j)if(b.mass[j]>0.){
        const double x=b.mass[j];auto* d=out.mass.data()+j;
        for(int i=0;i<int(a.mass.size());++i)d[i]+=x*a.mass[i];
    }
    return out;
}
Vector apply(const Dist& a,const Vector& likelihood,int off,int n){
    Vector out(n);
    for(int j=0;j<n;++j){
        const int start=a.first+off+j;
        for(int i=0;i<int(a.mass.size());++i)
            if(start+i>=0&&start+i<int(likelihood.size()))out[j]+=a.mass[i]*likelihood[start+i];
    }
    return out;
}
// A forward product of independent count-generating polynomials and a
// backwards adjoint of the scalar likelihood inner product. No joint
// assignment expansion or separate all-but-one polynomial products.
vector<Vector> messages(const vector<Dist>& h,const Vector& likelihood,bool slow=false) {
    const int m=h.size();
    vector<Vector> ans(m);
    vector<Dist> a(m+1);a[0]={0,{1.}};
    for(int i=0;i<m;++i)a[i+1]=step(a[i],h[i]);
    if(slow){
        vector<Dist> tail(m+1);tail[m]={0,{1.}};
        for(int i=m-1;i>=0;--i)tail[i]=step(h[i],tail[i+1]);
        for(int i=0;i<m;++i)ans[i]=apply(step(a[i],tail[i+1]),likelihood,h[i].first,h[i].mass.size());
        return ans;
    }
    const int lo=a[m].first;
    Vector back(a[m].mass.size());
    for(int x=0;x<int(back.size());++x)if(x+lo<int(likelihood.size()))back[x]=likelihood[x+lo];
    for(int i=m-1;i>=0;--i){
        const auto &z=a[i].mass,&v=h[i].mass;
        ans[i].assign(v.size(),0.);Vector next(z.size());
        for(int j=0;j<int(v.size());++j){
            const double* src=back.data()+j;double sum=0.;
            for(int x=0;x<int(z.size());++x){sum+=z[x]*src[x];next[x]+=v[j]*src[x];}
            ans[i][j]=sum;
        }
        back.swap(next);
    }
    return ans;
}
struct Observation{vector<int> cells;int y;};
struct Factor {
    Observation o;
    vector<vector<uint16_t>> statistic;
    vector<Vector> logarithm;
    Vector likelihood;
    bool dig=false;
};
struct Model {
    Solver& s;
    vector<Factor> factors;
    vector<Vector> logits,prob;
    vector<Observation> surveys;
    int step_count=0,idx=0,num_survey=0,last_model=0;
    bool solved=false;
    Clock::time_point end;
    struct Group{const terminal::Component* c;Vector prob;};
    vector<Group> local_groups;
    array<char,20> grouped{};
    unordered_set<Mask> rejected;int last_anneal=-25,wrong_guesses=0;
    void use(const vector<terminal::Component>& comps){
        local_groups.clear();grouped.fill(0);
        if(AHC030_COMPONENT_EARLY!=3&&AHC030_COMPONENT_EARLY!=4)return;
        for(const auto& g:comps)if(g.var.size()>1&&g.complete&&g.count<=terminal::K&&int(g.small.size())==g.count){
            Vector w(g.count);
            double mx=-1e100;
            for(int j=0;j<g.count;++j){
                for(int k=0;k<int(g.var.size());++k)w[j]+=log(max(1e-18,prob[g.var[k]][g.small[j][k]]));
                mx=max(mx,w[j]);
            }
            double tot=0.;for(double& x:w){x=exp(x-mx);tot+=x;}
            for(double& x:w)x/=tot;
            local_groups.push_back({&g,move(w)});
            for(int a:g.var)grouped[a]=1;
            ++stats.complete;
        }
    }
    posterior30::Xor rng;
    explicit Model(Solver& s,Clock::time_point e):s(s),end(e){
        logits.resize(s.m);prob.resize(s.m);
        for(int i=0;i<s.m;++i)logits[i].resize(s.shapes[i].pos.size()),prob[i].resize(logits[i].size());
    }
    void distribution(int i,Vector& out,const Factor* f)const{
        const auto& v=s.shapes[i].pos;const auto& z=logits[i];
        double best=-1e100,sum=0.;
        for(int j=0;j<int(v.size());++j)if(v[j].active){
            const double x=z[j]-(f?f->logarithm[i][f->statistic[i][j]]:0.);
            out[j]=x;best=max(best,x);
        }else out[j]=-1e110;
        for(int j=0;j<int(v.size());++j){
            out[j]=v[j].active?exp(max(-50.,out[j]-best)):0.;sum+=out[j];
        }
        assert(sum>0.);
        for(double&x:out)x/=sum;
    }
    void apply_factor(int k){
        Factor &f=factors[k];
        vector<Dist> h(s.m);
        for(int i=0;i<s.m;++i){
            distribution(i,prob[i],&f);
            const auto& count=f.statistic[i];
            int lo=INT_MAX,hi=0;
            for(int j=0;j<int(count.size());++j)if(prob[i][j]>0){lo=min(lo,int(count[j]));hi=max(hi,int(count[j]));}
            auto &w=h[i];w.first=lo;w.mass.assign(hi-lo+1,0.);
            for(int j=0;j<int(count.size());++j)if(prob[i][j]>0)w.mass[count[j]-lo]+=prob[i][j];
        }
        auto z=messages(h,f.likelihood,AHC030_COMPONENT_EARLY==9);
        for(int i=0;i<s.m;++i){
            auto &m=f.logarithm[i];
            const double cap=*max_element(z[i].begin(),z[i].end());
            if(cap<1e-280)continue;
            const auto& v=s.shapes[i].pos;
            Vector delta(m.size());
            for(int k=0;k<int(m.size());++k){
                const int j=k-h[i].first;
                const double p=0<=j&&j<int(z[i].size())?z[i][j]/cap:1.;
                const double y=log(max(1e-15,p));
                const double val=(f.dig?.84:.68)*y+(f.dig?.16:.32)*m[k];
                delta[k]=val-m[k];m[k]=val;
            }
            for(int j=0;j<int(v.size());++j)if(v[j].active)logits[i][j]+=delta[f.statistic[i][j]];
        }
        ++stats.messages;
    }
    void add(vector<int> cells,int y){
        Factor f;const int k=cells.size();
        f.dig=k==1;f.o={cells,y};
        if(!f.dig)surveys.push_back(f.o);
        Mask mask;
        for(int c:cells)mask.set(c);
        f.statistic.resize(s.m);f.logarithm.resize(s.m);
        for(int i=0;i<s.m;++i){
            const auto& v=s.shapes[i].pos;int mx=0;
            for(const auto&p:v) {
                const int z=(p.mask&mask).count();
                f.statistic[i].push_back(z);mx=max(mx,z);
            }
            f.logarithm[i].resize(mx+1);
        }
        f.likelihood.resize(s.total+1);
        if(f.dig)f.likelihood[y]=1.;
        else{
            const double noise=sqrt(k*s.eps*(1.-s.eps));
            for(int g=0;g<=s.total;++g)
                f.likelihood[g]=max(1e-280,terminal::response(y,k*s.eps+(1.-2.*s.eps)*g,noise));
        }
        factors.push_back(move(f));++step_count;
        if(Clock::now()<end)apply_factor(factors.size()-1);
        if(factors.size()>1)
            for(int j=0;j<(s.m<=7?4:3)&&Clock::now()<end;++j)
                apply_factor(idx++%(factors.size()-1));
    }
    bool available()const{return s.m>=AHC030_EARLY_MIN_M&&Clock::now()<end&&s.operations<s.L-5;}
    Dist maskstat(const Mask& mask,double& mean,double& var,bool exact)const{
        Dist out{0,{1.}};
        mean=0;var=0;
        for(int i=0;i<s.m;++i)if(!grouped[i]){
            const auto& v=s.shapes[i].pos;
            double mu=0,sq=0;
            Vector h;
            if(exact)h.resize(s.total+1);
            int l=INT_MAX,r=-1;
            for(int j=0;j<int(v.size());++j)if(v[j].active){
                int c=(mask&v[j].mask).count();
                double p=prob[i][j];mu+=c*p;sq+=c*c*p;
                if(exact){h[c]+=p;l=min(l,c);r=max(r,c);}
            }
            mean+=mu;var+=max(0.,sq-mu*mu);
            if(exact)out=step(out,{l,Vector(h.begin()+l,h.begin()+r+1)});
        }
        for(const auto& g:local_groups){
            const auto& x=*g.c;double mu=0,sq=0;int l=INT_MAX,r=-1;
            Vector h;if(exact)h.resize(s.total+1);
            for(int i=0;i<x.count;++i){
                int c=0;for(int j=0;j<int(x.var.size());++j)c+=(mask&s.shapes[x.var[j]].pos[x.small[i][j]].mask).count();
                double w=g.prob[i];mu+=c*w;sq+=c*c*w;
                if(exact){h[c]+=w;l=min(l,c);r=max(r,c);}
            }
            mean+=mu;var+=max(0.,sq-mu*mu);
            if(exact)out=step(out,{l,Vector(h.begin()+l,h.begin()+r+1)});
        }
        return out;
    }
    double exact_info(const Dist& h,int k)const{
        double mi=0;
        const int hi=h.first+h.mass.size()-1;
        const double sg=sqrt(k*s.eps*(1.-s.eps)),a=k*s.eps,b=1.-2*s.eps;
        const int l=max(0,int(floor(a+b*h.first-7.*sg)));
        const int r=max(l,int(ceil(a+b*hi+7.*sg)));
        Vector obs(r-l+1);
        for(int u=0;u<int(h.mass.size());++u)if(h.mass[u]>1e-14){
            double z=a+b*(u+h.first),w=h.mass[u];
            for(int j=l;j<=r;++j){
                double v=terminal::response(j,z,sg);
                if(v<=1e-18)continue;
                mi+=w*v*log(v);obs[j-l]+=w*v;
            }
        }
        for(double x:obs)if(x>0.)mi-=x*log(x);
        return mi;
    }
    int fallback_dig()const{
        int c=-1;double best=-1;
        for(int j=0;j<s.L;++j)if(s.observed[j]<0&&s.lower[j]<s.upper[j]){
            double mt=0,p0=1.;
            for(int i=0;i<s.m;++i){
                double q=0;
                const auto& v=s.shapes[i].pos;
                if(s.shapes[i].cover[j]==s.shapes[i].active_count)q=1.;
                else if(s.shapes[i].cover[j]>0)
                    for(int k=0;k<int(v.size());++k)if(v[k].active&&v[k].mask[j])q+=prob[i][k];
                q=clamp(q,0.,1.);mt+=q*(1.-q);p0*=1-q;
            }
            const double val=mt*(s.lower[j]==0?1.25:.82)+.15*p0*(1.-p0);
            if(val>best)best=val,c=j;
        }
        return c;
    }
    int choose_dig(const Vector& vv,const Vector& p0){
        int cand=-1;double best=-1;
        for(int c=0;c<s.L;++c)if(s.observed[c]<0&&s.lower[c]<s.upper[c]){
            const double q=vv[c]*(s.lower[c]==0?1.25:.80)+.24*p0[c]*(1.-p0[c]);
            if(q>best)best=q,cand=c;
        }
        return cand;
    }
    bool one(int iteration,const vector<terminal::Component>& comps){
        if(!available())return false;
        for(int i=0;i<s.m;++i)distribution(i,prob[i],nullptr);
        use(comps);
        if constexpr(AHC030_ANNEAL>0){
            if(num_survey>=14&&s.operations-last_anneal>=10&&Clock::now()+chrono::milliseconds(22)<end&&wrong_guesses<2){
                last_anneal=s.operations;
                auto deadline=min(end,Clock::now()+chrono::milliseconds(AHC030_ANNEAL==1?45:85));
                auto q=assignment30::refine(s,*this,deadline,&rejected);
                if(q.support.any()){
                    ++assignment30::stats.guesses;
                    if(s.answer(terminal::cells(q.support,s.L))){solved=true;return true;}
                    rejected.insert(q.support);++wrong_guesses;++assignment30::stats.wrong;
                }
            }
        }
        Vector vv(s.L),p0(s.L,1.);
        vector<Vector> local(s.m,Vector(s.L));
        for(int i=0;i<s.m;++i){
            const auto& z=s.shapes[i].pos;auto &v=local[i];
            for(int j=0;j<int(z.size());++j)if(z[j].active){
                double w=prob[i][j];for(int c:z[j].cells)v[c]+=w;
            }
            for(int c=0;c<s.L;++c){double w=clamp(v[c],0.,1.);vv[c]+=w*(1.-w);p0[c]*=1.-w;}
        }
        const int d=choose_dig(vv,p0);
        if(d<0)return false;
        if(num_survey>=AHC030_EARLY_SURVEYS||iteration>=s.L/2||s.observed[d]>=0||step_count>=AHC030_EARLY_SURVEYS+21
            ||(factors.size()>18&&factors.size()%5==4)){
            if(step_count>=AHC030_EARLY_SURVEYS+34)return false;
            auto& z=s;
            const int x=z.dig(d);++stats.drills;add({d},x);return true;
        }
        struct Option{Mask q;double rank;int k;};
        vector<Option> options;
        unordered_set<Mask> done;
        bool dig_first=(s.operations==0&&AHC030_COMPONENT_EARLY==2)||(step_count%6==5&&AHC030_COMPONENT_EARLY==2);
        double dig=0;
        {
            Mask q;q.set(d);
            double u,v;auto h=maskstat(q,u,v,true);
            for(double x:h.mass)if(x>0.)dig-=x*log(x);
            dig+=.11*p0[d]*(1.-p0[d]);
        }
        auto addq=[&](const Mask& q,double boost){
            int k=q.count();
            if(k<2||k>=s.L||!done.insert(q).second)return;
            int repeats=0;
            for(const auto& z:surveys)if(int(z.cells.size())==k){
                bool same=true;for(int c:z.cells)same&=q[c];repeats+=same;
            }
            if(repeats>=2)return;
            double u,var;maskstat(q,u,var,false);
            double noise=k*s.eps*(1.-s.eps)/((1.-2*s.eps)*(1.-2*s.eps));
            const double x=.5*log1p(var/noise)*sqrt(k)*(1.0+boost)/(1.+.15*repeats);
            options.push_back({q,x,k});
        };
        if(!dig_first){
            for(int t=0;t<16;++t){
                Mask z;
                const double cutoff=(t%4==0?.12:t%4==1?.24:t%4==2?.44:.63);
                for(int c=0;c<s.L;++c){
                    if(s.observed[c]>=0)continue;
                    double bias=t%3==0?1.:(.60+min(.65,1.4*vv[c]));
                    if(rng.uniform()<cutoff*bias)z.set(c);
                }
                addq(z,0.);
            }
            for(int a=0;a<2;++a)for(int t=1;t<=3;++t){
                Mask z,u;
                for(int c=0;c<s.L;++c)if(s.observed[c]<0){
                    if((a?c/s.n:c%s.n)*4<t*s.n)z.set(c);else u.set(c);
                }
                addq(z,0.);addq(u,0.);
            }
            for(int r=0;r<10;++r){
                const int i=rng()%s.m;
                const auto& v=s.shapes[i].pos;
                auto draw=[&](){
                    double x=rng.uniform();
                    for(int j=0;j<int(v.size());++j)if((x-=prob[i][j])<=0.&&v[j].active)return j;
                    for(int j=0;j<int(v.size());++j)if(v[j].active)return j;
                    return -1;
                };
                int a=draw(),b=draw();
                if(a==b||a<0||b<0)continue;
                Mask q=v[a].mask&~v[b].mask;
                for(int c=0;c<s.L;++c)if(s.observed[c]>=0)q.reset(c);
                addq(q,.06);
            }
        }
        sort(options.begin(),options.end(),[](const auto&a,const auto&b){return a.rank>b.rank;});
        auto& z=s;
        double best=dig*(AHC030_COMPONENT_EARLY==2?1.05:.72);
        Mask win;
        for(int i=0;i<min(5,int(options.size()))&&Clock::now()<end;++i){
            auto &a=options[i];double mu,v;
            auto h=maskstat(a.q,mu,v,true);
            const double x=exact_info(h,a.k)*sqrt(a.k);
            if(x>best)best=x,win=a.q;
        }
        if(win.any()&&Clock::now()<end){
            vector<int> c;
            for(int i=0;i<s.L;++i)if(win[i])c.push_back(i);
            int y=z.survey(c);++num_survey;++stats.surveys;add(move(c),y);
        }else{
            int y=z.dig(d);++stats.drills;add({d},y);
        }
        return true;
    }
};
void report(){
    if constexpr(AHC030_EARLY_DIAG)cout<<"#EARLY "<<stats.surveys<<' '<<stats.drills<<' '<<stats.messages<<' '<<stats.off<<' '<<stats.complete<<' '<<assignment30::stats.tries<<' '<<assignment30::stats.guesses<<' '<<assignment30::stats.wrong<<' '<<assignment30::stats.proposals<<'\n';
}
}

#ifndef AHC030_COMPONENT_JOIN
#define AHC030_COMPONENT_JOIN 2
#endif
#ifndef AHC030_SIGNATURE_NODES
#define AHC030_SIGNATURE_NODES 16000
#endif
#ifndef AHC030_SIGNATURE_MS
#define AHC030_SIGNATURE_MS 5
#endif
#ifndef AHC030_JOIN_PREFER
#define AHC030_JOIN_PREFER 1
#endif
#ifndef AHC030_JOIN_CACHE
#define AHC030_JOIN_CACHE 0
#endif
#ifndef AHC030_JOIN_GLOBAL_START
#define AHC030_JOIN_GLOBAL_START 1920
#endif
#ifndef AHC030_SIGNATURE_MIN_M
#define AHC030_SIGNATURE_MIN_M 4
#endif
namespace signatures30{
using terminal::Assignment;
using terminal::Component;
using terminal::Constraint;
struct Sig{
    vector<int> sites,ones;
    Mask maybe,always;
};
struct Row{array<uint16_t,20> group{};double mass=1.;};
struct Bucket{vector<Row> r;double mass=0.;Mask maybe,always;};
using Banks=unordered_map<string,Bucket>;
struct Exact{
    vector<int> vars;
    vector<vector<Sig>> atoms;
    vector<vector<double>> mass;
    Banks lhs,rhs;
    vector<pair<const Bucket*,const Bucket*>> couples;
    Mask possible,certain;
    double count=0.;
    long long nodes=0;
    bool complete=false;
};
struct Stats{int asked=0,complete=0,shortfall=0,global=0,removed=0,exact=0,fast_proof=0,weighted=0,hit=0,failhit=0;long long nodes=0,products=0;};
Stats met;
Exact meet(const Solver&s,const Component& comp,Clock::time_point stop,int bound=AHC030_SIGNATURE_NODES){
    Exact q;const int m=comp.var.size(),d=comp.cons.size();
    q.vars=comp.var;
    q.atoms.resize(m);q.mass.resize(m);
    if(m==1&&!d){
        const auto& z=s.shapes[q.vars[0]];
        Sig a;
        for(int c=0;c<s.L;++c){a.maybe[c]=z.cover[c]>0;a.always[c]=z.cover[c]==z.active_count;}
        for(int j=0;j<int(z.pos.size());++j)if(z.pos[j].active)a.sites.push_back(j);
        q.possible=a.maybe;q.certain=a.always;q.count=a.sites.size();
        q.atoms[0].push_back(move(a));q.mass[0]={q.count};
        auto& l=q.lhs[""];auto& r=q.rhs[""];
        Row o;o.group.fill(UINT16_MAX);r.r.push_back(o);r.mass=1.;
        o.group[0]=0;o.mass=q.count;l.r.push_back(o);l.mass=q.count;
        q.couples.emplace_back(&l,&r);q.complete=true;
        return q;
    }
    vector<vector<uint8_t>> lo(m,vector<uint8_t>(d,1)),hi(m,vector<uint8_t>(d));
    vector<int> target;
    for(const auto& c:comp.cons)target.push_back(c.remaining);
    for(int i=0;i<m;++i){
        if(Clock::now()>=stop)return q;
        const int f=q.vars[i];const auto& v=s.shapes[f];
        unordered_map<string,int> keys;
        for(int j=0;j<int(v.pos.size());++j)if(v.pos[j].active){
            const auto&p=v.pos[j];
            string x(d,'\0');
            for(int k=0;k<d;++k)if((comp.cons[k].variables>>f)&1)x[k]=p.mask[comp.cons[k].cell];
            auto iter=keys.find(x);
            if(iter==keys.end()){
                const int at=q.atoms[i].size();
                Sig v;
                for(int k=0;k<d;++k){lo[i][k]&=x[k];hi[i][k]|=x[k];if(x[k])v.ones.push_back(k);}
                v.sites.push_back(j);v.maybe=p.mask;v.always=p.mask;
                q.atoms[i].push_back(move(v));keys.emplace(move(x),at);
            }else{
                auto& a=q.atoms[i][iter->second];a.maybe|=p.mask;a.always&=p.mask;a.sites.push_back(j);
            }
        }
        assert(!q.atoms[i].empty());q.mass[i].resize(q.atoms[i].size());
    }
    vector<int> order(m);iota(order.begin(),order.end(),0);
    stable_sort(order.begin(),order.end(),[&](int i,int j){return q.atoms[i].size()>q.atoms[j].size();});
    vector<int> h[2];double cost[2]{};
    for(int i:order){int g=(cost[1]<cost[0]);h[g].push_back(i);cost[g]+=log(q.atoms[i].size()+.5);}
    auto range=[&](const vector<int>&g,const vector<int>&other){
        vector<vector<int>> a(g.size()+1,vector<int>(d)),b=a;
        for(int v:other)for(int i=0;i<d;++i)a.back()[i]+=lo[v][i],b.back()[i]+=hi[v][i];
        for(int k=int(g.size())-1;k>=0;--k)for(int i=0;i<d;++i)
            a[k][i]=a[k+1][i]+lo[g[k]][i],b[k][i]=b[k+1][i]+hi[g[k]][i];
        return pair{move(a),move(b)};
    };
    bool abort=false;
    auto generate=[&](int side,Banks& bank){
        auto [lb,ub]=range(h[side],h[1-side]);const int n=h[side].size();
        Row row;string volume(d,char(0));
        auto search=[&](auto&& self,int i,double w,Mask maybe,Mask sure)->void{
            if(++q.nodes>bound||((q.nodes&255)==0&&Clock::now()>=stop)){abort=true;return;}
            for(int j=0;j<d;++j)if(int(volume[j])+lb[i][j]>target[j]||int(volume[j])+ub[i][j]<target[j])return;
            if(i==n){
                row.mass=w;
                auto &z=bank[volume];
                if(z.r.empty())z.always=sure;
                else z.always&=sure;
                z.maybe|=maybe;z.mass+=w;z.r.push_back(row);return;
            }
            int f=h[side][i];
            for(int j=0;j<int(q.atoms[f].size());++j){
                const auto& a=q.atoms[f][j];
                for(int c:a.ones)++volume[c];
                row.group[f]=j;
                self(self,i+1,w*a.sites.size(),maybe|a.maybe,sure|a.always);
                for(int c:a.ones)--volume[c];
                if(abort)return;
            }
        };
        search(search,0,1.,{},{});
    };
    generate(0,q.lhs);
    if(abort)return q;
    generate(1,q.rhs);
    if(abort)return q;
    q.certain.set();q.count=0.;
    for(const auto& [x,a]:q.lhs){
        if(Clock::now()>=stop)return q;
        string y(d,'\0');
        for(int j=0;j<d;++j)y[j]=target[j]-int(x[j]);
        const auto b=q.rhs.find(y);
        if(b==q.rhs.end())continue;
        const Bucket& z=b->second;
        q.certain&=a.always|z.always;q.possible|=a.maybe|z.maybe;
        q.count+=a.mass*z.mass;
        q.couples.emplace_back(&a,&z);
        for(const auto& r:a.r)for(int j:h[0])q.mass[j][r.group[j]]+=r.mass*z.mass;
        for(const auto& r:z.r)for(int j:h[1])q.mass[j][r.group[j]]+=r.mass*a.mass;
    }
    assert(q.count>0.);
    // Record which half owns each group index without a sentinel collision.
    for(auto& [_,b]:q.lhs)for(auto& r:b.r)for(int j:h[1])r.group[j]=UINT16_MAX;
    for(auto& [_,b]:q.rhs)for(auto& r:b.r)for(int j:h[0])r.group[j]=UINT16_MAX;
    q.complete=true;
    return q;
}
string cache_key(const Solver& s,const Component& c){
    string q;
    auto add=[&](unsigned x,int n){for(int j=0;j<n;++j)q.push_back(char(x>>(8*j)));};
    add(c.var.size(),1);
    for(int f:c.var){add(f,1);add(s.shapes[f].active_count,2);}
    add(c.cons.size(),2);
    for(const auto& z:c.cons){add(z.cell,2);add(z.remaining,1);add(z.variables,3);}
    return q;
}
struct Memo{
    unordered_map<string,shared_ptr<const Exact>> table;
    shared_ptr<const Exact> get(const Solver&s,const Component& c,Clock::time_point stop,int nodes=AHC030_SIGNATURE_NODES){
        if(!AHC030_JOIN_CACHE||c.var.size()<=1)return make_shared<Exact>(meet(s,c,stop,nodes));
        // Domains only shrink. A field's active count is an exact version
        // number along one game; a count match implies the same active set.
        auto key=cache_key(s,c);
        auto p=table.find(key);
        if(p!=table.end()){
            if(p->second->complete)++met.hit;else ++met.failhit;
            return p->second;
        }
        auto ans=make_shared<Exact>(meet(s,c,stop,nodes));
        if(ans->complete||ans->nodes>nodes){
            if(table.size()>=44)table.clear();
            table.emplace(move(key),ans);
        }
        return ans;
    }
};
template<class F> bool placements(const Exact& t,F&& f,Clock::time_point stop){
    if(!t.complete)return false;
    Assignment a{};
    int steps=0;
    const int m=t.vars.size();
    for(auto [x,y]:t.couples)for(const auto &l:x->r)for(const auto &r:y->r){
        auto dfs=[&](auto&& self,int at)->bool{
            if((++steps&1023)==0&&Clock::now()>=stop)return false;
            if(at==m)return f(a);
            const int j=l.group[at]!=UINT16_MAX?l.group[at]:r.group[at];
            for(int v:t.atoms[at][j].sites){a[at]=v;if(!self(self,at+1))return false;}
            return true;
        };
        if(!dfs(dfs,0))return false;
    }
    return true;
}
void hydrate(Solver& s,Component& c,const Exact& q,terminal::Work& w,Clock::time_point stop,bool eliminate){
    if(!q.complete)return;
    c.var=q.vars;c.count=min(q.count,2.e9);c.possible=q.possible;c.certain=q.certain;c.complete=true;c.small.clear();
    if(q.count<=terminal::K){
        const bool ok=placements(q,[&](const Assignment& a){c.small.push_back(a);return true;},stop);
        if(!ok){c.small.clear();c.count=terminal::K+1;}
    }
    if(eliminate)for(int i=0;i<int(q.vars.size());++i){
        const int f=q.vars[i];auto& a=s.shapes[f];
        for(int j=0;j<int(q.atoms[i].size());++j)if(q.mass[i][j]==0.)
            for(int v:q.atoms[i][j].sites)if(a.pos[v].active){
                a.pos[v].active=false;--a.active_count;++w.eliminated;++met.removed;
                for(int j:a.pos[v].cells)--a.cover[j];
            }
        assert(a.active_count>0);
    }
}
using Weight=vector<vector<double>>;
void probabilities(const Solver& s,const Exact& q,Weight& prob){
    if(!q.complete)return;
    for(int i=0;i<int(q.vars.size());++i){
        const int f=q.vars[i];
        prob[f].assign(s.shapes[f].pos.size(),0.);
        for(int j=0;j<int(q.atoms[i].size());++j){
            double z=q.mass[i][j]/(q.count*q.atoms[i][j].sites.size());
            for(int v:q.atoms[i][j].sites)prob[f][v]=z;
        }
    }
}
int next(const Solver& s,const Weight& prob,const Mask& must,const Mask& may){
    double score[Limit]{},p0[Limit];fill_n(p0,s.L,1.);
    for(int i=0;i<s.m;++i){
        const auto& p=s.shapes[i];
        double a[Limit]{};
        for(int j=0;j<int(p.pos.size());++j)if(p.pos[j].active){
            double w=prob[i].empty()?1./p.active_count:prob[i][j];
            for(int c:p.pos[j].cells)a[c]+=w;
        }
        for(int c=0;c<s.L;++c){double x=clamp(a[c],0.,1.);score[c]+=x*(1.-x);p0[c]*=(1.-x);}
    }
    double value=-1.;int q=-1;
    for(int c=0;c<s.L;++c)if(s.observed[c]<0&&s.lower[c]!=s.upper[c]){
        double w=score[c]*(must[c]?.85:(may[c]?1.25:.70));
        if(AHC030_JOIN_PREFER==2)w+=.55*p0[c]*(1.-p0[c]);
        if(w>value)value=w,q=c;
    }
    return q;
}
posterior30::Belief expand(const Solver&s,const vector<shared_ptr<const Exact>>&z,int cap,Clock::time_point stop){
    posterior30::Belief out;out.L=s.L;
    double tot=1.;
    for(auto& x:z){
        if(!x||!x->complete)return {};
        tot*=x->count;if(tot>cap)return {};
    }
    if(tot<=1)return {};
    vector<vector<Assignment>> r(z.size());
    for(int i=0;i<int(z.size());++i){
        if(!placements(*z[i],[&](const Assignment& x){r[i].push_back(x);return true;},stop))return {};
    }
    out.w.reserve(int(tot));
    posterior30::Hidden w;
    int work=0;
    auto rec=[&](auto&& self,int i,Mask support)->bool{
        if((++work&255)==0&&Clock::now()>=stop)return false;
        if(i==int(z.size())){
            w.w.support=support;out.w.push_back(w);return true;
        }
        const auto& comp=*z[i];
        for(const auto& a:r[i]){
            Mask p=support;
            for(int j=0;j<int(comp.vars.size());++j){
                int k=comp.vars[j];w.at[k]=a[j];const auto& v=s.shapes[k].pos[a[j]];
                p|=v.mask;for(int c:v.cells)++w.w.counts[c];
            }
            if(!self(self,i+1,p))return false;
            for(int j=0;j<int(comp.vars.size());++j){
                int k=comp.vars[j];for(int c:s.shapes[k].pos[a[j]].cells)--w.w.counts[c];
            }
        }
        return true;
    };
    if(!rec(rec,0,{}))return {};
    assert(out.w.size()==size_t(tot));
    out.finish();return out;
}
void print(){if constexpr(AHC030_EARLY_DIAG)cout<<"#JOIN "<<met.asked<<' '<<met.complete<<' '<<met.shortfall<<' '<<met.global<<' '
    <<met.removed<<' '<<met.exact<<' '<<met.weighted<<' '<<met.nodes<<' '<<met.products<<' '<<met.hit<<' '<<met.failhit<<'\n';}
}

namespace factor30 {
using Mask=terminal::Mask;
struct Value { double count=0.; Mask possible{},certain{}; };
static Value unity(){ return {1.,{}, {}}; }
static void plus(Value& a,const Value& b){
    if(!b.count)return;
    if(!a.count){a=b;return;}
    a.count+=b.count;a.possible|=b.possible;a.certain&=b.certain;
}
static Value times(const Value& a,const Value& b) {
    if(!a.count||!b.count)return {};
    return {a.count*b.count,a.possible|b.possible,a.certain|b.certain};
}
struct Atom {
    Mask key;
    vector<int> site;
    Value v;
};
struct Vertex {
    int field=-1;
    vector<Atom> atoms;
    vector<int> adj;
};
struct Constraint {
    int cell=-1,target=0;
    vector<int> adj;
};
struct Edge { int v,c; };
struct Graph {
    vector<Vertex> v;
    vector<Constraint> c;
    vector<Edge> e;
    int variables()const{return v.size();}
    int nodes()const{return v.size()+c.size();}
    int endpoint(int edge,bool factor)const {return factor?variables()+e[edge].c:e[edge].v;}
    const vector<int>& adj(int node)const{return node<variables()?v[node].adj:c[node-variables()].adj;}
    int other(int node,int edge)const{return endpoint(edge,node<variables());}
    void join(int a,int b) {
        const int j=e.size();
        v[a].adj.push_back(j);c[b].adj.push_back(j);e.push_back({a,b});
    }
};
static Graph make(const Solver& s,const terminal::Component& x) {
    Graph g;g.v.resize(x.var.size());g.c.resize(x.cons.size());
    for(int j=0;j<int(g.c.size());++j){
        g.c[j].cell=x.cons[j].cell;g.c[j].target=x.cons[j].remaining;
    }
    for(int i=0;i<int(g.v.size());++i){
        auto& f=g.v[i];f.field=x.var[i];
        Mask over;
        for(int j=0;j<int(g.c.size());++j)if((x.cons[j].variables>>f.field)&1){
            g.join(i,j);over.set(j);
        }
        unordered_map<Mask,int> keys;
        const auto& z=s.shapes[f.field];
        for(int l=0;l<int(z.pos.size());++l)if(z.pos[l].active){
            Mask k;
            for(int ei:f.adj)if(z.pos[l].mask[g.c[g.e[ei].c].cell])k.set(g.e[ei].c);
            const auto [at,added]=keys.try_emplace(k,f.atoms.size());
            if(added)f.atoms.push_back({k,{l},{1.,z.pos[l].mask,z.pos[l].mask}});
            else {auto& a=f.atoms[at->second];a.site.push_back(l);plus(a.v,{1.,z.pos[l].mask,z.pos[l].mask});}
        }
        assert(!f.atoms.empty());
    }
    return g;
}
struct Core {
    unsigned vars=0;
    int factors=0,edges=0,nodes=0,cycles=0;
};
static Core core(const Graph& g,unsigned gone) {
    const int m=g.variables(),n=g.nodes();
    vector<int> degree(n),queue;
    for(auto [v,c]:g.e)if(!(gone>>v&1)){
        ++degree[v];++degree[m+c];
    }
    for(int i=0;i<n;++i)if(degree[i]<=1)queue.push_back(i);
    for(size_t i=0;i<queue.size();++i){
        const int u=queue[i];if(degree[u]==0)continue;
        degree[u]=0;
        for(int e:g.adj(u)){
            const int v=g.other(u,e);
            if(degree[v]>0&&--degree[v]==1)queue.push_back(v);
        }
    }
    Core out;int components=0;
    vector<char> seen(n);
    for(int i=0;i<n;++i)if(degree[i]){
        ++out.nodes;out.edges+=degree[i];
        if(i<m)out.vars|=1u<<i;else ++out.factors;
        if(seen[i])continue;
        ++components;queue.clear();queue.push_back(i);seen[i]=true;
        for(size_t k=0;k<queue.size();++k)for(int e:g.adj(queue[k])){
            const int j=g.other(queue[k],e);
            if(degree[j]&&!seen[j])seen[j]=true,queue.push_back(j);
        }
    }
    out.edges/=2;out.cycles=out.edges-out.nodes+components;
    assert(out.cycles>=0&&((out.cycles==0)==(out.vars==0)));
    return out;
}
struct Metrics {
    Core init,remaining;
    uint64_t cutProduct=1,work=0,tree_evaluations=0,branches=0,inconsistent=0,cache_hits=0;
    int cutFields=0,forestFields=0,roots=0,peeledFields=0,peeledFactors=0;
    int reason=0;
};
struct Limits {
    uint64_t cut=512,work=500000;Clock::time_point until=Clock::time_point::max();
};
struct Work {
    Metrics u;
    Limits lim;
    bool alive=true;
    explicit Work(Limits l):lim(l){}
    bool tick(uint64_t k=1){
        u.work+=k;
        if(u.work>lim.work||((u.work&63)<k&&Clock::now()>=lim.until))alive=false;
        return alive;
    }
};
struct Plan {
    unsigned removed=0;
    vector<int> cut;
    vector<vector<int>> adj;
    vector<int> parent,which,order,roots;
    bool ok=false;
};
static Plan plan(const Graph& g,Work& t,bool allow_cut=true) {
    Plan out;const int m=g.variables(),n=g.nodes();
    t.u.init=t.u.remaining=core(g,0);
    t.u.peeledFields=m-popcount(t.u.init.vars);
    t.u.peeledFactors=int(g.c.size())-t.u.init.factors;
    while(t.u.remaining.vars){
        if(!allow_cut){t.u.reason=2;return out;}
        const int old=t.u.remaining.cycles;
        int at=-1;double val=-1.;
        Core picked;
        for(unsigned q=t.u.remaining.vars;q;q&=q-1){
            const int i=countr_zero(q),d=g.v[i].atoms.size();
            const auto nodes=core(g,out.removed|(1u<<i));
            if(!t.tick(g.nodes()+g.e.size())){t.u.reason=1;return out;}
            const double score=(old-nodes.cycles)/(.3+log(double(d)+1.));
            if(score>val){at=i;val=score;picked=nodes;}
        }
        assert(at>=0&&picked.cycles<old);
        const auto ds=g.v[at].atoms.size();
        if(t.u.cutProduct>t.lim.cut/ds){t.u.reason=2;return out;}
        t.u.cutProduct*=ds;++t.u.cutFields;
        out.cut.push_back(at);out.removed|=1u<<at;
        t.u.remaining=picked;
    }
    out.adj.resize(n);out.parent.assign(n,-2);out.which.assign(n,-1);
    for(int j=0;j<int(g.e.size());++j){
        const auto [a,b]=g.e[j];
        if(!(out.removed>>a&1)){out.adj[a].push_back(j);out.adj[m+b].push_back(j);}
    }
    for(int i=0;i<m;++i)if(!(out.removed>>i&1)&&out.parent[i]==-2){
        const int tag=out.roots.size();
        out.roots.push_back(i);out.parent[i]=-1;out.which[i]=tag;
        const int begin=out.order.size();out.order.push_back(i);
        for(size_t k=begin;k<out.order.size();++k){
            const int x=out.order[k];
            for(int ei:out.adj[x])if(ei!=out.parent[x]){
                const int y=g.other(x,ei);
                assert(out.parent[y]==-2);
                out.parent[y]=ei;out.which[y]=tag;out.order.push_back(y);
            }
        }
    }
    t.u.roots=out.roots.size();t.u.forestFields=m-out.cut.size();
    out.ok=true;return out;
}
struct Forest {
    Value sum;
    vector<vector<double>> mass;
};
using Message=array<Value,2>;
using Scalar=array<double,2>;
static Forest forest(const Graph& g,const Plan& p,const vector<int>& target,Work& w) {
    const int m=g.variables();
    ++w.u.tree_evaluations;
    for(int f=0;f<int(g.c.size());++f)if(target[f]<0||target[f]>int(p.adj[m+f].size())){
        ++w.u.inconsistent;return {};
    }
    vector<Message> up(g.e.size());
    vector<array<Scalar,2>> scalar(g.e.size());
    vector<Value> root(p.roots.size());
    const auto var_to=[&](int v,int excluded){
        Message r;
        for(const auto& a:g.v[v].atoms){
            Value z=a.v;
            for(int ei:p.adj[v])if(ei!=excluded){
                z=times(z,up[ei][a.key[g.e[ei].c]]);
                if(!z.count)break;
            }
            plus(r[excluded<0?0:int(a.key[g.e[excluded].c])],z);
            if(!w.tick(p.adj[v].size()+1))return Message{};
        }
        return r;
    };
    const auto fac_to=[&](int f,int excluded){
        array<Value,21> dp{},nxt{};
        const int cap=target[f];
        dp[0]=unity();
        int used=0;
        for(int ei:p.adj[m+f])if(ei!=excluded){
            ++used;
            for(int j=0;j<=min(used,cap);++j){
                nxt[j]=times(dp[j],up[ei][0]);
                if(j>0)plus(nxt[j],times(dp[j-1],up[ei][1]));
            }
            swap(dp,nxt);
            if(!w.tick(min(used,cap)+1))return Message{};
        }
        Message r;
        r[0]=dp[cap];if(cap>0)r[1]=dp[cap-1];
        return r;
    };
    for(int k=int(p.order.size());k--;){
        const int i=p.order[k],edge=p.parent[i];
        if(i<m){
            auto r=var_to(i,edge);
            if(edge<0){root[p.which[i]]=r[0];if(!r[0].count)return {};}
            else {up[edge]=r;scalar[edge][0]={r[0].count,r[1].count};}
        }else{
            auto r=fac_to(i-m,edge);
            up[edge]=r;scalar[edge][1]={r[0].count,r[1].count};
        }
        if(!w.alive)return {};
    }
    Forest out;
    out.sum=unity();
    for(const auto& r:root)out.sum=times(out.sum,r);
    out.mass.resize(m);
    for(int i:p.order){
        if(i<m){
            const auto& z=g.v[i];
            const int d=p.adj[i].size();
            out.mass[i].resize(z.atoms.size());
            array<Scalar,420> to{};
            array<double,421> pref{},suf{};
            for(int a=0;a<int(z.atoms.size());++a){
                const auto& x=z.atoms[a];
                pref[0]=x.v.count;suf[d]=1.;
                for(int j=0;j<d;++j){const int ei=p.adj[i][j];pref[j+1]=pref[j]*scalar[ei][1][x.key[g.e[ei].c]];}
                for(int j=d;j--;){const int ei=p.adj[i][j];suf[j]=suf[j+1]*scalar[ei][1][x.key[g.e[ei].c]];}
                out.mass[i][a]=pref[d]*(out.sum.count/root[p.which[i]].count);
                for(int j=0;j<d;++j){
                    const int ei=p.adj[i][j];
                    if(ei!=p.parent[i])to[j][x.key[g.e[ei].c]]+=pref[j]*suf[j+1];
                }
                if(!w.tick(3*d+1))return {};
            }
            for(int j=0;j<d;++j)if(p.adj[i][j]!=p.parent[i])scalar[p.adj[i][j]][0]=to[j];
        }else{
            const int f=i-m,cap=target[f],d=p.adj[i].size();
            array<array<double,21>,21> left{},right{};
            left[0][0]=1.;right[d][0]=1.;
            for(int j=0;j<d;++j){
                auto z=scalar[p.adj[i][j]][0];
                for(int k=0;k<=min(cap,j+1);++k)left[j+1][k]=left[j][k]*z[0]+(k?left[j][k-1]*z[1]:0.);
            }
            for(int j=d;j--;){
                auto z=scalar[p.adj[i][j]][0];
                for(int k=0;k<=min(cap,d-j);++k)right[j][k]=right[j+1][k]*z[0]+(k?right[j+1][k-1]*z[1]:0.);
            }
            for(int j=0;j<d;++j)if(p.adj[i][j]!=p.parent[i]){
                Scalar z{};
                for(int k=0;k<=cap;++k){
                    z[0]+=left[j][k]*right[j+1][cap-k];
                    if(cap>k)z[1]+=left[j][k]*right[j+1][cap-k-1];
                }
                scalar[p.adj[i][j]][1]=z;
            }
            if(!w.tick(3*d*(cap+1)))return {};
        }
    }
    return out;
}
struct Answer {
    Value sum;
    vector<vector<double>> mass;
    Metrics w;
    bool complete=false;
};
static Answer solve(const Graph& g,Limits limits,bool allow_cut=true,bool reuse=true) {
    Work w(limits);
    auto pl=plan(g,w,allow_cut);
    Answer out;
    if(!pl.ok){out.w=w.u;return out;}
    const int m=g.variables(),nf=g.c.size();
    vector<int> target(nf),chosen(m,-1),future(nf);
    for(int f=0;f<nf;++f)target[f]=g.c[f].target;
    for(const auto& e:g.e)future[e.c]+=pl.removed>>e.v&1;
    out.mass.resize(m);
    for(int i=0;i<m;++i)out.mass[i].resize(g.v[i].atoms.size());
    unordered_map<string,Forest> memo;
    auto accept=[&](const Value& own, const Forest& t) {
        if(!t.sum.count)return;
        const auto z=times(own,t.sum);
        plus(out.sum,z);
        for(int i=0;i<m;++i)if(chosen[i]>=0)out.mass[i][chosen[i]]+=z.count;
        else for(int a=0;a<int(t.mass[i].size());++a)
            out.mass[i][a]+=own.count*t.mass[i][a];
    };
    auto dfs=[&](auto&& self,int k,const Value& own)->void {
        if(!w.tick())return;
        if(k==int(pl.cut.size())){
            ++w.u.branches;
            if(!reuse){auto x=forest(g,pl,target,w);if(w.alive)accept(own,x);return;}
            string key;key.reserve(target.size());
            for(int x:target)key.push_back(char(x));
            auto it=memo.find(key);
            if(it!=memo.end()){++w.u.cache_hits;accept(own,it->second);}
            else {
                auto x=forest(g,pl,target,w);
                if(!w.alive)return;
                accept(own,x);
                if(memo.size()<128)memo.emplace(move(key),move(x));
            }
            return;
        }
        const int i=pl.cut[k];
        for(int e:g.v[i].adj)--future[g.e[e].c];
        for(int a=0;a<int(g.v[i].atoms.size())&&w.alive;++a){
            const auto& x=g.v[i].atoms[a];chosen[i]=a;
            bool plausible=true;
            for(int e:g.v[i].adj){
                const int f=g.e[e].c;
                target[f]-=x.key[f];
                plausible&=target[f]>=0&&target[f]<=future[f]+int(pl.adj[m+f].size());
            }
            if(plausible)self(self,k+1,times(own,x.v));
            else {++w.u.inconsistent;w.tick(g.v[i].adj.size()+1);}
            for(int e:g.v[i].adj)target[g.e[e].c]+=x.key[g.e[e].c];
        }
        chosen[i]=-1;
        for(int e:g.v[i].adj)++future[g.e[e].c];
    };
    dfs(dfs,0,unity());
    if(!w.alive){
        w.u.reason=1;out={};
    } else out.complete=true;
    out.w=w.u;return out;
}
} // namespace factor30

namespace dense30 {
using factor30::Graph;
using factor30::Mask;
using factor30::Limits;
struct Profile {
    int volume=1,dims=0,reason=0,max_live=0;
    uint64_t work=0,proposals=0,edges=0;
    size_t layers=0;
};
struct Answer {
    double count=0.;
    Mask possible,certain;
    vector<vector<double>> mass;
    Profile work;
    bool complete=false,exact_certain=false;
};
struct Budget {
    Profile state;
    Limits limit;
    bool go=true;
    bool step(unsigned k=1){
        state.work+=k;
        if(state.work>limit.work||((state.work&63)<k&&Clock::now()>=limit.until))go=false;
        return go;
    }
};
template<bool ExactCertain=false> static Answer solve(const Graph& g,Limits l) {
    const int m=g.variables(),n=g.c.size();
    Budget b{{},l,true};
    auto abort=[&](int cause){
        Answer a;a.work=b.state;a.work.reason=cause;
        return a;
    };
    vector<int> width(n,0),id(n,-1),mult;
    vector<char> invert(n);
    __uint128_t pad=0,guard=0;
    for(int j=0;j<n;++j){
        const auto& f=g.c[j];
        const int d=f.adj.size();
        if(f.target<0||f.target>d){
            Answer a;a.complete=true;a.exact_certain=true;a.mass.resize(m);
            for(int i=0;i<m;++i)a.mass[i].resize(g.v[i].atoms.size());
            return a;
        }
        invert[j]=f.target*2>d;
        const int c=invert[j]?d-f.target:f.target;
        if(!c)continue;
        if(b.state.dims>=18||b.state.volume>int(l.cut)/(c+1))return abort(2);
        const int k=b.state.dims++;
        id[j]=k;width[j]=c;
        mult.push_back(b.state.volume);b.state.volume*=c+1;
        guard|=__uint128_t(64)<<(7*k);pad|=__uint128_t(63-c)<<(7*k);
    }
    const int D=b.state.volume,goal=D-1;
    struct Move{int atom,delta;double count;__uint128_t v;};
    vector<vector<Move>> moves(m);
    vector<vector<int>> state_digit(n);
    vector<__uint128_t> digits(D);
    for(int j=0;j<n;++j)if(id[j]>=0){
        if(!b.step(D/4+1))return abort(1);
        const int index=id[j],c=width[j],f=mult[index];
        state_digit[j].resize(D);
        for(int q=0;q<D;++q){
            const int d=(q/f)%(c+1);state_digit[j][q]=d;
            digits[q]|=__uint128_t(d)<<(7*index);
        }
    }
    for(int i=0;i<m;++i){
        for(int j=0;j<int(g.v[i].atoms.size());++j){
            const auto& a=g.v[i].atoms[j];
            Move z{j,0,a.v.count,0};bool ok=true;
            for(int ei:g.v[i].adj){
                const int k=g.e[ei].c;
                if(int(a.key[k])==invert[k])continue;
                if(id[k]<0){ok=false;break;}
                z.delta+=mult[id[k]];
                z.v|=__uint128_t(1)<<(7*id[k]);
            }
            if(ok)moves[i].push_back(z);
            if(!b.step(g.v[i].adj.size()+1))return abort(1);
        }
    }
    vector<int> order(m);iota(order.begin(),order.end(),0);
    sort(order.begin(),order.end(),[&](int i,int j){
        return pair{moves[i].size(),i}<pair{moves[j].size(),j};
    });
    // Bounds of future per-variable contributions. Values are independent
    // interval bounds, not pruning by probability.
    vector<vector<char>> eligible(m+1,vector<char>(D,1));
    vector<int> lower(n),upper(n);
    for(int at=m;at>=0;--at){
        if(at<m){
            const int f=order[at];const auto& v=moves[f];
            if(v.empty())fill(eligible[at].begin(),eligible[at].end(),0);
            for(int e:g.v[f].adj){
                const int k=g.e[e].c;
                if(id[k]<0)continue;
                int lo=1,hi=0;
                for(const auto& z:v){const int x=(z.v>>(7*id[k]))&1;lo=min(lo,x);hi=max(hi,x);}
                lower[k]+=lo;upper[k]+=hi;
            }
        }
        for(int k=0;k<n;++k)if(id[k]>=0){
            const int a=width[k]-upper[k],z=width[k]-lower[k];
            if(a<=0&&z>=width[k])continue;
            if(!b.step(D/4+1))return abort(1);
            for(int q=0;q<D;++q)if(state_digit[k][q]<a||state_digit[k][q]>z)eligible[at][q]=0;
        }
        if(!b.step(b.state.dims+1))return abort(1);
    }
    vector<vector<double>> forward(m+1,vector<double>(D));
    vector<vector<int>> states(m+1);
    vector<Mask> poss,sure,nextPoss,nextSure;
    if constexpr(ExactCertain)poss.resize(D),sure.resize(D),nextPoss.resize(D),nextSure.resize(D);
    if(eligible[0][0])forward[0][0]=1.,states[0].push_back(0);
    for(int i=0;i<m;++i){
        const int f=order[i];
        auto& F=forward[i+1];auto& S=states[i+1];
        const auto& options=moves[f];
        b.state.proposals+=states[i].size()*options.size();
        for(int u:states[i]){
            const double p=forward[i][u];const auto h=digits[u]+pad;
            if(!b.step(options.size()+1))return abort(1);
            for(const auto& x:options)if(!((h+x.v)&guard)){
                const int v=u+x.delta;
                if(!eligible[i+1][v])continue;
                ++b.state.edges;
                if constexpr(ExactCertain) {
                    const auto& a=g.v[f].atoms[x.atom].v;
                    const Mask P=poss[u]|a.possible,A=sure[u]|a.certain;
                    if(!F[v])nextPoss[v]=P,nextSure[v]=A;
                    else nextPoss[v]|=P,nextSure[v]&=A;
                }
                if(!F[v])S.push_back(v);
                F[v]+=p*x.count;
            }
        }
        b.state.layers+=S.size();b.state.max_live=max(b.state.max_live,int(S.size()));
        if constexpr(ExactCertain){poss.swap(nextPoss);sure.swap(nextSure);}
    }
    Answer a;
    a.mass.resize(m);
    for(int j=0;j<m;++j)a.mass[j].resize(g.v[j].atoms.size());
    a.count=forward[m][goal];
    a.complete=true;a.exact_certain=ExactCertain;
    if(!a.count){a.work=b.state;return a;}
    vector<double> future(D),old(D);
    future[goal]=1.;
    for(int i=m;i--;){
        const int f=order[i];
        const auto& options=moves[f];
        fill(old.begin(),old.end(),0.);
        for(int u:states[i]){
            const double p=forward[i][u];const auto h=digits[u]+pad;
            if(!b.step(options.size()+1))return abort(1);
            for(const auto& z:options)if(!((h+z.v)&guard)){
                const double v=future[u+z.delta];
                if(v){
                    const double c=v*z.count;
                    old[u]+=c;a.mass[f][z.atom]+=p*c;
                }
            }
        }
        future.swap(old);
    }
    if constexpr(ExactCertain){a.possible=poss[goal];a.certain=sure[goal];}
    else {
        // Exact existential support from viable atoms. For universal support,
        // a cell forced by one field is a safe lower bound. Correlated
        // multi-field certainty is deliberately not asserted here.
        for(int i=0;i<m;++i){
            Mask sure;sure.set();bool any=false;
            for(int j=0;j<int(g.v[i].atoms.size());++j)if(a.mass[i][j]>0){
                const auto& z=g.v[i].atoms[j].v;
                a.possible|=z.possible;sure&=z.certain;any=true;
            }
            assert(any);a.certain|=sure;
        }
    }
    a.work=b.state;
    return a;
}
}

namespace dense_live30 {
struct Stats{
    int attempts=0,fit=0,timeout=0,shape_reject=0,next=0,changed=0,extra=0;
    chrono::microseconds elapsed{};
};
Stats u;
bool gate(const terminal::Component& c) {
    if(c.var.size()<7||c.cons.size()<2||c.cons.size()>16)return false;
    uint32_t dim=1;
    for(auto a:c.cons){
        const int z=min(a.remaining,popcount(a.variables)-a.remaining)+1;
        if(z<1||dim>4096u/z)return false;
        dim*=z;
    }
    return true;
}
Clock::time_point quota(Clock::time_point end) {
    const auto left=chrono::milliseconds(64)-u.elapsed;
    return min(end,Clock::now()+min(left,chrono::microseconds(3200)));
}
void charge(Clock::time_point begin){
    u.elapsed+=chrono::duration_cast<chrono::microseconds>(Clock::now()-begin);
}
bool give(const Solver& s,const terminal::Component& c,signatures30::Weight& w,Clock::time_point hard) {
    if(!gate(c)){++u.shape_reject;return false;}
    const auto begin=Clock::now(),stop=quota(hard);
    if(begin>=stop)return false;
    ++u.attempts;
    const auto g=factor30::make(s,c);
    const auto a=dense30::solve(g,{4096,180000,stop});
    charge(begin);
    if(!a.complete||!a.count||Clock::now()>=hard){++u.timeout;return false;}
    ++u.fit;
    for(int i=0;i<int(g.v.size());++i){
        const auto& v=g.v[i];auto& prob=w[v.field];prob.assign(s.shapes[v.field].pos.size(),0.);
        for(int j=0;j<int(v.atoms.size());++j){
            const double r=a.mass[i][j]/(a.count*v.atoms[j].site.size());
            for(int k:v.atoms[j].site)prob[k]=r;
        }
    }
    return true;
}
void report(){
    cout<<"#DENSE "<<u.attempts<<' '<<u.fit<<' '<<u.timeout<<' '<<u.shape_reject<<' '
        <<u.next<<' '<<u.changed<<' '<<u.extra<<' '<<u.elapsed.count()<<'\n';
}
}

// Exact count of existing MITM recursion nodes with no clock break, capped at
// the bound+1 it would report on exhaustion. Supports and actual placement
// multiplicities are intentionally irrelevant to control-flow.
namespace predict30 {
using factor30::Graph;
using factor30::Limits;
struct Report {
    uint64_t nodes=0,work=0;
    int volume=1,reason=0;
    bool known=false;
};
static Report nodes(const Graph& g,uint64_t legacy_cap,Limits naive) {
    struct Cell{int k=-1,need=0,base=0;bool flip=false;};
    const int m=g.variables(),c=g.c.size();
    vector<Cell> cells(c);
    Report r;
    auto spend=[&](uint64_t n) {
        r.work+=n;
        if(r.work>naive.work||((r.work&63)<n&&Clock::now()>=naive.until)){r.reason=1;return false;}
        return true;
    };
    const auto saturate=[&](uint64_t v){return min(v,legacy_cap+1);};
    int dim=1,nd=0;
    __uint128_t pad=0,guard=0;
    for(int j=0;j<c;++j){
        const int t=g.c[j].target,d=g.c[j].adj.size();
        const bool fl=t*2>d;
        const int z=fl?d-t:t;
        cells[j]={-1,z,0,fl};
        if(z>0){
            if(nd>=18||dim>int(naive.cut)/(z+1)){r.reason=2;r.volume=dim;return r;}
            cells[j].k=nd;cells[j].base=dim;dim*=z+1;
            guard|=__uint128_t(64)<<(7*nd);pad|=__uint128_t(63-z)<<(7*nd);
            ++nd;
        }
    }
    r.volume=dim;
    struct Atom{int d;__uint128_t b;};
    vector<vector<Atom>> atoms(m);
    vector<vector<int>> lower(m,vector<int>(c)),upper(m,vector<int>(c));
    vector<int> allLow(c),allHigh(c);
    for(int i=0;i<m;++i){
        const auto& f=g.v[i];
        for(int e:f.adj)lower[i][g.e[e].c]=1;
        for(const auto& a:f.atoms){
            bool pass=true;int rank=0;__uint128_t bits=0;
            for(int e:f.adj){
                const int j=g.e[e].c;const auto x=cells[j];
                const int k=int(a.key[j])^x.flip;
                lower[i][j]&=k;upper[i][j]|=k;
                if(k){
                    if(x.k<0)pass=false;
                    else {rank+=x.base;bits|=__uint128_t(1)<<(7*x.k);}
                }
            }
            if(pass)atoms[i].push_back({rank,bits});
            if(!spend(f.adj.size()+1))return r;
        }
        for(int j=0;j<c;++j){allLow[j]+=lower[i][j];allHigh[j]+=upper[i][j];}
    }
    vector<__uint128_t> packed(dim);
    for(const auto& f:cells)if(f.k>=0){
        for(int q=0;q<dim;++q)packed[q]|=__uint128_t(q/f.base%(f.need+1))<<(7*f.k);
        if(!spend(dim/4+1))return r;
    }
    vector<int> order(m);iota(order.begin(),order.end(),0);
    stable_sort(order.begin(),order.end(),[&](int i,int j){return g.v[i].atoms.size()>g.v[j].atoms.size();});
    vector<int> group[2];double cost[2]{};
    for(int x:order){int k=cost[1]<cost[0];group[k].push_back(x);cost[k]+=log(g.v[x].atoms.size()+.5);}
    for(const auto& half:group){
        r.nodes=saturate(r.nodes+1);if(r.nodes>legacy_cap){r.known=true;return r;}
        auto lo=allLow,hi=allHigh;
        bool initial=true;
        for(int j=0;j<c;++j)initial&=lo[j]<=cells[j].need&&cells[j].need<=hi[j];
        if(!initial)continue;
        vector<uint64_t> cur(dim),next(dim);
        vector<int> active{0},used;
        cur[0]=1;
        uint64_t total=1;
        for(int i:half){
            // The old recursion increments the counter before its feasibility test.
            r.nodes=saturate(r.nodes+total*g.v[i].atoms.size());
            if(r.nodes>legacy_cap){r.known=true;return r;}
            __uint128_t highPad=0,lowPad=0;
            bool possible=true;
            for(int j=0;j<c;++j){
                lo[j]-=lower[i][j];hi[j]-=upper[i][j];
                const auto q=cells[j];
                const int a=max(0,q.need-hi[j]),b=min(q.need,q.need-lo[j]);
                if(a>b){possible=false;continue;}
                if(q.k<0){if(a>0||b<0)possible=false;continue;}
                highPad|=__uint128_t(63-b)<<(7*q.k);
                lowPad|=__uint128_t(64-a)<<(7*q.k);
            }
            if(!possible)break;
            total=0;used.clear();
            for(int j:active){
                const auto n=cur[j];
                const auto h=packed[j]+pad;
                for(const auto& a:atoms[i]){
                    if((h+a.b)&guard)continue;
                    const int k=j+a.d;const auto bits=packed[k];
                    if(((bits+highPad)&guard)||((bits+lowPad)&guard)!=guard)continue;
                    if(!next[k])used.push_back(k);
                    next[k]=saturate(next[k]+n);total=saturate(total+n);
                }
                if(!spend(atoms[i].size()+1))return r;
                cur[j]=0;
            }
            if(!spend(c+1))return r;
            swap(active,used);swap(cur,next);
            if(!total)break;
        }
    }
    r.known=true;
    return r;
}
}

namespace skip_proof30 {
struct Stats{int seen=0,proved=0,unknown=0;chrono::microseconds spent{};} u;
bool plausible(const terminal::Component& c){
    if(c.var.size()<7||c.cons.size()<2||c.cons.size()>16)return false;
    unsigned v=1;
    for(auto q:c.cons){
        const int t=min(q.remaining,popcount(q.variables)-q.remaining)+1;
        if(t<1||v>4096u/t)return false;
        v*=t;
    }
    return true;
}
shared_ptr<const signatures30::Exact> look(Solver& s,const terminal::Component& p,
                                           signatures30::Memo& book,Clock::time_point end) {
    if(!plausible(p))return book.get(s,p,end);
    const auto key=signatures30::cache_key(s,p);
    if(book.table.contains(key))return book.get(s,p,end);
    const auto start=Clock::now();
    const auto time=min(end,start+min(chrono::microseconds(1500),chrono::milliseconds(48)-u.spent));
    if(start>=time)return book.get(s,p,end);
    ++u.seen;
    const auto g=factor30::make(s,p);
    const auto z=predict30::nodes(g,AHC030_SIGNATURE_NODES,{4096,75000,time});
    u.spent+=chrono::duration_cast<chrono::microseconds>(Clock::now()-start);
    if(!z.known||z.nodes<=AHC030_SIGNATURE_NODES){
        u.unknown+=!z.known;
        return book.get(s,p,end);
    }
    ++u.proved;
    if constexpr(SKIP_PROOF_MODE==1)return book.get(s,p,end);
    auto x=make_shared<signatures30::Exact>();
    x->vars=p.var;x->nodes=AHC030_SIGNATURE_NODES+1;
    if(book.table.size()>=44)book.table.clear();
    book.table.emplace(key,x);
    return x;
}
void print(){cout<<"#SKIPPROOF "<<u.seen<<' '<<u.proved<<' '<<u.unknown<<' '<<u.spent.count()<<'\n';}
}

namespace terminal {
void improved(Solver& s,int mode,Clock::time_point stop){
    Work stats;
    std::optional<component30::Model> early;
    signatures30::Memo book;
    const auto rich_end=min(stop,Clock::now()+chrono::milliseconds(AHC030_JOIN_GLOBAL_START));
    if constexpr(AHC030_COMPONENT_EARLY)
        if(s.m>=AHC030_EARLY_MIN_M)early.emplace(s,min(stop,Clock::now()+chrono::milliseconds(AHC030_EARLY_BUDGET)));
    for(int iter=0;iter<s.L;++iter){
        s.propagate(stop);
        if(Clock::now()>=stop)break;
        const int lo=accumulate(s.lower.begin(),s.lower.begin()+s.L,0);
        const int hi=accumulate(s.upper.begin(),s.upper.begin()+s.L,0);
        Mask must,may;
        for(int i=0;i<s.L;++i){must[i]=s.lower[i]>0;may[i]=s.upper[i]>0;}
        if(lo==s.total||hi==s.total||must==may){
            if(!submit(s,hi==s.total?may:must,stats))throw logic_error("prior proof");
            return;
        }
        if constexpr(AHC030_POSTERIOR){
            const int cap=s.m==2?max(140000,AHC030_WORLD_CAP):(AHC030_COMPONENT_JOIN&&s.m<AHC030_SIGNATURE_MIN_M?60000:AHC030_WORLD_CAP);
            auto p=posterior30::enumerate(s,cap,stop);
            if constexpr(AHC030_WORLD_JOIN>0){
                if(p.w.empty() && (AHC030_WORLD_JOIN!=2 || iter%2==0)){
                    p=posterior30::enumerate_join(s,cap,stop,AHC030_WORLD_JOIN==2?AHC030_EXACT_JOIN_MS:8);
                    if(!p.w.empty())++posterior30::st.join;
                }
            }
            if(!p.w.empty()){
                if(early)for(const auto& f:early->surveys){
                    if(Clock::now()>=stop)break;
                    posterior30::condition(s,p,posterior30::Probe(f.cells),s.total,f.y);
                }
                if(early&&!early->rejected.empty())std::erase_if(p.live,[&](int h){return early->rejected.contains(p.w[h].w.support);});
                assert(!p.live.empty());
                const bool done=posterior30::decide(s,p,stats,stop);
                if(!done){posterior30::trace();backup(s,stats);}
                return;
            }
        }
        ++stats.phases;
        auto comps=separate(s);
        auto prev=stats.eliminated;
        vector<shared_ptr<const signatures30::Exact>> zs;
        signatures30::Weight weight(s.m);
        bool got_join=false,got_dense=false;
        signatures30::Weight dense_weight(s.m);
        vector<int> needs_dense;
        for(auto& p:comps){
            if(AHC030_COMPONENT_JOIN&&s.m>=AHC030_SIGNATURE_MIN_M){
                const auto end=min(rich_end,Clock::now()+chrono::milliseconds(AHC030_SIGNATURE_MS));
                auto q=Clock::now()<end?skip_proof30::look(s,p,book,end):std::shared_ptr<const signatures30::Exact>{};
                if constexpr(DENSE_LIVE_MODE==3){
                    if((!q||!q->complete)&&dense_live30::gate(p)){
                        const auto begin=Clock::now(),end=dense_live30::quota(rich_end);
                        if(begin<end){
                            ++dense_live30::u.attempts;
                            auto e=signatures30::meet(s,p,end,90000);
                            dense_live30::charge(begin);
                            if(e.complete){
                                ++dense_live30::u.fit;++dense_live30::u.extra;
                                q=make_shared<signatures30::Exact>(move(e));
                            }else ++dense_live30::u.timeout;
                        }
                    }
                }
                if(q)++signatures30::met.asked;
                if(q&&q->complete){
                    signatures30::hydrate(s,p,*q,stats,stop,true);
                    if(AHC030_COMPONENT_JOIN>=2)signatures30::probabilities(s,*q,weight);
                    ++signatures30::met.complete;got_join|=p.var.size()>1;
                }else{
                    ++signatures30::met.shortfall;
                    if constexpr(DENSE_LIVE_MODE==1||DENSE_LIVE_MODE==2)
                        needs_dense.push_back(int(&p-comps.data()));
                    process(s,p,stats,stop,true);
                }
                zs.push_back(q);
            }else process(s,p,stats,stop,true);
        }
        if(Clock::now()>=stop)break;
        Mask jmust,jmay;
        for(const auto& p:comps){jmust|=p.certain;jmay|=p.possible;}
        for(int i=0;i<s.L;++i)if(s.observed[i]>=0){
            jmust[i]=jmay[i]=s.observed[i]>0;
        }
        if(jmust==jmay){
            ++stats.joint_proof;
            if(!submit(s,jmust,stats))throw logic_error("joint proof");
            return;
        }
        if constexpr(AHC030_COMPONENT_JOIN>0&&AHC030_POSTERIOR)if(got_join&&s.m>=3){
            auto p=signatures30::expand(s,zs,AHC030_WORLD_CAP,min(stop,Clock::now()+chrono::milliseconds(AHC030_EXACT_JOIN_MS)));
            if(!p.w.empty()){
                ++signatures30::met.global;
                if(early){
                    for(const auto& f:early->surveys){
                        if(Clock::now()>=stop)break;
                        posterior30::condition(s,p,posterior30::Probe(f.cells),s.total,f.y);
                    }
                    if(!early->rejected.empty())std::erase_if(p.live,[&](int h){return early->rejected.contains(p.w[h].w.support);});
                }
                assert(!p.live.empty());
                if(!posterior30::decide(s,p,stats,stop)){posterior30::trace();backup(s,stats);}
                return;
            }
        }
        auto pool=assemble(s,comps);
        if(!pool.empty()){
            finish_solver(s,pool,mode,stats,stop);
            return;
        }
        if(stats.eliminated!=prev)s.propagate(stop);
        if(Clock::now()>=stop)break;
        if(early&&early->one(iter,comps)){if(early->solved)return;continue;}
        if constexpr(DENSE_LIVE_MODE==1||DENSE_LIVE_MODE==2)for(int i:needs_dense)
            got_dense|=dense_live30::give(s,comps[i],dense_weight,min(stop,rich_end));
        int q=s.next_dig();
        if constexpr(AHC030_COMPONENT_JOIN>=2)if(got_join){
            int t=signatures30::next(s,weight,jmust,jmay);if(t>=0)q=t,++signatures30::met.weighted;
        }
        if constexpr(DENSE_LIVE_MODE==1||DENSE_LIVE_MODE==2)if(got_dense){
            for(int i=0;i<s.m;++i)if(!dense_weight[i].empty())weight[i]=move(dense_weight[i]);
            const int r=signatures30::next(s,weight,jmust,jmay);
            ++dense_live30::u.next;dense_live30::u.changed+=r>=0&&q!=r;
            if constexpr(DENSE_LIVE_MODE==2)if(r>=0)q=r;
        }
        if(q<0)break;
        s.dig(q);
    }
    backup(s,stats);
}
} // namespace terminal

#ifndef AHC030_TEST
int main(){
    const auto deadline=Clock::now()+chrono::milliseconds(2300);
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Solver s;s.read();
    if constexpr(AHC030_MODE==0)s.solve(true,deadline);
    else terminal::improved(s,AHC030_MODE,deadline);
}
#endif
