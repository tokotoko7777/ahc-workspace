#define main online_engine_entry
#include "candidate.cpp"
#undef main
using namespace std;

static long long verify_moves(){
  mt19937 rng(743672);
  long long checks=0;
  for(int shape=0;shape<=2;++shape)for(int w=1;w<=5;++w){
    Local x(w,shape);
    const int states=x.perm.size(),leaves=w+1,q=1<<w;
    vector<vector<int>> simulation(states);
    vector<int> pattern(states);
    for(int s=0;s<states;++s){
      vector<int> order;
      for(int j=0;j<leaves;++j)order.push_back(x.perm[s][j]);
      vector<string> sheets(leaves,string(w,'.'));
      for(int c=0;c<w;++c){sheets[shape==1?0:shape==2?c/2:c][c]='0';sheets[c+1][c]='1';}
      vector<bool> grab(leaves,false);
      for(int c=0;c<w;++c){
        for(int id:order)if(sheets[id][c]!='.'){
          grab[id]=true;pattern[s]|=(sheets[id][c]-'0')<<c;break;
        }
      }
      assert(pattern[s]==x.color[s]);
      for(int j=0;j<leaves;++j)if(grab[order[j]])for(int z=0;z<leaves;++z)if(z!=j){
        auto to=order;int item=to[j];to.erase(to.begin()+j);to.insert(to.begin()+z,item);
        array<uint8_t,6> k{};copy(to.begin(),to.end(),k.begin());
        int next=lower_bound(x.perm.begin(),x.perm.end(),k)-x.perm.begin();
        assert(next<states && x.perm[next]==k);
        simulation[s].push_back(next);
      }
      vector<int> expected;for(auto a:x.edge[s])expected.push_back(a.to);
      sort(expected.begin(),expected.end());sort(simulation[s].begin(),simulation[s].end());
      assert(expected==simulation[s]);
    }
    for(int src=0;src<states;++src){
      vector<int> reach(states,10000),queue{src};reach[src]=0;
      for(size_t j=0;j<queue.size();++j){
        int old=queue[j];
        for(int nv:simulation[old])if(reach[nv]==10000)reach[nv]=reach[old]+1,queue.push_back(nv);
      }
      vector<int> exact(q,10000);
      for(int k=0;k<states;++k){
        assert(reach[k]==x.dist[src][k]);
        exact[pattern[k]]=min(exact[pattern[k]],reach[k]);
      }
      for(int req=0;req<q;++req)for(int value=0;value<q;++value){
        int target=10000;
        for(int label=0;label<q;++label)if(!((label^value)&req))target=min(target,exact[label]);
        int actual=x.best[src][req*q+value];assert(target!=10000&&actual<states&&!((pattern[actual]^value)&req));
        if constexpr(MDP_BIAS==0)assert(reach[actual]==target);
        ++checks;
      }
    }
  }
  return checks;
}
static long long simulate_training(){
  mt19937_64 rng(74889914);
  int tests=0;
  for(int pass=0;pass<5;++pass){
    Menu m;m.n=64;m.k=192;m.p=256;m.r=1024;
    set<Mask> present;
    for(auto& c:m.code){
      for(;;){
        c=0;while(popcount(c)<32)c|=Mask(1)<<(rng()%64);
        if(present.insert(c).second)break;
      }
    }
    auto layout=m.board(3+pass%3,12+2*pass,pass%2);
    m.select(layout,2,8);
    Menu::Machine real(m,layout),fake(m,layout);
    for(int i=0;i<320;++i){
      int x=rng()%PP;
      auto actions=real.query(x);
      fake.query(x,false);
      assert(real.total==fake.total&&real.racks==fake.racks&&real.active==fake.active);
      for(int b=0;b<int(real.block.size());++b)assert(real.block[b].st==fake.block[b].st);
      ++tests;
    }
  }
  return tests;
}
int main(){
  cout<<"literal_partial_states="<<verify_moves()<<" exact_training_updates="<<simulate_training()<<'\n';
}

