#pragma GCC optimize("O3")
// Own saved baseline: https://github.com/tokotoko7777/ahc-workspace/tree/a9f558c6c273ccb8f26433e8554a5e1aa8a2dc8d
#define AHC028_TEST
#ifndef AHC028_MODE
#define AHC028_MODE 3
#endif
#include <bits/stdc++.h>
#include <algorithm>
#include <cassert>
#include <utility>
#include <vector>

// Shortest path through nonempty consecutive layers of different widths.
// initial(node) is the first-layer cost and edge(layer, previous, node)
// applies between layer-1 and layer. All transitions must be finite.
template<class Cost, class Initial, class Edge>
std::pair<Cost,std::vector<int>> ragged_layer_shortest_path(
    const std::vector<int>& widths, Initial initial, Edge edge) {
  if(widths.empty())return {Cost{}, {}};
  assert(widths.front()>0);
  std::vector<Cost> prev(widths.front()),cur;
  std::vector<std::vector<int>> parent(widths.size());
  for(int q=0;q<widths.front();++q)prev[q]=initial(q);
  for(int layer=1;layer<int(widths.size());++layer){
    assert(widths[layer]>0);
    cur.resize(widths[layer]);
    parent[layer].resize(widths[layer]);
    for(int q=0;q<widths[layer];++q){
      cur[q]=prev[0]+edge(layer,0,q);
      for(int p=1;p<int(prev.size());++p)
        if(Cost c=prev[p]+edge(layer,p,q);c<cur[q]){
          cur[q]=c;parent[layer][q]=p;
        }
    }
    cur.swap(prev);
  }
  std::vector<int> path(widths.size());
  int last=int(std::min_element(prev.begin(),prev.end())-prev.begin());
  const Cost val=prev[last];
  for(int k=int(widths.size())-1;k>=0;--k){
    path[k]=last;
    if(k)last=parent[k][last];
  }
  return {val,std::move(path)};
}

