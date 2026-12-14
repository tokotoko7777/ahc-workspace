#ifndef AHC010_SWITCH_UNION
#define AHC010_SWITCH_UNION 1
#endif
#ifndef AHC010_LIMIT_MS
#define AHC010_LIMIT_MS 1810
#endif
struct Found {
  array<int,N> champion{}, raw{};
  int l=0, raw_l=0, flips=0, iters=0, accepted=0;
};
template<bool Fuse>
Found optimize(Board& b,Clock::time_point stop,uint32_t seed) {
  Meter meter;
  mt19937 rng(seed);
  Found best{b.rotation,b.rotation};
  double best_val=-1e100;
  auto begin=Clock::now();
  constexpr int restarts=3;
  auto record=[&](double v,int closed){
    if(meter.actual>best.raw_l){
      best.raw=b.rotation;best.raw_l=meter.actual;
    }
    if(closed>best.l || (closed==best.l && v>best_val)){
      best.l=closed;best_val=v;best.champion=meter.materialize(b);best.flips=meter.flips;
    }
  };
  for(int restart=0;restart<restarts;++restart) {
    auto stage_start=Clock::now();
    if(stage_start>=stop)break;
    auto stage_stop=begin+(stop-begin)*(restart+1)/restarts;
    for(int i=0;i<N;++i)b.store(i,rng()%b.period[i]);
    for(int i=0;i<N;++i)b.build_links(i);
    auto [current,l]=meter.evaluate<Fuse>(b);
    record(current,l);
    double temp=6.;
    for(int it=0;;++it) {
      if((it&31)==0){
        auto t=Clock::now();
        if(t>=stage_stop)break;
        double ratio=double((t-stage_start).count())/(stage_stop-stage_start).count();
        temp=6.*pow(.045,min(1.,ratio));
      }
      int u=rng()%N,v=-1,a,z=-1;
      if(rng()%100<48){
        int d=rng()%4;v=b.adj[u][d];
        if(v<0)continue;
        a=b.supports(u,d,rng);z=b.supports(v,d^2,rng);
      }else a=(b.rotation[u]+1+rng()%(b.period[u]-1))%b.period[u];
      int old_u=b.rotation[u],old_v=v<0?-1:b.rotation[v];
      if(a==old_u && (v<0||z==old_v))continue;
      b.store(u,a); if(v>=0)b.store(v,z);
      b.refresh(u); if(v>=0)b.refresh(v);
      auto [q,loop]=meter.evaluate<Fuse>(b);
      ++best.iters;
      if(q>=current || generate_canonical<double,32>(rng)<exp((q-current)/temp)){
        ++best.accepted;current=q;record(q,loop);
      }else{
        b.store(u,old_u);if(v>=0)b.store(v,old_v);
        b.refresh(u);if(v>=0)b.refresh(v);
      }
    }
  }
  return best;
}

// Actual full-board score after combining two independently feasible halves.
// A crossing-boundary cycle need not match the construction-side potential.
using Layout=array<int,N>;
array<int,2> exact_full(const array<Board,2>& b,const Layout& left,const Layout& right) {
  constexpr int C=2*W;
  array<int,H*C> tile;
  for(int i=0;i<H*C;++i){
    int r=i/C,c=i%C,h=c/W,j=r*W+c%W;
    int v=b[h].input[j],k=(h?right:left)[j];
    while(k--)v=rotate_tile[v];
    tile[i]=v;
  }
  array<unsigned char,H*C*4> seen{};
  array<int,2> lens{};
  for(int v=0;v<H*C;++v)for(int d=0;d<4;++d) {
    if(seen[4*v+d])continue;
    int u=v,j=d,n=0;
    while(u>=0 && !seen[4*u+j]){
      seen[4*u+j]=1;
      int z=to[tile[u]][j];
      if(z<0){u=-1;break;}
      int r=u/C+dr[z],c=u%C+dc[z];
      if(r<0||r>=H||c<0||c>=C){u=-1;break;}
      ++n;u=r*C+c;j=z^2;
    }
    if(u==v && j==d && n>0){
      // The other direction of each cycle is a duplicate. Consume it now.
      int u=v,j=to[tile[v]][d];
      while(!seen[4*u+j]){
        seen[4*u+j]=1;
        int z=to[tile[u]][j];
        int r=u/C+dr[z],c=u%C+dc[z];
        u=r*C+c;j=z^2;
      }
      if(n>=lens[0])lens[1]=lens[0],lens[0]=n;
      else lens[1]=max(lens[1],n);
    }
  }
  return lens;
}

#ifndef AHC010_NO_MAIN
int main() {
  using namespace std;
  const auto start=Clock::now();
  ios::sync_with_stdio(false);cin.tie(nullptr);
  array<Board,2> b;
  for(int i=0;i<H;++i){
    string row;if(!(cin>>row))return 0;
    if(row.size()!=2*W || row.find_first_not_of("01234567")!=string::npos)return 1;
    for(int j=0;j<2*W;++j)b[j/W].input[i*W+j%W]=row[j]-'0';
  }
  for(auto& z:b)z.initialize();
  constexpr bool FUSE=AHC010_SWITCH_UNION!=0;
  auto left=optimize<FUSE>(b[0],start+chrono::milliseconds(AHC010_LIMIT_MS/2),1739);
  auto right=optimize<FUSE>(b[1],start+chrono::milliseconds(AHC010_LIMIT_MS),7181);
  auto pa=compare_patches(b[0],left.champion,left.l,start+chrono::milliseconds(AHC010_LIMIT_MS+50));
  auto pb=compare_patches(b[1],right.champion,right.l,start+chrono::milliseconds(AHC010_LIMIT_MS+100));
  array<const Layout*,3> la{&pa.joint,&left.champion,&left.raw},ra{&pb.joint,&right.champion,&right.raw};
  int ans=-1,ai=0,bi=0;
  array<int,2> lens{};
  for(int i=0;i<3;++i)for(int j=0;j<3;++j){
    auto q=exact_full(b,*la[i],*ra[j]);
    if(q[0]*q[1]>ans){
      ans=q[0]*q[1];ai=i;bi=j;lens=q;
    }
  }
  auto output=[&](ostream& out,const Layout& a,const Layout& b){
    for(int i=0;i<H;++i)for(const auto& p:{cref(a),cref(b)})
      for(int j=0;j<W;++j)out<<char('0'+p.get()[i*W+j]);
    out<<'\n';
  };
  output(cout,*la[ai],*ra[bi]);
  cerr<<"{\"fuse\":"<<FUSE<<",\"score\":"<<ans<<",\"L1\":"<<lens[0]<<",\"L2\":"<<lens[1]
      <<",\"left\":"<<left.l<<",\"right\":"<<right.l<<",\"raw_left\":"<<left.raw_l<<",\"raw_right\":"<<right.raw_l
      <<",\"best_flips_left\":"<<left.flips<<",\"best_flips_right\":"<<right.flips
      <<",\"iters_left\":"<<left.iters<<",\"iters_right\":"<<right.iters
      <<",\"accepted_left\":"<<left.accepted<<",\"accepted_right\":"<<right.accepted
      <<",\"patches_left\":"<<pa.patches<<",\"patches_right\":"<<pb.patches
      <<",\"patch_left\":"<<pa.joint_length<<",\"patch_right\":"<<pb.joint_length
      <<",\"pick_left\":"<<ai<<",\"pick_right\":"<<bi<<"}\n";
}
#endif
