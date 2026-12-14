#define AHC020_NO_MAIN
#include "twig.cpp"
int main(){
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  Instance in{};
  in.initialize();in.shortest_paths();
  mt19937 rng(53495272);
  vector<unsigned char> scratch;
  vector<int> p(in.n);
  for(int t=0;t<64;++t){
    int activated=1+rng()%92;
    for(int j=0;j<in.n;++j)p[j]=rng()%100<activated?1+rng()%5000:0;
    vector<int> fallback;
    Int base=in.mst(p,scratch,&fallback);
    auto a=legacy_steiner(in,p,fallback,base,Clock::time_point::max());
    auto b=steiner(in,p,fallback,base,Clock::time_point::max());
    assert(a==b);
    Int sum=wire_cost(in,b);
    assert(sum<=base&&sum==fast_wire(in,p,base,nullptr));
    Dsu d(in.n);
    for(int e=0;e<in.m;++e)if(b[e])d.unite(in.edges[e].a,in.edges[e].b);
    for(int j=0;j<in.n;++j)if(p[j])assert(d.same(j,0));
  }
  cout<<"PASS 64 activation masks: same edge set and exact cost; root connectivity checked\n";
}
