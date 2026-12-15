#pragma GCC optimize("O3")
// Frozen baseline: https://github.com/tokotoko7777/ahc-workspace/blob/62f3f7888cb37d53f9c45bc289e04078ccf857d2/problems/ahc047/main.cpp
#include <bits/stdc++.h>
// Source: https://github.com/tokotoko7777/ahc-workspace/blob/62f3f7888cb37d53f9c45bc289e04078ccf857d2/library/markov-pattern-probability.hpp
#include <algorithm>
#include <cassert>
#include <string_view>
#include <utility>
#include <vector>

// Probability that a labelled Markov chain's first 'length' emitted
// characters contain a pattern. The start label is emitted first.
// transition is row-major n*n probabilities. Uses the reachable
// (chain state, matched-prefix length) product and killed-path powering.
inline double markov_pattern_probability(std::string_view labels,
    const std::vector<double>& transition,int start,long long length,std::string_view pattern){
  const int nodes=int(labels.size()),K=int(pattern.size());
  assert(nodes>0&&0<=start&&start<nodes&&int(transition.size())==nodes*nodes);
  if(K==0)return 1.;
  if(length<K)return 0.;
  std::vector<int> sigma(K);
  for(int i=1;i<K;++i){
    int j=sigma[i-1];
    while(j>0&&pattern[j]!=pattern[i])j=sigma[j-1];
    sigma[i]=j+(pattern[j]==pattern[i]);
  }
  auto advance=[&](int k,char a){
    while(k&&pattern[k]!=a)k=sigma[k-1];
    return k+(pattern[k]==a);
  };
  int init=advance(0,labels[start]);
  if(init==K)return 1.;
  using Edge=std::pair<int,double>;
  std::vector<int> idx(nodes*K,-1);
  std::vector<std::pair<int,int>> states{{start,init}};
  std::vector<std::vector<Edge>> graph;
  idx[start*K+init]=0;
  for(int i=0;i<int(states.size());++i){
    auto [s,k]=states[i];
    std::vector<Edge> edges;
    for(int d=0;d<nodes;++d){
      double p=transition[s*nodes+d];
      if(p<=0.)continue;
      int next=advance(k,labels[d]);
      if(next==K)continue;
      int& id=idx[d*K+next];
      if(id<0){id=int(states.size());states.push_back({d,next});}
      edges.emplace_back(id,p);
    }
    graph.push_back(std::move(edges));
  }
  const int n=int(states.size());
  std::vector<double> a(n*n),b(n*n),v(n),w(n);
  for(int i=0;i<n;++i)for(auto [j,p]:graph[i])a[i*n+j]+=p;
  v[0]=1.;
  for(long long t=length-1;t>0;){
    if(t&1){
      std::fill(w.begin(),w.end(),0.);
      for(int i=0;i<n;++i)if(v[i])for(int j=0;j<n;++j)w[j]+=v[i]*a[i*n+j];
      v.swap(w);
    }
    t>>=1;
    if(!t)break;
    std::fill(b.begin(),b.end(),0.);
    for(int i=0;i<n;++i)for(int k=0;k<n;++k)if(a[i*n+k])
      for(int j=0;j<n;++j)b[i*n+j]+=a[i*n+k]*a[k*n+j];
    a.swap(b);
  }
  double avoided=0.;
  for(auto x:v)avoided+=x;
  return std::clamp(1.-avoided,0.,1.);
}
using namespace std;
#ifndef AHC047_PATHS
#define AHC047_PATHS 1
#endif
#ifndef AHC047_MIX
#define AHC047_MIX 1
#endif
namespace {
using Clock=chrono::steady_clock;
constexpr int N=12;
struct Model{string label;array<array<int,N>,N> row{};};
struct Problem {
  int count,m,L;
  vector<pair<string,int>> word;
  void read(){
    cin>>count>>m>>L;assert(m==N);
    word.resize(count);
    for(auto& [s,v]:word)cin>>s>>v;
    sort(word.begin(),word.end(),[](const auto& a,const auto& b){return a.second>b.second;});
  }
  Model cycle(const string& s)const{
    Model p;
    p.label=s;
    int k=s.size();
    for(int i=k;i<N;++i)p.label+=char('a'+(i-k)%6);
    for(int i=0;i<k;++i)p.row[i][(i+1)%k]=100;
    for(int i=k;i<N;++i)p.row[i][0]=100;
    return p;
  }
  double exact(const Model& p)const{
    vector<double> a;
    for(auto& row:p.row)for(int x:row)a.push_back(.01*x);
    double value=0;
    for(auto& [s,w]:word)value+=w*markov_pattern_probability(p.label,a,0,L,s);
    return value;
  }
  Model weighted()const{
    Model p;
    p.label="abcdefabcdef";
    double w[6][6];
    for(auto& row:w)for(auto& x:row)x=10.;
    for(auto& [s,v]:word)
      for(int j=1;j<int(s.size());++j)w[s[j-1]-'a'][s[j]-'a']+=sqrt(double(v));
    for(int i=0;i<N;++i){
      auto* q=w[i%6];
      double sum=accumulate(q,q+6,0.);
      int left=100;
      for(int j=0;j<N;++j){
        p.row[i][j]=int(50*q[j%6]/sum);
        left-=p.row[i][j];
      }
      for(int j=0;j<left;++j)++p.row[i][(i*3+j)%N];
    }
    return p;
  }
  double proxy(const Model& p)const{
    array<array<double,N>,N> a;
    array<double,N> pi,x;
    pi.fill(1./N);
    for(int i=0;i<N;++i)for(int j=0;j<N;++j)a[i][j]=.01*p.row[i][j];
    for(int step=0;step<18;++step){
      x.fill(0);
      for(int i=0;i<N;++i)for(int j=0;j<N;++j)x[j]+=pi[i]*a[i][j];
      // Laziness keeps periodic chains well behaved; balance unchanged.
      for(int i=0;i<N;++i)pi[i]=.2*pi[i]+.8*x[i];
    }
    array<array<int,N>,6> ids;
    array<int,6> sizes{};
    for(int i=0;i<N;++i){int c=p.label[i]-'a';ids[c][sizes[c]++]=i;}
    double res=0;
    for(auto& [s,w]:word){
      int c=s[0]-'a';
      for(int k=0;k<sizes[c];++k)x[k]=pi[ids[c][k]];
      for(int k=1;k<int(s.size());++k){
        int b=s[k]-'a';array<double,N> y{};
        for(int j=0;j<sizes[c];++j)for(int d=0;d<sizes[b];++d)
          y[d]+=x[j]*a[ids[c][j]][ids[b][d]];
        x=y;c=b;
      }
      double freq=accumulate(x.begin(),x.begin()+sizes[c],0.);
      res+=w*(-expm1(-L*freq));
    }
    return res;
  }
  Model shared_paths(int variant)const{
    Model p;
    p.label="abcdef";
    array<int,6> want{};
    for(int k=0;k<8;++k)for(char c:word[k].first)++want[c-'a'];
    if(variant==0)p.label+="abcdef";
    else{
      array<int,6> used{1,1,1,1,1,1};
      for(int k=6;k<N;++k){
        int b=0;
        for(int a=1;a<6;++a)if(want[a]*used[b]>want[b]*used[a])b=a;
        ++used[b];p.label+=char('a'+b);
      }
    }
    array<array<double,N>,N> mass;
    for(auto& row:mass)row.fill(0.7);
    array<double,N> total;
    total.fill(0.7*N);
    for(int idx=0;idx<10;++idx){
      const auto& [w,weight]=word[idx];
      const double pay=1.5+sqrt(weight)/18.;
      array<array<double,N>,12> v;
      array<array<int,N>,12> parent{};
      for(auto& row:v)row.fill(-1e30);
      for(int j=0;j<N;++j)if(p.label[j]==w[0])v[0][j]=0.;
      for(int k=1;k<int(w.size());++k)
        for(int j=0;j<N;++j)if(p.label[j]==w[k])
          for(int i=0;i<N;++i)if(p.label[i]==w[k-1]){
            double score=v[k-1][i]+log((mass[i][j]+pay)/(total[i]+pay));
            if(score>v[k][j]){v[k][j]=score;parent[k][j]=i;}
          }
      int last=int(w.size())-1;
      int j=max_element(v[last].begin(),v[last].end())-v[last].begin();
      for(int k=last;k>0;--k){
        int i=parent[k][j];
        mass[i][j]+=pay;total[i]+=pay;
        j=i;
      }
    }
    for(int i=0;i<N;++i){
      int left=100;array<pair<double,int>,N> rank;
      for(int j=0;j<N;++j){
        double ideal=100*mass[i][j]/total[i];
        p.row[i][j]=int(ideal);left-=p.row[i][j];
        rank[j]={ideal-p.row[i][j],j};
      }
      sort(rank.rbegin(),rank.rend());
      for(int j=0;j<left;++j)++p.row[i][rank[j].second];
    }
    return p;
  }
  Model improve(Model incumbent,Clock::time_point deadline)const{
    double actual=exact(incumbent);
    mt19937 rng(470447);
    for(int pass=0;pass<(AHC047_PATHS?6:4);++pass){
      if(Clock::now()>=deadline)break;
      Model p;
      if(pass<4)p=pass==3?weighted():cycle(word[pass].first);
      else if(AHC047_PATHS==1)p=shared_paths(pass-4);
      else{
        p=weighted();
        shuffle(p.label.begin(),p.label.end(),rng);
      }
      if(pass<3){
        for(auto& row:p.row){
          auto i=max_element(row.begin(),row.end())-row.begin();
          row.fill(2);row[i]+=76;
        }
      }
      double value=proxy(p),record=value;
      Model peak=p;
      for(int j=0;j<4500;++j){
        if((j&63)==0&&Clock::now()>=deadline)break;
        int i=rng()%N,a=rng()%N,b=rng()%N;
        bool letters=(rng()%100)<2;
        if(letters){
          if(a==b||p.label[a]==p.label[b])continue;
          swap(p.label[a],p.label[b]);
        }else{
          if(a==b||!p.row[i][a])continue;
          int amount=min(p.row[i][a],1+int(rng()%20));
          p.row[i][a]-=amount;p.row[i][b]+=amount;
          double t=1-j/4500.,temp=1000*t*t+4;
          double z=proxy(p);
          if(z>=value||double(rng())/4294967296.<exp((z-value)/temp)){
            value=z;if(z>record){record=z;peak=p;}
          }else{p.row[i][a]+=amount;p.row[i][b]-=amount;}
          continue;
        }
        double t=1-j/4500.,temp=1000*t*t+4;
        double z=proxy(p);
        if(z>=value||double(rng())/4294967296.<exp((z-value)/temp)){
          value=z;if(z>record){record=z;peak=p;}
        }else swap(p.label[a],p.label[b]);
      }
      double score=exact(peak);
      if(score>actual){incumbent=peak;actual=score;}
    }
    return incumbent;
  }
};
}


