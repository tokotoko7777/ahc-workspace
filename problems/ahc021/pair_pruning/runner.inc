#ifndef AHC021_ARM
#define AHC021_ARM 3
#endif
#ifndef AHC021_NO_MAIN
int main(){
  std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
  using pair_pruning::Clock; using pair_pruning::Swap;
  using Board=std::array<int,CELL_COUNT>;
  const auto start=Clock::now();
  auto at=[&](int ms){return start+std::chrono::milliseconds(ms);};
  Board input{},mirror{};
  for(int& x:input)if(!(std::cin>>x))return 1;
  const PyramidProblem p;
  std::vector<Swap> edges;
  for(int r=0;r+1<N;++r)for(int c=0;c<=r;++c)
    for(int d=0;d<2;++d)edges.push_back({p.id(r,c),p.id(r+1,c+d)});
  const pair_pruning::Order order(CELL_COUNT,edges);
  std::array<int,CELL_COUNT> rev{};
  for(int i=0;i<CELL_COUNT;++i){
    rev[i]=p.id(p.row[i],p.row[i]-p.column[i]);mirror[rev[i]]=input[i];
  }
  struct Plan{std::vector<Swap> seq; Board last{}; int raw=0; uint64_t hash=1469598103934665603ULL;};
  int runs=0;
  pair_pruning::Stats stats;
  auto run=[&](int width,bool reflected,Clock::time_point stop){
    auto r=solve_case(reflected?mirror:input,width,stop);
    ++runs;
    Plan q;
    q.seq.reserve(r.operations);
    for(const auto& route:r.answer)for(std::size_t j=1;j<route.path.size();++j){
      int a=route.path[j-1],b=route.path[j];
      if(reflected){a=rev[a];b=rev[b];}
      q.seq.push_back({a,b});q.hash=(q.hash^(uint64_t(a)*CELL_COUNT+b))*1099511628211ULL;
    }
    q.raw=int(q.seq.size());
    q.last=pair_pruning::replay(input,q.seq);
    if(!order.valid(q.last))throw std::runtime_error("beam not complete");
    return q;
  };
  auto single=[&](Plan& q,Clock::time_point stop){
    pair_pruning::singles(order,input,q.last,q.seq,std::min(stop,Clock::now()+std::chrono::milliseconds(90)),stats);
  };
  Plan current=run(1,false,Clock::time_point::max());
  const auto t0=Clock::now();
  bool full=true;
  try {
    auto q=run(AHC021_BEAM_WIDTH,false,at(1660));
    if(q.seq.size()<=current.seq.size())current=std::move(q);
  }catch(const BudgetReached&){full=false;}
  double warm_ms=std::chrono::duration<double,std::milli>(Clock::now()-t0).count();
  const int warm_raw=current.raw;
  const auto warm_hash=current.hash;
  single(current,at(1750));
  const int warm_one=current.seq.size();
  int mirrored=0,extra=0;
  if constexpr(AHC021_ARM>=2){
    const auto limit=at(AHC021_ARM==3?1740:1780);
    auto alternate=[&](int width,bool reflect){
      try{
        auto q=run(width,reflect,limit);
        single(q,limit);
        if(q.seq.size()<current.seq.size())current=std::move(q);
        return true;
      }catch(const BudgetReached&){return false;}
    };
    if(full&&Clock::now()+std::chrono::milliseconds(45)<limit)
      mirrored=alternate(AHC021_BEAM_WIDTH,true);
    if(mirrored){
      const double left=std::chrono::duration<double,std::milli>(limit-Clock::now()).count();
      int width=std::clamp(int(.80*left*AHC021_BEAM_WIDTH/std::max(15.,warm_ms)),0,56);
      if(width>=5&&alternate(width,false))extra=width;
    }
  }
  const int before=current.seq.size();
  const auto h=current.hash;
  const auto polish_start=Clock::now();
  if constexpr(AHC021_ARM&1)
    pair_pruning::polish(order,input,current.last,current.seq,
                         std::min(at(1780),polish_start+std::chrono::milliseconds(40)),stats);
  const auto polish_end=Clock::now();
  if(pair_pruning::replay(input,current.seq)!=current.last||!order.valid(current.last))
    throw std::runtime_error("final replay disagreed");
#ifdef AHC021_STATS
  std::cerr<<warm_hash<<' '<<warm_raw<<' '<<warm_one<<' '<<full<<' '<<runs<<' '
           <<mirrored<<' '<<extra<<' '<<h<<' '<<before<<' '
           <<stats.pairs<<' '<<stats.disjoint<<' '<<stats.equal_final<<' '<<stats.late_singles<<' '
           <<stats.scans<<' '<<stats.swept<<' '<<stats.candidates<<' '<<stats.blocked<<' '
           <<stats.local_tests<<' '<<stats.audits<<' '<<stats.capped<<' '
           <<std::chrono::duration_cast<std::chrono::microseconds>(polish_end-polish_start).count()<<'\n';
#endif
  std::cout<<current.seq.size()<<'\n';
  for(auto [a,b]:current.seq)
    std::cout<<p.row[a]<<' '<<p.column[a]<<' '<<p.row[b]<<' '<<p.column[b]<<'\n';
}
#endif