using namespace std;
#ifndef AHC028_EXACT
#define AHC028_EXACT 1
#endif
#ifndef AHC028_TOUR
#define AHC028_TOUR 0
#endif
namespace {
using Clock=chrono::steady_clock;
constexpr int C=225,M=200;
struct Problem {
  int n,m,start;
  array<vector<int>,26> cells;
  vector<string> word;
  array<array<uint8_t,C>,C> d{};
  vector<array<array<int16_t,C>,5>> suffix;
  int overlap[M][M]{};
  int proxy[M+1][M+1]{};
  void read(){
    int r,c;cin>>n>>m>>r>>c;start=r*n+c;
    for(int i=0;i<n;++i){
      string row;cin>>row;
      for(int j=0;j<n;++j)cells[row[j]-'A'].push_back(i*n+j);
    }
    word.resize(m);
    for(auto& w:word)cin>>w;
    for(int a=0;a<C;++a)for(int b=0;b<C;++b)d[a][b]=abs(a/n-b/n)+abs(a%n-b%n)+1;
    suffix.resize(m);
    for(int w=0;w<m;++w)for(int k=4;k>=0;--k)for(int a=0;a<C;++a){
      int best=INT_MAX;
      for(int b:cells[word[w][k]-'A'])
        best=min(best,int(d[a][b])+(k==4?0:suffix[w][k+1][b]));
      suffix[w][k][a]=best;
    }
    for(int a=0;a<=m;++a)for(int b=0;b<m;++b)if(a!=b){
      int k=0;
      if(a<m)for(int l=1;l<=4;++l)if(word[a].compare(5-l,l,word[b],0,l)==0)k=l;
      if(a==m){proxy[a][b]=16*suffix[b][k][start];continue;}
      overlap[a][b]=k;
      auto& points=cells[word[a].back()-'A'];
      int total=0;
      for(int s:points)total+=suffix[b][k][s];
      proxy[a][b]=(16*total+int(points.size())/2)/int(points.size());
    }
  }
  vector<int> greedy()const{
    vector<int> order; vector<bool> used(m);
    int at=start,last=m;
    for(int i=0;i<m;++i){
      int best=INT_MAX,chosen=-1,skip=0;
      for(int w=0;w<m;++w)if(!used[w]){
        int k=last==m?0:overlap[last][w];
        if(suffix[w][k][at]<best){best=suffix[w][k][at];chosen=w;skip=k;}
      }
      used[chosen]=true;order.push_back(chosen);last=chosen;
      for(int k=skip;k<5;++k){
        int bestCost=INT_MAX,newAt=-1;
        for(int id:cells[word[last][k]-'A']){
          int cost=int(d[at][id])+(k==4?0:suffix[last][k+1][id]);
          if(cost<bestCost){bestCost=cost;newAt=id;}
        }
        at=newAt;
      }
    }
    return order;
  }
  pair<int,vector<int>> type(const vector<int>& order)const{
    vector<const vector<int>*> layers;
    vector<int> widths;
    int prev=-1;
    for(int w:order){
      for(int k=prev<0?0:overlap[prev][w];k<5;++k){
        auto& point=cells[word[w][k]-'A'];
        layers.push_back(&point);widths.push_back(point.size());
      }
      prev=w;
    }
    auto [cost,path]=ragged_layer_shortest_path<int>(widths,
      [&](int q){return int(d[start][(*layers[0])[q]]);},
      [&](int l,int p,int q){return int(d[(*layers[l-1])[p]][(*layers[l])[q]]);});
    for(int i=0;i<int(path.size());++i)path[i]=(*layers[i])[path[i]];
    return {cost,std::move(path)};
  }
  using Frontier=vector<int>;
  const vector<int>& keys(int w,int k)const{return cells[word[w][k]-'A'];}
  Frontier advance(const Frontier& prior,const vector<int>& from,const vector<int>& to)const{
    Frontier f(to.size(),INT_MAX);
    for(size_t i=0;i<from.size();++i)for(size_t j=0;j<to.size();++j)
      f[j]=min(f[j],prior[i]+d[from[i]][to[j]]);
    return f;
  }
  Frontier backward(const Frontier& after,const vector<int>& from,const vector<int>& to)const{
    Frontier f(from.size(),INT_MAX);
    for(size_t i=0;i<from.size();++i)for(size_t j=0;j<to.size();++j)
      f[i]=min(f[i],after[j]+d[from[i]][to[j]]);
    return f;
  }
  struct Frontiers{vector<Frontier> prefix,suffix;};
  Frontiers make_frontiers(const vector<int>& order)const{
    Frontiers f{vector<Frontier>(m+1),vector<Frontier>(m)};
    f.prefix[0]={0};
    const vector<int> start_key{start};
    for(int i=0;i<m;++i){
      auto* from=i?&keys(order[i-1],4):&start_key;
      auto val=f.prefix[i];
      for(int k=i?overlap[order[i-1]][order[i]]:0;k<5;++k){
        auto& to=keys(order[i],k);
        val=advance(val,*from,to);from=&to;
      }
      f.prefix[i+1]=std::move(val);
    }
    f.suffix[m-1].resize(keys(order.back(),4).size());
    for(int i=m-2;i>=0;--i){
      auto val=f.suffix[i+1];
      int skip=overlap[order[i]][order[i+1]];
      for(int k=3;k>=skip;--k)
        val=backward(val,keys(order[i+1],k),keys(order[i+1],k+1));
      f.suffix[i]=backward(val,keys(order[i],4),keys(order[i+1],skip));
    }
    return f;
  }
  int edit_score(const vector<int>& edited,const Frontiers& f,int left,int right)const{
    // Include the first unchanged word on the right, whose incoming overlap
    // may have changed. Once its last letter is reached, reuse its tail.
    right=min(m-1,right+1);
    const vector<int> start_key{start};
    const vector<int>* from=left?&keys(edited[left-1],4):&start_key;
    auto val=f.prefix[left];
    for(int i=left;i<=right;++i){
      for(int k=i?overlap[edited[i-1]][edited[i]]:0;k<5;++k){
        auto& to=keys(edited[i],k);
        val=advance(val,*from,to);from=&to;
      }
    }
    if(right==m-1)return *min_element(val.begin(),val.end());
    int best=INT_MAX;
    for(size_t j=0;j<val.size();++j)best=min(best,val[j]+f.suffix[right][j]);
    return best;
  }
  pair<int,vector<int>> exact_search(vector<int> order,Clock::time_point deadline)const{
    auto best=type(order);
    auto f=make_frontiers(order);
    mt19937 rng(42028);
    for(int iteration=0;iteration<18000;++iteration){
      if((iteration&63)==0&&Clock::now()>=deadline)break;
      int left=rng()%(m-1);
      int right=min(m-1,left+1+int(rng()%8));
      int mode=rng()%3;
      auto trial=order;
      if(mode==0)swap(trial[left],trial[right]);
      else if(mode==1)rotate(trial.begin()+left,trial.begin()+left+1,trial.begin()+right+1);
      else rotate(trial.begin()+left,trial.begin()+right,trial.begin()+right+1);
      int score=edit_score(trial,f,left,right);
#ifdef AHC028_VERIFY_FRONTIERS
      if(iteration%11==0)assert(score==type(trial).first);
#endif
      if(score>=best.first)continue;
      best=type(trial);
      assert(best.first==score);
      order.swap(trial);
      f=make_frontiers(order);
    }
    return best;
  }
  pair<int,vector<int>> search(vector<int> base,bool improve,Clock::time_point deadline)const{
    auto best=type(base);
    if(!improve)return best;
    mt19937 rng(289123);
    for(int epoch=0;epoch<4;++epoch){
      vector<int> ord=base;ord.insert(ord.begin(),m);ord.push_back(m);
      if(epoch%2)shuffle(ord.begin()+1,ord.end()-1,rng);
      int val=0;
      for(int k=1;k<=m+1;++k)val+=proxy[ord[k-1]][ord[k]];
      int record=val;
      vector<int> record_order=ord;
      for(int step=0;step<52000;++step){
        if((step&511)==0&&Clock::now()>=deadline)break;
        const int i=1+rng()%m,j=1+rng()%m;
        if(i==j)continue;
        int delta=0;
        bool sw=(rng()&3)==0;
        if(sw){
          array<int,4> e{i-1,i,j-1,j};sort(e.begin(),e.end());
          for(int k=0;k<4;++k)if(k==0||e[k]!=e[k-1]){
            int x=e[k],a=ord[x],b=ord[x+1];
            int A=x==i?ord[j]:x==j?ord[i]:a;
            int B=x+1==i?ord[j]:x+1==j?ord[i]:b;
            delta+=proxy[A][B]-proxy[a][b];
          }
        }else{
          // Remove i, insert it just after j in the original indexing.
          if(i==j+1)continue;
          int a=ord[i-1],x=ord[i],b=ord[i+1],c=ord[j],d=ord[j+1];
          delta=proxy[a][b]+proxy[c][x]+proxy[x][d]-proxy[a][x]-proxy[x][b]-proxy[c][d];
        }
        const double fraction=step/52000.0;
        const double temp=(epoch==0?26.:46.)*(1-fraction)*(1-fraction)+1.0;
        if(delta>0&&double(rng())/4294967296.0>=exp(-delta/temp))continue;
        if(sw)swap(ord[i],ord[j]);
        else if(i<j)rotate(ord.begin()+i,ord.begin()+i+1,ord.begin()+j+1);
        else rotate(ord.begin()+j+1,ord.begin()+i,ord.begin()+i+1);
        val+=delta;
#ifdef AHC028_VERIFY_DELTAS
        int check=0;
        for(int k=1;k<=m+1;++k)check+=proxy[ord[k-1]][ord[k]];
        assert(val==check);
#endif
        if(val<record){record=val;record_order=ord;}
        if((step%251)==0&&step>20000){
          auto p=type(vector<int>(ord.begin()+1,ord.end()-1));
          if(p.first<best.first)best=std::move(p);
        }
      }
      vector<int> picked(record_order.begin()+1,record_order.end()-1);
      auto p=type(picked);
      if(p.first<best.first){best=std::move(p);base=picked;}
      if(Clock::now()>=deadline)break;
    }
    return best;
  }
};
}
#ifndef AHC028_TEST
int main(){
  const auto deadline=Clock::now()+chrono::milliseconds(1550);
  ios::sync_with_stdio(false);cin.tie(nullptr);
  Problem p;p.read();
  const auto [cost,path]=AHC028_EXACT?p.exact_search(p.greedy(),deadline):p.search(p.greedy(),AHC028_TOUR,deadline);
  for(int id:path)cout<<id/p.n<<' '<<id%p.n<<'\n';
  cerr<<"cost="<<cost<<'\n';
}
#endif

