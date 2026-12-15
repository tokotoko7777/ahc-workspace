// New: directed-edge continuation, and trie of already-delivered words.
// These states describe ONE future novel delivery, not complete beam states.
struct NovelTrie {
  struct Node {
    array<int,2> child{-1,-1};
    unsigned terminals=0;
  };
  vector<Node> nodes{1};
  void add(const string& word,int shop){
    int v=0;
    for(char c:word){
      int b=c=='R',u=nodes[v].child[b];
      if(u<0){u=nodes.size();nodes[v].child[b]=u;nodes.emplace_back();}
      v=u;
    }
    nodes[v].terminals|=1u<<shop;
  }
  struct Undo {size_t size;int link=-1,bit=-1,leaf=0;unsigned old=0;};
  Undo temporary(const string& word,int shop){
    Undo ans{nodes.size()};
    int v=0;
    for(char c:word){
      int b=c=='R',u=nodes[v].child[b];
      if(u<0){
        if(ans.link<0)ans.link=v,ans.bit=b;
        u=nodes.size();nodes[v].child[b]=u;nodes.emplace_back();
      }
      v=u;
    }
    ans.leaf=v;ans.old=nodes[v].terminals;
    nodes[v].terminals|=1u<<shop;
    return ans;
  }
  void undo(Undo a){
    nodes[a.leaf].terminals=a.old;
    if(a.link>=0){nodes[a.link].child[a.bit]=-1;nodes.resize(a.size);}
  }
  int into(int v,int b) const {return nodes[v].child[b];}
  bool seen(int v,int shop)const{return v>=0&&(nodes[v].terminals>>shop&1u);}
};
struct FixedOracle {
  static constexpr int BIG=30000;
  struct Arc {
    int u,v,dist=BIG,via=-1;
    unsigned shops=0;
    vector<int> next;
  };
  struct Query {
    int len=BIG,checks=0,unique=0,shortcut=0;
    int pops=0,duplicates=0,maxq=0;
    unsigned shops=0;
    bool exact=true;
    uint64_t word=1;
    array<uint8_t,DEPTH> path{};
  };
  struct QNode {int arc,trie,parent,depth;uint64_t word;};
  vector<Arc> arcs;
  array<vector<int>,N> outgoing;
  array<array<int,N>,N> id;
  vector<QNode> pending;
  vector<uint32_t> seen;
  uint32_t generation=0;
  void prepare(const array<vector<int>,N>& g){
    arcs.clear();
    for(int u=0;u<N;++u){
      outgoing[u].clear();id[u].fill(-1);
      for(int v:g[u]){
        id[u][v]=arcs.size();outgoing[u].push_back(arcs.size());
        arcs.push_back({u,v});
      }
    }
    vector<int> q;
    for(int e=0;e<int(arcs.size());++e){
      auto& a=arcs[e];
      if(a.v<K){a.dist=0;a.shops=1u<<a.v;q.push_back(e);continue;}
      for(int f:outgoing[a.v])if(arcs[f].v!=a.u)a.next.push_back(f);
    }
    for(int h=0;h<int(q.size());++h){
      int f=q[h];auto& a=arcs[f];
      if(a.u<K)continue;  // A macro ends immediately at any shop.
      for(int z:g[a.u]){
        if(z==a.v)continue;
        auto& b=arcs[id[z][a.u]];
        if(b.dist>a.dist+1){
          b.dist=a.dist+1;b.via=f;q.push_back(id[z][a.u]);
        }
        if(b.dist==a.dist+1)b.shops|=a.shops;
      }
    }
    pending.reserve(4096);
  }
  Query solve(int prev,int start,const array<bool,N>& red,const NovelTrie& stock,int cap,int budget,bool reverse=true){
    Query out;
    pending.clear();
    if(++generation==0){fill(seen.begin(),seen.end(),0);generation=1;}
    // One row per reachable trie node + escape. Seen is not shared across
    // queries (palettes and inventories may have changed).
    size_t required=(stock.nodes.size()+1)*arcs.size();
    if(seen.size()<required)seen.resize(required);
    auto add=[&](int parent,int e,int node,int depth,uint64_t bits){
      if(depth>cap||depth+arcs[e].dist>min(cap,out.len))return;
      size_t i=size_t(node+1)*arcs.size()+e;
      if(seen[i]==generation){++out.duplicates;return;}
      seen[i]=generation;
      pending.push_back({e,node,parent,depth,bits});
      ++out.unique;
    };
    auto complete=[&](int qi,int d,unsigned shops,uint64_t bits,bool escaped){
      const auto a=pending[qi];
      if(d>out.len)return;
      if(d<out.len){
        out.len=d;out.shops=0;int x=qi,i=a.depth;
        while(x>=0){auto z=pending[x];out.path[--i]=arcs[z.arc].v;x=z.parent;}
        out.word=bits;
        if(escaped){
          int f=arcs[a.arc].via;
          for(int j=a.depth;j<d;++j){
            assert(f>=0);int v=arcs[f].v;
            out.path[j]=v;
            if(v>=K)out.word=out.word*2+red[v];
            f=arcs[f].via;
          }
        }
      }
      out.shops|=shops;
    };
    for(int e:outgoing[start]){
      const auto& a=arcs[e];if(a.v==prev)continue;
      if(out.checks>=budget){out.exact=false;return out;}
      ++out.checks;
      add(-1,e,a.v<K?0:stock.into(0,red[a.v]),1,a.v<K?1:2+red[a.v]);
    }
    for(int h=0;h<int(pending.size());++h){
      auto p=pending[h];const auto& a=arcs[p.arc];
      out.maxq=max(out.maxq,int(pending.size())-h);
      if(p.depth>out.len)break;
      if(a.v<K){
        if(!stock.seen(p.trie,a.v))complete(h,p.depth,1u<<a.v,p.word,false);
      }else if(p.depth+a.dist<=min(cap,out.len)){
        if(p.trie<0&&reverse){
          ++out.shortcut;
          complete(h,p.depth+a.dist,a.shops,p.word,true);
          continue;
        }
        ++out.pops;
        for(int e:a.next){
          if(out.checks>=budget){out.exact=false;return out;}
          ++out.checks;
          int v=arcs[e].v,node=p.trie;
          if(v>=K&&node>=0)node=stock.into(node,red[v]);
          add(h,e,node,p.depth+1,v<K?p.word:2*p.word+red[v]);
        }
      }
    }
    return out;
  }
};
