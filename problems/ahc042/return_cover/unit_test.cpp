#pragma GCC optimize("O3")
#define AHC042_TEST 1
#include "study.cpp"
using Grid=array<array<int,N>,N>; // -1 empty, -2 Fuku, >=0 Oni identity
struct Literal {
  Grid g;
  int k=0, fuku=0, lost=0;
  explicit Literal(const Board& b){
    for(int i=0;i<N;i++)for(int j=0;j<N;j++){
      g[i][j]=-1;
      if(b.x[i]>>j&1u)g[i][j]=k++;
      if(b.o[i]>>j&1u){g[i][j]=-2;fuku++;}
    }
  }
  int shift(int axis,int line,int sign){
    auto a=[&](int i)->int&{return axis?g[i][line]:g[line][i];};
    int out=sign?a(N-1):a(0);
    if(out==-2)++lost;
    if(sign){for(int i=N-1;i>0;i--)a(i)=a(i-1);a(0)=-1;}
    else{for(int i=0;i<N-1;i++)a(i)=a(i+1);a(N-1)=-1;}
    return out;
  }
  void apply(Macro m){for(int i=0;i<m.out;i++)shift(m.axis,m.line,m.sign);
    for(int i=0;i<m.back;i++)shift(m.axis,m.line,m.sign^1);}
  int alive()const{int count=0;for(auto row:g)for(int v:row)count+=v>=0;return count;}
};
array<int,3> slow(const Board& b, long long& choices){
  const Literal ini(b);
  const int all=(1<<ini.k)-1;
  vector<pair<int,int>> sets;
  array<array<vector<pair<int,int>>,N>,2> groups;
  for(int axis=0;axis<2;axis++)for(int line=0;line<N;line++)for(int dir=0;dir<2;dir++){
    Literal p=ini;
    int mask=0;
    for(int d=1;d<=N;d++){
      int rem=p.shift(axis,line,dir);
      if(rem==-2)break;
      if(rem>=0){
        mask|=1<<rem;
        sets.emplace_back(mask,d);++choices;
        groups[axis][line].emplace_back(mask,d);
        Literal q=p;
        for(int t=0;t<d;t++)assert(q.shift(axis,line,dir^1)==-1);
        for(int i=0;i<N;i++)for(int j=0;j<N;j++){
          const int v=ini.g[i][j];
          const int expected=(v>=0 && (mask>>v&1))?-1:v;
          assert(q.g[i][j]==expected);
        }
      }
    }
  }
  // Independent mask DP in increasing numeric order: every successful union
  // increases the mask. Final one-way macro can be appended from any state.
  vector<int> dp(all+1,INF_COVER);
  dp[0]=0;
  int end=INF_COVER;
  for(int m=0;m<=all;m++)if(dp[m]<INF_COVER)for(auto [mask,w]:sets){
    const int q=m|mask;
    if(q!=m)dp[q]=min(dp[q],dp[m]+2*w);
    if(q==all)end=min(end,dp[m]+w);
  }
  const int full=dp[all];
  for(int bit=1;bit<=all;bit*=2)
    for(int m=0;m<=all;m++)if(!(m&bit))dp[m]=min(dp[m],dp[m|bit]);
  int parallel=full;
  for(int axis=0;axis<2;axis++){
    vector<int> p(all+1,INF_COVER);p[0]=0;
    for(int j=0;j<N;j++)if(!groups[axis][j].empty()){
      auto q=p;
      for(int m=0;m<=all;m++)if(p[m]<INF_COVER)
        for(auto [mask,w]:groups[axis][j])q[m|mask]=min(q[m|mask],p[m]+w);
      p.swap(q);
    }
    for(int m=0;m<=all;m++)parallel=min(parallel,p[m]+dp[all^m]);
  }
  return {full,min(full,end),parallel};
}
int main(){
  Board separate;
  separate.x[0]=1;
  separate.x[19]=1u<<19;
  Catalog counter(separate);
  auto p=ExactCover(counter).both(true,true);
  assert(p.fullCost==4&&p.lastCost==3&&p.parallelCost==2);
  Literal q(separate);
  assert(q.shift(0,0,0)>=0&&q.shift(0,19,1)>=0&&q.alive()==0&&q.lost==0);
  Board orthogonal;
  orthogonal.x[0]=1u<<5;orthogonal.x[5]=1;
  Catalog scope(orthogonal);
  auto model=ExactCover(scope).both(true,true);
  assert(model.parallelCost==3);
  Literal a(orthogonal);
  assert(a.shift(1,5,0)>=0&&a.shift(0,5,0)>=0&&a.alive()==0&&a.lost==0);
  mt19937 rng(4202475);
  long long choices=0,states=0,better=0,nontrivial=0,par_gain=0;int tested=0;
  for(int beta=0;beta<1400;beta++){
    Board b;
    vector<int> cells(N*N);iota(cells.begin(),cells.end(),0);
    shuffle(cells.begin(),cells.end(),rng);
    for(int i=0;i<40;i++){int c=cells[i];b.o[c/N]|=1u<<(c%N);}
    int goal=1+rng()%12,placed=0;
    for(int i=40;i<N*N&&placed<goal;i++){
      const int c=cells[i];
      b.x[c/N]|=1u<<(c%N);
      if(projection(b)<0)b.x[c/N]^=1u<<(c%N);
      else ++placed;
    }
    assert(placed==goal);
    const Catalog catalog(b);
    auto opt=ExactCover(catalog).both(true,true);
    const auto base=slow(b,choices);
    assert(opt.fullCost==base[0]&&opt.lastCost==base[1]&&opt.parallelCost==base[2]);
    assert(total(opt.full)==base[0]&&total(opt.last)==base[1]&&total(opt.parallel)==base[2]);
    auto verify=[&](const Plan& plans){
      Literal a(b);for(Macro m:plans)a.apply(m);
      assert(!a.lost&&!a.alive());return a;
    };
    auto first=verify(opt.full);
    verify(opt.last);verify(opt.parallel);
    shuffle(opt.full.begin(),opt.full.end(),rng);
    assert(verify(opt.full).g==first.g);
    auto g=total(greedy(b,goal));
    assert(base[2]<=base[1]&&base[1]<=base[0]&&base[0]<=g);
    better+=base[0]<g;
    nontrivial+=base[1]<base[0];
    par_gain+=base[2]<base[1];
    states+=opt.states;
    ++tested;
  }
  cout<<tested<<" late boards and "<<choices<<" literal returning rays; exhaustive-mask score/replay/order agree.\n"
      <<"Greedy shortened "<<better<<" boards, last-return exemption "<<nontrivial
      <<", multiple parallel finals shortened "<<par_gain
      <<", exact memo states "<<states<<". Both scope counterexamples verified.\n";
}