namespace rotation {
constexpr int INF=100000000;
constexpr int W=6;
constexpr int FINAL_MS=1720;
constexpr int ROT=3;
struct Matrix {
    int in=0,out=0;
    vector<uint16_t> q;
    void size(int n,int m){in=n;out=m;q.resize(n*m);}
    auto row(int p){return q.data()+p*in;}
    auto row(int p)const{return q.data()+p*in;}
    void advance(const int* f,int* g)const{
        for(int j=0;j<out;++j){
            const auto* p=row(j);
            int best=f[0]+p[0];
            for(int i=1;i<in;++i)best=min(best,f[i]+p[i]);
            g[j]=best;
        }
    }
    void backward(const int* f,int* g)const{
        for(int i=0;i<in;++i)g[i]=f[0]+row(0)[i];
        for(int j=1;j<out;++j){
            const int add=f[j];
            const auto* p=row(j);
            for(int i=0;i<in;++i)g[i]=min(g[i],add+p[i]);
        }
    }
};

void compose(const Matrix& a,const Matrix& b,Matrix& ab){
    assert(a.out==b.in);
    ab.size(a.in,b.out);
    for(int j=0;j<b.out;++j){
        auto* out=ab.row(j);
        const auto* v=b.row(j);
        for(int i=0;i<a.in;++i)out[i]=v[0]+a.row(0)[i];
        for(int k=1;k<a.out;++k){
            const int offset=v[k];
            const auto* r=a.row(k);
            for(int i=0;i<a.in;++i)out[i]=min<int>(out[i],offset+r[i]);
        }
    }
}

class Precompute {
    const Problem& p;
    // Slot 0..25: predecessor letter with zero overlap.
    // Slot 26: the virtual starting coordinate.
    // Slot 27..30: overlap k=1..4, whose predecessor's last letter is
    // forced to be word[k-1]. Different predecessor words share the matrix.
    vector<array<Matrix,31>> mats;
public:
    explicit Precompute(const Problem& p):p(p),mats(p.m){}
    bool build(Clock::time_point stop){
        for(int w=0;w<p.m;++w){
            if(Clock::now()>=stop)return false;
            auto& to=mats[w];
            const auto& target=p.keys(w,4);
            for(int x=0;x<26;++x)to[x].size(p.cells[x].size(),target.size());
            to[26].size(1,target.size());
            for(int k=1;k<=4;++k)to[26+k].size(p.keys(w,k-1).size(),target.size());
            for(int j=0;j<int(target.size());++j){
                array<int,C> f,g;
                for(int i=0;i<C;++i)f[i]=p.d[i][target[j]];
                auto store=[&](Matrix& a,const vector<int>& keys){
                    for(int i=0;i<a.in;++i)a.row(j)[i]=f[keys[i]];
                };
                store(to[30],p.keys(w,3));
                for(int k=3;k>=0;--k){
                    const auto& keys=p.keys(w,k);
                    for(int i=0;i<C;++i){
                        int best=INF;
                        for(int z:keys)best=min(best,p.d[i][z]+f[z]);
                        g[i]=best;
                    }
                    f.swap(g);
                    if(k)store(to[26+k],p.keys(w,k-1));
                }
                for(int x=0;x<26;++x)store(to[x],p.cells[x]);
                to[26].row(j)[0]=f[p.start];
            }
        }
        return true;
    }
    const Matrix& get(int a,int b)const{
        assert(a!=b&&0<=a&&a<=p.m&&0<=b&&b<p.m);
        const int k=a==p.m?0:p.overlap[a][b];
        const int slot=a==p.m?26:k?26+k:p.word[a][4]-'A';
        return mats[b][slot];
    }
};

class RangeProduct {
    static constexpr int K=256;
    array<Matrix,K> owned;
    array<const Matrix*,2*K> ref{};
public:
    bool build(const Precompute& trans,const vector<int>& o,int virtual_start,Clock::time_point stop){
        assert(int(o.size())<=K);
        ref.fill(nullptr);
        for(int i=0;i<int(o.size());++i)ref[K+i]=&trans.get(i?o[i-1]:virtual_start,o[i]);
        for(int i=K-1;i>0;--i){
            if((i&7)==0&&Clock::now()>=stop)return false;
            const auto* a=ref[2*i];
            const auto* b=ref[2*i+1];
            if(a&&b){
                compose(*a,*b,owned[i]);ref[i]=&owned[i];
            }else ref[i]=a?a:b;
        }
        return true;
    }
    void apply(int l,int r,array<int,C>*& in,array<int,C>*& out)const{
        // Fixed-order transfer for original consecutive words [l,r).
        // Input is conditioned on the ending key of word l-1.
        array<int,16> back{};
        int count=0;
        for(l+=K,r+=K;l<r;l/=2,r/=2){
            if(l&1){ref[l++]->advance(in->data(),out->data());swap(in,out);}
            if(r&1)back[count++]=--r;
        }
        while(count){
            ref[back[--count]]->advance(in->data(),out->data());swap(in,out);
        }
    }
};

struct State {
    const Problem& p;
    const Precompute& k;
    vector<int> o;
    array<array<int,C>,M+1> pref,tail;
    RangeProduct range;
    uint64_t version=0,range_version=0;
    int cost=0;
    State(const Problem& p,const Precompute& k,vector<int> o):p(p),k(k),o(std::move(o)){rebuild();}
    void rebuild(){
        ++version;
        pref[0][0]=0;
        for(int i=0;i<p.m;++i)k.get(i?o[i-1]:p.m,o[i]).advance(pref[i].data(),pref[i+1].data());
        const int width=p.keys(o.back(),4).size();
        cost=*min_element(pref[p.m].begin(),pref[p.m].begin()+width);
        fill_n(tail[p.m-1].begin(),width,0);
        for(int i=p.m-2;i>=0;--i)k.get(o[i],o[i+1]).backward(tail[i+1].data(),tail[i].data());
    }
    int tie_in(int l,int last,const int* f)const{
        if(l==p.m)return *min_element(f,f+p.keys(last,4).size());
        const auto& step=k.get(last,o[l]);
        array<int,C> next;
        step.advance(f,next.data());
        int z=INF;
        for(int q=0;q<step.out;++q)z=min(z,next[q]+tail[l][q]);
        return z;
    }
    int generic(int l,int r,const int* edited)const{
        assert(0<=l&&l<r&&r<=p.m);
        array<int,C> a,b;
        auto* f=&a;auto* g=&b;
        int prev=l?o[l-1]:p.m;
        copy_n(pref[l].begin(),prev==p.m?1:p.keys(prev,4).size(),f->begin());
        for(int i=l;i<r;++i){
            const int u=edited[i-l];
            k.get(prev,u).advance(f->data(),g->data());
            swap(f,g);prev=u;
        }
        return tie_in(r,prev,f->data());
    }
    int rotated(int l,int m,int r,Clock::time_point stop=Clock::time_point::max()){
        assert(0<=l&&l<m&&m<r&&r<=p.m);
        if(range_version!=version){
            if(!range.build(k,o,p.m,stop))return INF;
            range_version=version;
        }
        array<int,C> a,b;
        auto* f=&a;auto* g=&b;
        k.get(l?o[l-1]:p.m,o[m]).advance(pref[l].data(),f->data());
        range.apply(m+1,r,f,g);
        k.get(o[r-1],o[l]).advance(f->data(),g->data());swap(f,g);
        range.apply(l+1,m,f,g);
        return tie_in(r,o[m-1],f->data());
    }
};

struct Window {
    vector<int> dp;
    vector<uint16_t> parent;
    array<int,W> result;
    int solve(const State& st,int l,Clock::time_point stop){
        constexpr int full=(1<<W)-1;
        assert(l>=0&&l+W<=st.p.m);
        array<int,W+1> ofs{};
        for(int i=0;i<W;++i)ofs[i+1]=ofs[i]+st.p.keys(st.o[l+i],4).size();
        const int stride=ofs[W];
        dp.assign((full+1)*stride,INF);
        parent.resize(dp.size());
        const int prev=l?st.o[l-1]:st.p.m;
        for(int j=0;j<W;++j)
            st.k.get(prev,st.o[l+j]).advance(st.pref[l].data(),dp.data()+(1<<j)*stride+ofs[j]);
        for(int mask=1;mask<full;++mask){
            if((mask&7)==0&&Clock::now()>=stop)return INF;
            for(int xs=mask;xs;xs&=xs-1){
                const int x=countr_zero(unsigned(xs));
                const auto* f=dp.data()+mask*stride+ofs[x];
                for(int ys=full^mask;ys;ys&=ys-1){
                    const int y=countr_zero(unsigned(ys));
                    const auto& edge=st.k.get(st.o[l+x],st.o[l+y]);
                    const int base=(mask|(1<<y))*stride+ofs[y];
                    auto* target=dp.data()+base;
                    for(int j=0;j<edge.out;++j){
                        const auto* costs=edge.row(j);
                        int best=target[j],arg=-1;
                        for(int i=0;i<edge.in;++i){
                            int q=f[i]+costs[i];
                            if(q<best){best=q;arg=i;}
                        }
                        if(arg>=0){
                            target[j]=best;
                            parent[base+j]=x*C+arg;
                        }
                    }
                }
            }
        }
        int value=INF,last=-1,key=-1;
        for(int i=0;i<W;++i){
            const int x=st.o[l+i],r=l+W;
            const int n=ofs[i+1]-ofs[i];
            array<int,C> after{};
            if(r<st.p.m)st.k.get(x,st.o[r]).backward(st.tail[r].data(),after.data());
            for(int t=0;t<n;++t){
                const int now=dp[full*stride+ofs[i]+t]+after[t];
                if(now<value){value=now;last=i;key=t;}
            }
        }
        int mask=full;
        for(int j=W-1;j>=0;--j){
            result[j]=st.o[l+last];
            if(j==0)break;
            const int p=parent[mask*stride+ofs[last]+key];
            mask^=1<<last;last=p/C;key=p%C;
        }
        return value;
    }
};

uint64_t hash_order(const vector<int>& o){
    uint64_t h=14695981039346656037ULL;
    for(int u:o){h^=u;h*=1099511628211ULL;}
    return h;
}
struct Counters {
    int fixed=0,fixed_acc=0;
    int near=0,near_acc=0,near_gain=0;
    int window=0,window_acc=0,window_gain=0,window_cached=0,window_timed=0;
    int rotate=0,rotate_acc=0,rotate_gain=0,rotation_total_span=0,rotation_accepted_span=0,rotation_over6=0;
    int plateau=0;
};

bool nearby(State& s,mt19937& g,int& gain){
    const int l=g()%(s.p.m-1);
    const int r=min(s.p.m-1,l+1+int(g()%8))+1;
    const int mode=g()%3;
    array<int,9> alt;
    copy(s.o.begin()+l,s.o.begin()+r,alt.begin());
    if(!mode)swap(alt[0],alt[r-l-1]);
    else if(mode==1)std::rotate(alt.begin(),alt.begin()+1,alt.begin()+r-l);
    else std::rotate(alt.begin(),alt.begin()+r-l-1,alt.begin()+r-l);
    const int v=s.generic(l,r,alt.data());
    if(v>=s.cost)return false;
    gain+=s.cost-v;
    copy_n(alt.begin(),r-l,s.o.begin()+l);
    s.rebuild();assert(s.cost==v);
    return true;
}

bool rotate_pair(State& s,mt19937& g,Counters& c,Clock::time_point stop){
    const int l=g()%(s.p.m-3);
    const int max_a=min(s.p.m-l-2,(g()&3)?10:36);
    const int a=2+g()%(max_a-1);
    const int max_b=min(s.p.m-l-a,(g()&3)?10:36);
    const int b=2+g()%(max_b-1);
    const int r=l+a+b,m=l+a;
    ++c.rotate;c.rotation_total_span+=r-l;
    const int v=s.rotated(l,m,r,stop);
    if(v>=s.cost)return false;
    ++c.rotate_acc;c.rotate_gain+=s.cost-v;
    c.rotation_accepted_span+=r-l;c.rotation_over6+=r-l>6;
    std::rotate(s.o.begin()+l,s.o.begin()+m,s.o.begin()+r);
    s.rebuild();assert(s.cost==v);
    return true;
}

void extra(State& s,int arm,Clock::time_point stop,Counters& c){
    mt19937 rng(2806114);
    array<uint64_t,M> seen{};
    Window w;
    int dry=0;
    for(int t=0;Clock::now()<stop;++t){
        const int slot=t&3;
        bool good=false;
        if(slot<2||(slot==3&&arm==2)){
            ++c.near;
            if(nearby(s,rng,c.near_gain)){++c.near_acc;good=true;}
        }else if(slot==3&&arm==ROT)good=rotate_pair(s,rng,c,stop);
        else{
            const int l=rng()%(s.p.m-W+1);
            if(seen[l]==s.version)++c.window_cached;
            else{
                seen[l]=s.version;
                ++c.window;
                const int v=w.solve(s,l,stop);
                if(v>=INF)++c.window_timed;
                if(v<s.cost){
                    ++c.window_acc;c.window_gain+=s.cost-v;
                    copy(w.result.begin(),w.result.end(),s.o.begin()+l);
                    s.rebuild();assert(s.cost==v);good=true;
                }
            }
        }
        dry=good?0:dry+1;
        c.plateau=max(c.plateau,dry);
    }
}
} // namespace rotation