#include <algorithm>
#include <cassert>
#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

namespace affine_hits {
// All emissions start with labels[start]. The transient move matrix Q omits
// matches. h is the probability of matching on the next move. Squaring the
// affine operator is (Q,h)^2 = (Q*Q, h+Q*h), evaluated against a zero column.
// Only the union reachable from the initialized starts is materialized.
inline std::vector<double> all_starts(std::string_view labels,
    const std::vector<double>& transition,uint64_t emissions,
    std::string_view pattern,int* union_size=nullptr) {
    const int n=labels.size(),k=pattern.size();
    assert(n>0&&int(transition.size())==n*n);
    if(union_size) *union_size=0;
    if(k==0)return std::vector<double>(n,1);
    if(emissions<uint64_t(k))return std::vector<double>(n,0);
    std::vector<int> failure(k);
    for(int i=1;i<k;++i) {
        int z=failure[i-1];
        while(z&&pattern[z]!=pattern[i]) z=failure[z-1];
        failure[i]=z+(pattern[z]==pattern[i]);
    }
    auto advance=[&](int a,char b) {
        while(a&&pattern[a]!=b)a=failure[a-1];
        return a+(pattern[a]==b);
    };
    std::vector<int> jump(n*k);
    for(int i=0;i<k;++i)for(int v=0;v<n;++v)jump[i*n+v]=advance(i,labels[v]);
    std::vector<int> idx(n*k,-1),states,starts(n);
    states.reserve(n*k);
    auto insert=[&](int a,int z) {
        int id=a*k+z;
        if(idx[id]<0) {
            idx[id]=states.size();
            states.push_back(id);
        }
        return idx[id];
    };
    for(int s=0;s<n;++s) {
        const int a=jump[s];
        starts[s]=(a==k?-1:insert(s,a));
    }
    struct Edge {int from,to;double weight;};
    std::vector<Edge> edge;
    std::vector<double> h;
    for(int i=0;i<int(states.size());++i) {
        const int s=states[i]/k,z=states[i]%k;
        double hit=0.;
        for(int v=0;v<n;++v) {
            const double p=transition[s*n+v];
            if(p<=0.)continue;
            const int b=jump[z*n+v];
            if(b==k) hit+=p;
            else edge.push_back({i,insert(v,b),p});
        }
        h.push_back(hit);
    }
    const int m=states.size();
    if(union_size)*union_size=m;
    std::vector<double> a(m*m),b(m*m),u(m),v(m),w(m);
    for(auto [i,j,p]:edge) a[i*m+j]+=p;
    for(uint64_t t=emissions-1;t;) {
        if(t&1) {
            for(int i=0;i<m;++i) {
                double x=h[i];
                const auto* p=a.data()+i*m;
                for(int j=0;j<m;++j) x+=p[j]*v[j];
                w[i]=x;
            }
            v.swap(w);
        }
        t>>=1;
        if(!t)break;
        std::fill(b.begin(),b.end(),0.);
        for(int i=0;i<m;++i) {
            auto* row=b.data()+i*m;
            const double* first=a.data()+i*m;
            double x=h[i];
            for(int s=0;s<m;++s) {
                double mass=first[s];
                if(!mass) continue;
                x+=mass*h[s];
                const double* second=a.data()+s*m;
                for(int j=0;j<m;++j) row[j]+=mass*second[j];
            }
            u[i]=x;
        }
        h.swap(u);a.swap(b);
    }
    std::vector<double> answer(n);
    for(int i=0;i<n;++i)answer[i]=(starts[i]<0?1.:std::clamp(v[starts[i]],0.,1.));
    return answer;
}
}

