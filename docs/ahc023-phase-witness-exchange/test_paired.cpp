
#define AHC023_GATE_TEST_ONLY
#define A23_ARM 3
#define A23_EXACT_PAIR 1
#include "engine.cpp"
using namespace std;
int main(){
  using gate_lns::PhaseAccess;using gate_lns::Slot;using gate_lns::Rng;
  Rng r;int total=0,packed=0,found=0,witnessTrials=0;
  for(int rep=0;rep<260;++rep){
    const int N=5,T=9;
    vector<vector<int>> g(N);
    for(int x=1;x<N;++x){g[0].push_back(x);g[x].push_back(0);}
    vector<Crop> crops;
    for(int i=0;i<8;++i){int s=1+r.index(T-1),d=s+1+r.index(T-s);crops.push_back({s,d});}
    crops.push_back({1,3});crops.push_back({4,5});crops.push_back({7,9});
    vector<Task> base{{8,3,1},{9,4,4},{10,4,7}};
    if(rep%3==0)base.push_back({rep%7,1,crops[rep%7].start});
    auto score=[&](const vector<Task>& a){int v=0;for(auto x:a)v+=crops[x.crop].end-crops[x.crop].start+1;return v;};
    assert(gate_lns::exact_valid(0,T,crops,g,base));
    PhaseAccess state(T,0,crops,g,base);
    state.buildWitness(r,1,rep);
    const int lo=1+r.index(3),hi=T-r.index(3);
    if(lo>=hi)continue;
    assert(state.witnessIndependent(1,2,lo,hi));
    auto p=state.pairedCalendar(1,2,lo,hi);
    vector<Task> replay=base;
    for(auto x:p.a)replay.push_back({x.id,1,x.p});
    for(auto x:p.b)replay.push_back({x.id,2,x.p});
    assert(gate_lns::exact_valid(0,T,crops,g,replay));
    assert(score(replay)==score(base)+p.value);
    // Enumerate every subset of the unused crops and both lane assignments.
    // In this star, for a given crop latest planting at S is always valid
    // if planting before S is valid. The judge-like legality is independent.
    int best=0;
    auto search=[&](auto self,int i,int sum)->void{
      if(i>=8){if(sum>best&&gate_lns::exact_valid(0,T,crops,g,replay))best=sum;return;}
      if(any_of(base.begin(),base.end(),[&](auto x){return x.crop==i;})){self(self,i+1,sum);return;}
      self(self,i+1,sum);
      const auto [s,d]=crops[i];if(s<lo||d>hi)return;
      for(int v=1;v<=2;++v){
        if(any_of(replay.begin(),replay.end(),[&](auto x){return x.cell==v&&x.start<=d&&crops[x.crop].end>=s;}))continue;
        replay.push_back({i,v,s});self(self,i+1,sum+d-s+1);replay.pop_back();
      }
    };
    replay=base;
    search(search,0,0);
    assert(best==p.value);
    ++total;packed+=p.a.size()+p.b.size();
    auto z=state.witnessMove(1,2,lo,hi,false);
    auto after=state.tasks();assert(gate_lns::exact_valid(0,T,crops,g,after));
    assert(score(after)==score(base)+z);
    found+=z>0;
    state.suggestWitness(gate_lns::Clock::time_point::min(),31,2,48);
    assert(gate_lns::exact_valid(0,T,crops,g,state.tasks()));
    witnessTrials+=state.witnessTrials;
  }
  cout<<total<<" brute-force exact two-lane DP matches, "<<packed<<" selected, "
      <<found<<" true-gain commits, "<<witnessTrials<<" witness moves preserved actual legality\n";
}