#ifndef AHC028_ROTATION_UNIT
int main(){
    using namespace rotation;
    const auto start=Clock::now();
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Problem p;p.read();
    auto original=p.greedy();
    auto legal=p.type(original);
    int base_cost=legal.first;
    uint64_t sig=hash_order(original),fin_sig=sig;
    int fallback=0;
    Counters c;
    Precompute k(p);
    if(k.build(start+chrono::milliseconds(600))){
        State st(p,k,std::move(original));
        int dummy=0;
        const auto first_stop=start+chrono::milliseconds(1150);
        mt19937 rng(42028);
        for(int t=0;t<18000&&Clock::now()<first_stop;++t){
            ++c.fixed;
            c.fixed_acc+=nearby(st,rng,dummy);
        }
        base_cost=st.cost;sig=hash_order(st.o);
        if constexpr(AHC028_MODE!=0)extra(st,AHC028_MODE,start+chrono::milliseconds(FINAL_MS),c);
        auto now=p.type(st.o);
        if(now.first==st.cost&&now.first<=legal.first){
            fin_sig=hash_order(st.o);
            legal=std::move(now);
        }else fallback=1;
    }else fallback=1;
    for(int id:legal.second)cout<<id/p.n<<' '<<id%p.n<<'\n';
#ifdef AHC028_STATS
    cerr<<"AHC028 "<<base_cost<<' '<<sig<<' '<<legal.first<<' '<<fin_sig<<' '<<fallback
        <<' '<<c.fixed<<' '<<c.fixed_acc<<' '<<c.near<<' '<<c.near_acc<<' '<<c.near_gain
        <<' '<<c.window<<' '<<c.window_acc<<' '<<c.window_gain<<' '<<c.window_cached<<' '<<c.window_timed
        <<' '<<c.rotate<<' '<<c.rotate_acc<<' '<<c.rotate_gain<<' '<<c.rotation_total_span
        <<' '<<c.rotation_accepted_span<<' '<<c.rotation_over6<<' '<<c.plateau<<'\n';
#endif
}
#endif
