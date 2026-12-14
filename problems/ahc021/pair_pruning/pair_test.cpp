#define AHC021_NO_MAIN
#include "pair.cpp"

using pair_pruning::Order;
using pair_pruning::Swap;
using pair_pruning::Clock;
using V=std::vector<int>;

int location(int r,int c){return r*(r+1)/2+c;}
std::vector<Swap> rules(int n){
  std::vector<Swap> edges;
  for(int r=0;r<n-1;++r)for(int c=0;c<=r;++c)
    for(int d=0;d<2;++d)edges.push_back({location(r,c),location(r+1,c+d)});
  return edges;
}
V raw(V b,const std::vector<Swap>& swaps,int i=-1,int j=-1){
  for(int k=0;k<int(swaps.size());++k)if(k!=i&&k!=j){
    int a=swaps[k].first,t=swaps[k].second;
    const int value=b[a];b[a]=b[t];b[t]=value;
  }
  return b;
}
bool valid_heap(const V& b,int n){
  for(int r=1;r<n;++r)for(int c=0;c<=r;++c){
    int value=b[location(r,c)];
    if(c<r&&value<=b[location(r-1,c)])return false;
    if(c&&value<=b[location(r-1,c-1)])return false;
  }
  return true;
}
int main(){
  const auto infinity=Clock::time_point::max();
  {
    V f{0,1,2,3,4,6,5,7,8,9}; // Parent 3->5 and parent 6->9.
    auto old=f;
    Order o(f.size(),rules(4));
    const std::vector<Swap> swaps{{3,5},{6,9}};
    for(auto op:swaps){
      assert(!valid_heap(raw(f,{op}),4));
    }
    assert(valid_heap(raw(f,swaps),4));
    pair_pruning::Stats a,b;
    auto h=pair_pruning::find_pair(o,f,swaps,infinity,a);
    auto no=pair_pruning::find_pair(o,f,swaps,infinity,b,true);
    assert(h.i==0&&h.j==1&&no.i==-1&&old==f);
  }
  std::mt19937 rng(31340923U);
  int snapshots=0,transports=0,brute=0,full=0,disjoint=0,cancel=0;
  for(int t=0;t<1200;++t){
    const int n=3+rng()%4, sz=n*(n+1)/2;
    auto edges=rules(n), moves=edges;
    for(int r=0;r<n;++r)for(int c=0;c<r;++c) moves.push_back({location(r,c),location(r,c+1)});
    V final(sz);std::iota(final.begin(),final.end(),0);
    for(int r=0;r<n;++r)std::shuffle(final.begin()+location(r,0),final.begin()+location(r+1,0),rng);
    std::vector<Swap> ops;
    const int m=2+rng()%38;
    for(int i=0;i<m;++i)ops.push_back(moves[rng()%moves.size()]);
    auto inverse=ops;
    std::reverse(inverse.begin(),inverse.end());
    const auto start=raw(final,inverse);
    assert(raw(start,ops)==final&&valid_heap(final,n));
    Order o(sz,edges);
    pair_pruning::Stats stats;
    if(t%2==0)pair_pruning::singles(o,start,final,ops,infinity,stats);
    const auto ps=pair_pruning::final_swaps(sz,ops);
    const V before=final;
    Swap exact{-1,-1},touch{-1,-1};
    for(int i=0;i<int(ops.size());++i){
      for(int j=i+1;j<int(ops.size());++j){
        auto independently=raw(start,ops,i,j);
        assert(independently==raw(final,{ps[i],ps[j]}));
        ++transports;
        if(valid_heap(independently,n)){
          ++brute;
          if(exact.first==-1)exact={i,j};
          if(touch.first==-1&&pair_pruning::overlap(ps[i],ps[j]))touch={i,j};
        }
      }
    }
    auto a=pair_pruning::find_pair(o,final,ps,infinity,stats);
    auto b=pair_pruning::find_pair(o,final,ps,infinity,stats,true);
    assert((Swap{a.i,a.j}==exact&&Swap{b.i,b.j}==touch));
    assert(before==final);
    ++snapshots;
    auto start_moves=ops.size();
    pair_pruning::Stats pol;
    pair_pruning::polish(o,start,final,ops,infinity,pol);
    assert(raw(start,ops)==final&&valid_heap(final,n));
    assert(start_moves==ops.size()+2*pol.pairs+pol.late_singles);
    full+=pol.pairs;disjoint+=pol.disjoint;cancel+=pol.equal_final;
  }
  std::cout<<"PASS "<<snapshots<<" exhaustive snapshots, "<<transports<<" conjugated pairs matched replay; "
           <<brute<<" valid brute-force omissions, "<<full<<" audited reductions ("
           <<disjoint<<" disjoint, "<<cancel<<" equal-final)\n";
}
