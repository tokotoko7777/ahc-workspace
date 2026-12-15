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
#define AHC030_WORLD_CAP 60000
#endif
#ifndef AHC030_POSTERIOR_STATS
#define AHC030_POSTERIOR_STATS 0
#endif
#ifndef AHC030_MODE
#define AHC030_MODE 3
#endif
#include <bits/stdc++.h>
using namespace std;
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
void ask_survey(Solver& s,Belief& b,const Probe& q,const int total){
    int y=s.survey(q.cs);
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
        if(fine){
            vector<double> local(scorer.groups);
            for(auto [j,p]:scorer.small)local[scorer.compact[b.w[j].group]]+=p;
            const double blind=guesses(local,18);
            double risk=blind;
            guess=can_guess; bool got=false;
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
        }else if(can_guess&&b.group[best]>=(AHC030_POSTERIOR_VALUE==0?.65:.70))guess=true;
        if(guess){
            ++st.guess;trace();
            if(terminal::submit(s,b.masks[best],w))return true;
            ++st.wrong;b.wrong(best);continue;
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

namespace terminal {
void improved(Solver& s,int mode,Clock::time_point stop){
    Work stats;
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
            const int cap=s.shapes.size()==2?max(140000,AHC030_WORLD_CAP):AHC030_WORLD_CAP;
            auto p=posterior30::enumerate(s,cap,stop);
            if constexpr(AHC030_WORLD_JOIN>0){
                if(p.w.empty() && (AHC030_WORLD_JOIN!=2 || iter%2==0)){
                    p=posterior30::enumerate_join(s,cap,stop,AHC030_WORLD_JOIN==2?15:8);
                    if(!p.w.empty())++posterior30::st.join;
                }
            }
            if(!p.w.empty()){
                const bool done=posterior30::decide(s,p,stats,stop);
                if(!done){posterior30::trace();backup(s,stats);}
                return;
            }
        }
        ++stats.phases;
        auto comps=separate(s);
        auto prev=stats.eliminated;
        for(auto& p:comps)process(s,p,stats,stop,true);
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
        auto pool=assemble(s,comps);
        if(!pool.empty()){
            finish_solver(s,pool,mode,stats,stop);
            return;
        }
        if(stats.eliminated!=prev)s.propagate(stop);
        if(Clock::now()>=stop)break;
        const int q=s.next_dig();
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