namespace shortlist {
constexpr int iterations=4500;
using PTime=Clock::time_point;
using Seed=uint32_t;
struct Save{Model model;double proxy=0;int step=-1,stage=-1;};
struct Tape {
    Save peak;
    std::array<Save,4> between;
    int proposals=0,accepted=0;
    bool full=false;
};

Model start_model(const Problem& problem,int pass) {
    Model p;
    if(pass<4)p=pass==3?problem.weighted():problem.cycle(problem.word[pass].first);
    else p=problem.shared_paths(pass-4);
    if(pass<3)for(auto& row:p.row) {
        int i=std::max_element(row.begin(),row.end())-row.begin();
        row.fill(2);row[i]+=76;
    }
    return p;
}
uint64_t fingerprint(const Model& p,uint64_t h=1469598103934665603ull) {
    for(char c:p.label) h=(h^unsigned(c))*1099511628211ull;
    for(const auto& a:p.row) for(int x:a) h=(h^unsigned(x))*1099511628211ull;
    return h;
}

Tape anneal(const Problem& problem,Model p,std::mt19937& rng,bool keep,PTime deadline) {
    Tape tape;
    double value=problem.proxy(p),record=value;
    tape.peak={p,value,-1,-1};
    for(int j=0;j<iterations;++j) {
        if((j&63)==0&&Clock::now()>=deadline)return tape;
        ++tape.proposals;
        const int row=rng()%N,a=rng()%N,b=rng()%N;
        const bool letters=(rng()%100)<2;
        int amount=0;
        if(letters) {
            if(a==b||p.label[a]==p.label[b])continue;
            std::swap(p.label[a],p.label[b]);
        } else {
            if(a==b||!p.row[row][a])continue;
            amount=std::min(p.row[row][a],1+int(rng()%20));
            p.row[row][a]-=amount;p.row[row][b]+=amount;
        }
        const double t=1-j/4500.,temp=1000*t*t+4;
        const double z=problem.proxy(p);
        if(z>=value||double(rng())/4294967296.<std::exp((z-value)/temp)) {
            value=z;
            ++tape.accepted;
            if(z>record) {record=z;tape.peak={p,z,j,-1};}
            if(keep) {
                const int block=j*4/iterations;
                auto& old=tape.between[block];
                if(old.step<0||z>old.proxy)old={p,z,j,block};
            }
        } else if(letters) std::swap(p.label[a],p.label[b]);
        else {p.row[row][a]+=amount;p.row[row][b]-=amount;}
    }
    tape.full=true;
    return tape;
}

int separation(const Model& a,const Model& b) {
    int dist=0;
    for(int i=0;i<N;++i) {
        dist+=80*(a.label[i]!=b.label[i]);
        for(int j=0;j<N;++j) dist+=std::abs(a.row[i][j]-b.row[i][j]);
    }
    return dist;
}

std::vector<Save> selected(const Tape& t) {
    // Give the three later snapshots a chance, provided they are good and
    // meaningfully distinct, rather than retaining every tiny record edit.
    std::vector<Save> pool;
    for(const auto& s:t.between) if(s.step>=0&&s.proxy>=.90*t.peak.proxy
         && separation(s.model,t.peak.model)>=45)pool.push_back(s);
    std::sort(pool.begin(),pool.end(),[&](const Save& a,const Save& b) {
        return std::pair(a.proxy,a.step)>std::pair(b.proxy,b.step);
    });
    std::vector<Save> out;
    for(auto& s:pool) {
        if(out.size()>=2)break;
        if(!out.empty()&&separation(s.model,out[0].model)<45)continue;
        out.push_back(std::move(s));
    }
    return out;
}

Model relabel(const Model& m,int s) {
    Model out;
    out.label=m.label;
    std::array<int,N> at;
    std::iota(at.begin(),at.end(),0);
    std::swap(at[0],at[s]);
    for(int u=0;u<N;++u) {
        out.label[u]=m.label[at[u]];
        for(int v=0;v<N;++v)out.row[u][v]=m.row[at[u]][at[v]];
    }
    return out;
}

std::vector<double> all_exact(const Problem& problem,const Model& m,int* largest=nullptr) {
    std::vector<double> p,best(N);
    p.reserve(N*N);
    for(const auto& row:m.row)for(int x:row)p.push_back(.01*x);
    for(const auto& [s,w]:problem.word) {
        int count=0;
        auto v=affine_hits::all_starts(m.label,p,problem.L,s,&count);
        if(largest)*largest=std::max(*largest,count);
        for(int i=0;i<N;++i)best[i]+=w*v[i];
    }
    return best;
}

struct Stats {
    uint64_t warm_seal=1469598103934665603ull;
    int warm_steps=0,warm_full=0,extra_steps=0,more_full=0,peaks=0,inter=0,inter_chosen=0;
    int fixed_candidates=0,labels_gain=0,raw_choices=0,warm_inter=0;
    int warm_end=0,fixed_label=0,warm_shortlist=0;
    double startdelta=0,max_error=0;
};

double evaluate_cut(const Problem& p,const Model& q,PTime deadline,bool affine) {
    std::vector<double> d;
    d.reserve(N*N);
    for(const auto& row:q.row)for(int x:row)d.push_back(.01*x);
    double ans=0;
    for(const auto& [s,w]:p.word) {
        if(Clock::now()>=deadline)return -1;
        ans+=w*(affine ? affine_hits::all_starts(q.label,d,p.L,s)[0]
                       : markov_pattern_probability(q.label,d,0,p.L,s));
    }
    return ans;
}

void print_pool(const Model& p,const std::vector<double>& value,int pass,double old) {
#ifdef AHC047_AUDIT
    std::cerr<<std::setprecision(16)<<"POOL "<<pass<<' '<<p.label;
    for(const auto& row:p.row)for(int n:row)std::cerr<<' '<<n;
    std::cerr<<' '<<old;
    for(double x:value) std::cerr<<' '<<x;
    std::cerr<<'\n';
#else
    (void)p;(void)value;(void)pass;(void)old;
#endif
}

#ifndef AHC047_ARM
#define AHC047_ARM 2
#endif
Model solve(const Problem& p,PTime deadline,Stats& stat) {
    constexpr int arm=AHC047_ARM;
    // Use the faster validated evaluator in both time-matched arms.
    constexpr bool shared=(arm==2||arm==3||arm==5);
    Model best=p.cycle(p.word[0].first);
    double high=p.exact(best);
    const double original=high;
    stat.warm_seal=fingerprint(best);
    std::vector<Save> pending;
    auto handle=[&](const Save& proposal,double value,bool middle) {
        if(value>high) {
            high=value;best=proposal.model;
            if(middle)++stat.inter_chosen;
        }
    };
    const auto evaluate_start=[&](const Model& m,double v,int k,Model& pick,double& raw,int& one) {
        const auto ans=all_exact(p,m);
        stat.max_error=std::max(stat.max_error,std::abs(ans[0]-v));
        const auto i=int(std::max_element(ans.begin(),ans.end())-ans.begin());
        stat.fixed_candidates++;
        if(std::llround(ans[i])>std::llround(ans[0]))++stat.labels_gain;
        if(ans[i]>ans[0]+1e-10)++stat.raw_choices;
        stat.startdelta=std::max(stat.startdelta,ans[i]-ans[0]);
        print_pool(m,ans,k,v);
        if(ans[i]>raw){raw=ans[i];pick=relabel(m,i);one=i;}
    };
    Model chosen=best;
    double all_high=original;
    int label=0;
    if(arm==1)evaluate_start(best,original,-1,chosen,all_high,label);
    std::mt19937 rng(470447);
    for(int k=0;k<6&&Clock::now()<deadline;++k) {
        const auto record=anneal(p,start_model(p,k),rng,arm==3||arm==4,deadline);
        stat.warm_steps+=record.proposals;
        stat.warm_full+=record.full;
        stat.warm_seal=fingerprint(record.peak.model,stat.warm_seal);
        const double result=evaluate_cut(p,record.peak.model,deadline,shared);
        if(result<0)break;
        ++stat.peaks;
        handle(record.peak,result,false);
        if(arm==1)evaluate_start(record.peak.model,result,k,chosen,all_high,label);
        if(arm==3||arm==4)
            for(auto s:selected(record)) pending.push_back(std::move(s));
    }
    stat.warm_end=std::llround(high);
    if(arm==1) {
        stat.fixed_label=(std::llround(all_high)>std::llround(high)?label:0);
        return std::llround(all_high)>std::llround(high)?chosen:best;
    }
    if(arm==3||arm==4){
        for(const auto& f:pending) {
            const double value=evaluate_cut(p,f.model,deadline,shared);
            if(value<0) break;
            ++stat.inter;
            ++stat.warm_inter;
            handle(f,value,true);
        }
    }
    stat.warm_shortlist=std::llround(high);
    if(arm==0||arm==4||arm==5)return best;
    // Same deterministic extension stream in both arms. Repeat the previous
    // six initializers with fresh RNG streams; neither arm cheaply changes the
    // surrogate or optimizes true score during the anneal.
    for(int k=0;k<256&&Clock::now()<deadline;++k) {
        const auto result=anneal(p,start_model(p,k%6),rng,arm==3,deadline);
        stat.extra_steps+=result.proposals;
        stat.more_full+=result.full;
        double actual=evaluate_cut(p,result.peak.model,deadline,shared);
        if(actual<0)break;
        ++stat.peaks;
        handle(result.peak,actual,false);
        if(arm==3) for(const auto& s:selected(result)) {
            actual=evaluate_cut(p,s.model,deadline,shared);
            if(actual<0)break;
            ++stat.inter;
            handle(s,actual,true);
        }
    }
    return best;
}
}


#ifndef AHC047_UNIT
int main() {
    const auto start=Clock::now();
    const auto deadline=start+chrono::milliseconds(1650);
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Problem p;p.read();
    if(!cin||p.word.empty())return 1;
    shortlist::Stats stat;
    auto q=shortlist::solve(p,deadline,stat);
#ifdef AHC047_DIAGNOSTIC
    const double actual=p.exact(q);
    cerr<<"AHC047 "<<stat.warm_seal<<' '<<stat.warm_steps<<' '<<stat.warm_full<<' '
        <<stat.extra_steps<<' '<<stat.more_full<<' '<<stat.peaks<<' '<<stat.inter<<' '
        <<stat.inter_chosen<<' '<<stat.fixed_candidates<<' '<<stat.labels_gain<<' '
        <<stat.raw_choices<<' '<<stat.warm_inter<<' '<<stat.warm_end<<' '<<stat.fixed_label<<' '
        <<stat.warm_shortlist<<' '<<llround(actual)<<' '<<setprecision(12)
        <<stat.startdelta<<' '<<stat.max_error<<'\n';
#endif
    for(int i=0;i<N;++i) {
      cout<<q.label[i];
      for(int w:q.row[i])cout<<' '<<w;
      cout<<'\n';
    }
}
#endif
