#pragma GCC optimize("O3")
#define main original_solver_entry
#include "candidate.cpp"
#undef main
int replay(const Maker& p,const Layout& z){
  vector<int> gates(p.edges.size(),-1),s(p.area,-1);
  for(auto [e,k]:z.doors){assert(gates[e]<0);gates[e]=k;}
  for(auto [u,k]:z.switches){assert(s[u]<0);s[u]=k;}
  assert(int(z.doors.size())<=p.M);
  const int v=p.area;
  vector<int> d(v*(1<<p.K),-1);
  queue<int> q;q.push(0);d[0]=0;
  while(!q.empty()){
    int w=q.front();q.pop();const int p0=w%v,r=w/v;
    if(p0==p.dest)return d[w];
    auto push=[&](int u){if(d[u]<0)q.push(u),d[u]=d[w]+1;};
    for(auto [u,e]:p.adjacency[p0]){
       int c=gates[e];
       if(c<0 || ((r>>(c/2))&1)==(c&1))push(r*v+u);
    }
    if(s[p0]>=0)push((r^(1<<s[p0]))*v+p0);
  }
  return 0;
}
struct Synthetic{
  Maker x;int next=1;
  Synthetic(int k):x(){x.N=20;x.area=400;x.dest=399;x.K=k;x.M=50;x.adjacency.resize(400);}
  int add(int a,int b){
     int e=x.edges.size();
     x.edges.push_back({a,b});x.adjacency[a].push_back({b,e});x.adjacency[b].push_back({a,e});
     return e;
  }
  int path(int a,int l,int end=-1){
     for(int i=0;i<l;++i){
        int b=(i+1==l&&end>=0)?end:next++;
        add(a,b);a=b;
     }return a;
  }
};
int main(){
  uint32_t seed=67151289;RNG r{seed};int count=0,guard_count=0;
  for(int i=0;i<220;++i){
      int k=3+i%8;
      Synthetic g(k);
      vector<int> spine{0};
      for(int j=0;j<k+3;++j)spine.push_back(g.path(spine.back(),1));
      g.path(spine.back(),1,g.x.dest);
      for(int j=1;j<int(spine.size())-1;++j){
          g.path(spine[j],1+r.next()%8);
          if(r.next()%2)g.path(spine[j],1+r.next()%4);
      }
      vector<int> omitted;
      // A cut entirely beyond the first activated bridge is guarded by a
      // known lower bit even if it crosses multiple levels of the comb.
      if(i%3==1)omitted.push_back(g.add(spine[3],spine[5]));
      if(i%3==2)omitted.push_back(g.add(0,spine[4]));
      vector<bool> gone(g.x.edges.size());
      for(int e:omitted)gone[e]=true;
      for(int mode:{0,2}){
         auto p=g.x.comb(gone,mode);
         assert(p.bits>=min(k-1,8));
         assert(p.layout.steps==replay(g.x,p.layout));
         if(p.bits==k&&!omitted.empty())++guard_count;
         ++count;
      }
  }
  assert(guard_count>0);
  cout<<"comb parity-replay matches="<<count<<" nonempty static guarded max-bit witnesses="<<guard_count<<"\n";
}
