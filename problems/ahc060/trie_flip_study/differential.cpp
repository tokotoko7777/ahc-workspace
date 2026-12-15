#define UNIT_TEST
#include "solver.cpp"

using Inventory=array<set<string>,K>;
using Graph=array<vector<int>,N>;
// Independent, literal full-word BFS. No edge-to-shop lower bound and no
// equivalence between two different strings.
pair<int,unsigned> reference(const Graph& g,const array<bool,N>& red,const Inventory& inv,int from,int at,int cap){
  using Pose=tuple<int,int,string>;
  vector<Pose> level{{from,at,""}};
  for(int d=1;d<=cap;++d){
    set<Pose> next;
    unsigned mask=0;
    for(auto& [u,v,w]:level)for(int x:g[v])if(x!=u){
      if(x>=K)next.emplace(v,x,w+(red[x]?"R":"W"));
      else if(!inv[x].count(w))mask|=1u<<x;
    }
    if(mask)return {d,mask};
    level.assign(next.begin(),next.end());
    if(level.empty())break;
  }
  return {FixedOracle::BIG,0};
}
void replay(const Graph& g,const array<bool,N>& red,const Inventory& inv,
            int prev,int at,const FixedOracle::Query& r){
  uint64_t word=1;string w;
  for(int i=0;i<r.len;++i){
    int x=r.path[i];
    assert(x!=prev&&find(g[at].begin(),g[at].end(),x)!=g[at].end());
    prev=at;at=x;
    if(i+1<r.len){
      assert(x>=K);word=2*word+red[x];w+=red[x]?'R':'W';
    }
  }
  assert(at<K&&word==r.word&&!inv[at].count(w)&&(r.shops>>at&1u));
}
int main(){
  mt19937 rng(6081429);
  long long checks=0,shortcuts=0,naive=0,esc=0,novel=0,nohit=0,novel_transactions=0,truncated=0;
  for(int i=0;i<1800;++i){
    Graph g;
    vector<int> nodes{0,1};int nn=4+rng()%8;
    for(int t=2;t<nn;++t)nodes.push_back(10+t-2);
    shuffle(nodes.begin(),nodes.end(),rng);
    auto join=[&](int a,int b){
      if(a!=b&&find(g[a].begin(),g[a].end(),b)==g[a].end()){
        g[a].push_back(b);g[b].push_back(a);
      }
    };
    for(int j=0;j<nn;++j)join(nodes[j],nodes[(j+1)%nn]);
    for(int j=0;j<nn/2;++j)join(nodes[rng()%nn],nodes[rng()%nn]);
    FixedOracle oracle;oracle.prepare(g);
    array<bool,N> red{};
    for(int v:nodes)red[v]=rng()&1;
    Inventory inv{};
    NovelTrie trie;
    auto add=[&](int shop,const string& w){trie.add(w,shop);inv[shop].insert(w);};
    for(int j=0;j<int(rng()%28);++j){
      int shop=rng()%2,u=-1,v=shop;
      string w="";
      for(int k=0;k<16;++k){
        vector<int> next;
        for(int x:g[v])if(x!=u)next.push_back(x);
        u=v;v=next[rng()%next.size()];
        if(v<K){add(v,w);break;}
        w+=red[v]?'R':'W';
      }
    }
    int at=rng()%2,prev=(rng()&3)?g[at][rng()%g[at].size()]:-1;
    int cap=rng()%11;
    auto compare=[&](int begin,int from,int remain){
      auto q=oracle.solve(from,begin,red,trie,remain,100000);
      auto r=oracle.solve(from,begin,red,trie,remain,100000,false);
      auto truth=reference(g,red,inv,from,begin,remain);
      assert(q.exact&&r.exact&&q.len==r.len&&q.shops==r.shops);
      assert(q.len==truth.first&&q.shops==truth.second);
      if(q.len<FixedOracle::BIG){
        replay(g,red,inv,from,begin,q);replay(g,red,inv,from,begin,r);++novel;
      }else ++nohit;
      auto z=oracle.solve(from,begin,red,trie,remain,rng()%6);
      if(z.len<FixedOracle::BIG)replay(g,red,inv,from,begin,z);
      if(z.exact)assert(z.len==truth.first&&z.shops==truth.second);
      else ++truncated;
      ++checks;shortcuts+=q.checks;naive+=r.checks;esc+=q.shortcut;
    };
    compare(at,prev,cap);
    string w;
    for(int j=0,jj=rng()%12;j<jj;++j)w+=rng()%2?'R':'W';
    int s=rng()%2,x=nodes[rng()%nn];
    bool already=inv[s].count(w);
    auto bookmark=trie.temporary(w,s);
    auto old=red[x];if(x>=K)red[x]=true;
    inv[s].insert(w);
    compare(at,prev,cap);
    ++novel_transactions;
    trie.undo(bookmark);red[x]=old;
    if(!already)inv[s].erase(w);
    assert(trie.nodes.size()==bookmark.size);
    compare(at,prev,cap);
  }
  cout<<"graphs=1800 checks="<<checks<<" novel="<<novel<<" no_hit="<<nohit
      <<" early_abort="<<truncated<<" transaction="<<novel_transactions
      <<" edge_shortcut="<<shortcuts<<" edge_no_shortcut="<<naive<<" completions="<<esc<<'\n';
}
