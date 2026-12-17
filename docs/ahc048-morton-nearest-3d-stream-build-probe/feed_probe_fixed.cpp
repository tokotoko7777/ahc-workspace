#pragma GCC optimize("O3")
// Fixed C++23 QA TU only. This executable has no clocks, official or speed mode.
#include "morton-feed-probe.hpp"
#include "pinned/unchanged-morton-nearest-3d.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <new>
#include <numeric>
#include <span>
#include <stdexcept>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

// Test-executable allocators only. Armed after preparing the fixtures.
// Other allocations proceed normally. The probe header has no fault branch.
static int fail_scalar_after=-1, fail_array_after=-1;
static unsigned injected_faults=0;
[[gnu::noinline]] static void* qa_alloc(std::size_t n,int& after) {
  if (after==0) { ++injected_faults; throw std::bad_alloc(); }
  if (after>0) --after;
  if (void* p=std::malloc(n?n:1)) return p;
  throw std::bad_alloc();
}
[[gnu::noinline]] void* operator new(std::size_t n) {return qa_alloc(n,fail_scalar_after);}
[[gnu::noinline]] void* operator new[](std::size_t n) {return qa_alloc(n,fail_array_after);}
[[gnu::noinline]] void operator delete(void* p) noexcept {std::free(p);}
[[gnu::noinline]] void operator delete[](void* p) noexcept {std::free(p);}
[[gnu::noinline]] void operator delete(void* p,std::size_t) noexcept {std::free(p);}
[[gnu::noinline]] void operator delete[](void* p,std::size_t) noexcept {std::free(p);}

namespace {
namespace p=ahc_feed_probe;
using Id=std::uint32_t;
using P=std::array<std::int32_t,3>;
using S128=__int128_t;
using U128=__uint128_t;
using Status=p::Morton3DStatus;
using Phase=p::Morton3DPhase;
using Step=p::MortonFeedVisit;
using Mode=p::MortonFeedMode;
using Event=p::MortonFeedEvent;
using Box=p::MortonFeedBounds;
constexpr Id none=std::numeric_limits<Id>::max();
constexpr auto L=std::numeric_limits<std::int32_t>::min(),H=std::numeric_limits<std::int32_t>::max();
constexpr auto C=p::Morton3DChecked64::low,D=p::Morton3DChecked64::high;
using Fast=p::MortonNearest3D<5,32,p::Morton3DChecked64>;
using Wide=p::MortonNearest3D<5,32,p::Morton3DFullInt32>;
using VFast=ahc::MortonNearest3D<5,32,ahc::Morton3DChecked64>;
using VWide=ahc::MortonNearest3D<5,32,ahc::Morton3DFullInt32>;
constexpr auto M=Mode::materialized_vector_shadow, S=Mode::separate_tmp_shadow, F=Mode::fused_tmp_shadow;

void need(bool t,const char* why) {
  if (!t) throw std::runtime_error(why);
}
struct Row { P point; Id rank,payload; };
struct Fixture {
  std::string_view name;
  std::vector<Row> rows;
  std::vector<Id> warm;
  std::vector<P> queries;
  std::vector<P> palette;
  Box bounds;
};
struct Stats {
  unsigned fixtures=0,wide_fixtures=0,queries_per_arm=0,old_v_readbacks=0,
           exact_visit_records=0,error_attempts=0,stop_attempts=0,allocation_attempts=0;
} stats;

Box exact_bounds(std::span<const Row> source) {
  need(!source.empty(),"empty oracle input");
  Box b{source[0].point,source[0].point};
  for (int j=0;j<3;++j) for (const Row& r:source) {
    b.lo[j]=std::min(b.lo[j],r.point[j]);
    b.hi[j]=std::max(b.hi[j],r.point[j]);
  }
  return b;
}
Fixture general(std::string_view name,std::vector<Row> r,std::vector<Id> hot,std::vector<P> q) {
  const auto box=exact_bounds(r);
  return {name,std::move(r),std::move(hot),std::move(q),{},box};
}
Box pure_q16(std::span<const P> pal) {
  need(!pal.empty(),"empty artificial palette");
  Box b{pal.front(),pal.front()};
  for (P pure:pal) for(int j=0;j<3;++j) {
    need(0<=pure[j]&&pure[j]<=100000,"artificial Q16 palette outside space");
    b.lo[j]=std::min(b.lo[j],pure[j]);
    b.hi[j]=std::max(b.hi[j],pure[j]);
  }
  for(int j=0;j<3;++j) {b.lo[j]*=16;b.hi[j]*=16;}
  return b;
}
// Independent reference enumerates ordered colour selections and cut
// positions. It does not use the routine passed as the producer below.
std::vector<Row> exhaustive_toy_recipes(std::span<const P> pal) {
  std::vector<Row> out;
  for(int size=1;size<=std::min<int>(3,pal.size());++size) {
    std::array<int,3> keys{};
    auto ordered=[&](auto&& self,int p0,int c0)->void {
      if(p0==size) {
        std::array<int,4> cuts{};
        cuts[size]=16;
        auto visit_split=[&](auto&& split,int i)->void {
          if(i==size) {
            P colour{};
            Id rank=static_cast<Id>(size);
            for(int j=0;j<3;++j) {
              const int w=j<size?cuts[j+1]-cuts[j]:0;
              const int k=j<size?keys[j]:0;
              rank=rank*1024U+Id(32*k+w);
              for(int ax=0;ax<3;++ax) if(j<size) colour[ax]+=w*pal[k][ax];
            }
            out.push_back({colour,rank,Id(1000000U+out.size()*19U)});
            return;
          }
          for(int at=cuts[i-1]+1;at<=16-size+i;++at) {
            cuts[i]=at;split(split,i+1);
          }
        };
        visit_split(visit_split,1);
        return;
      }
      const int limit=static_cast<int>(pal.size())-size+p0;
      for(int c=c0;c<=limit;++c) {
        keys[p0]=c;self(self,p0+1,c+1);
      }
    };
    ordered(ordered,0,0);
  }
  return out;
}
template<class Entry,class Sink>
bool emit_q16(std::span<const P> pal,Sink& out) {
  const int k=static_cast<int>(pal.size());
  auto calc=[&](int n,std::array<int,3> c,std::array<int,3> w) {
    P x{};
    Id rank=Id(n)<<30;
    for(int j=0;j<n;++j) {
      rank|=Id(c[j])<<(25-10*j);
      rank|=Id(w[j])<<(20-10*j);
      for(int a=0;a<3;++a) x[a]+=w[j]*pal[c[j]][a];
    }
    return out(Entry{x,rank});
  };
  for(int i=0;i<k;++i) if(!calc(1,{i,0,0},{16,0,0})) return false;
  for(int i=0;i<k;++i) for(int j=i+1;j<k;++j)
    for(int u=1;u<16;++u) if(!calc(2,{i,j,0},{u,16-u,0})) return false;
  for(int i=0;i<k;++i) for(int j=i+1;j<k;++j) for(int h=j+1;h<k;++h)
    for(int u=1;u+1<16;++u) for(int v=1;u+v<16;++v)
      if(!calc(3,{i,j,h},{u,v,16-u-v})) return false;
  return true;
}
Fixture q16(std::string_view name,std::vector<P> palette) {
  auto rows=exhaustive_toy_recipes(palette);
  const auto bound=pure_q16(palette);
  const auto oracle=exact_bounds(rows);
  need(oracle.lo==bound.lo&&oracle.hi==bound.hi,"Q16 pure extent not exact");
  std::vector<Id> warm(palette.size());
  std::iota(warm.begin(),warm.end(),Id{0});
  std::vector<P> qs{P{0,0,0},P{1600000,1600000,1600000},P{813280,190880,1185600},P{-1,-3,5}};
  for(std::size_t i=0;i<rows.size();i+=std::max<std::size_t>(1,rows.size()/30))
    qs.push_back(rows[i].point);
  return {name,std::move(rows),std::move(warm),std::move(qs),std::move(palette),bound};
}
template<class Entry>
auto producer_for(const Fixture& f) {
  return [&f](auto& offer)->bool {
    if(!f.palette.empty()) return emit_q16<Entry>(f.palette,offer);
    for(const Row& row:f.rows) if(!offer(Entry{row.point,row.rank})) return false;
    return true;
  };
}
using Key=std::tuple<U128,Id,Id>;
Key brute(std::span<const Row> rows,P q) {
  Key best{~U128{0},none,none};
  for(Id i=0;i<rows.size();++i) {
    S128 d=0;
    for(int j=0;j<3;++j) {
      const S128 dx=S128(q[j])-S128(rows[i].point[j]);
      d+=dx*dx;
    }
    best=std::min(best,Key{U128(d),rows[i].rank,i});
  }
  return best;
}
template<class Result>
void check_query(Result result,const Fixture& f,P q) {
  const auto [u,r,i]=brute(f.rows,q);
  need(result.hit.has_value()&&i<f.rows.size(),"missing query hit");
  need(U128(result.hit->d2)==u&&result.hit->rank==r&&result.hit->ordinal==i,
       "query does not match independent squared-distance/rank/ordinal");
  need(result.hit->p==f.rows[i].point,"ordinal point mismatch");
  need(f.rows[result.hit->ordinal].payload==f.rows[i].payload,"wrong caller payload");
}
Id independent_bin(P a,const Box& b) {
  Id code=0;
  for(int ax=0;ax<3;++ax) {
    const auto width=std::int64_t(b.hi[ax])-std::int64_t(b.lo[ax]);
    std::int64_t div=1;
    while(width/div>=32) div*=2;
    const auto cell=(std::int64_t(a[ax])-std::int64_t(b.lo[ax]))/div;
    need(0<=cell&&cell<32,"oracle cell outside range");
    for(int bit=0;bit<5;++bit)
      if((cell/(1<<bit))%2) code|=1U<<(3*bit+ax);
  }
  return code;
}
struct Listen {
  std::vector<Event>* log;
  bool* overflow;
  void operator()(Event x) noexcept {
    if(log->size()==log->capacity()) {*overflow=true;return;}
    log->push_back(x);
  }
};
void check_visits(std::span<const Event> log,const Fixture& f,Mode mode) {
  const auto n=f.rows.size();
  need(log.size()==4*n,"expected visit for every phase and source row");
  std::vector<Id> sorted(n),bin(n),pos(n);
  std::iota(sorted.begin(),sorted.end(),Id{0});
  for(Id i=0;i<n;++i) bin[i]=independent_bin(f.rows[i].point,f.bounds);
  std::sort(sorted.begin(),sorted.end(),[&](Id i,Id j) {return std::pair{bin[i],i}<std::pair{bin[j],j};});
  for(Id i=0;i<n;++i) pos[sorted[i]]=i;
  auto check=[&](std::size_t event,Step step,Id source,Id k,Id output) {
    const auto& e=log[event];
    need(e==Event{step,source,f.rows[source].point,f.rows[source].rank,k,output},
         "different emitted/count/shadow/scatter point or order");
    ++stats.exact_visit_records;
  };
  for(Id i=0;i<n;++i) {
    check(mode==F ? 2*i : i,Step::staged,i,none,none);
    check(mode==F ? 2*i+1 : n+i,Step::counted,i,bin[i],none);
    check(2*n+i,Step::shadowed,i,bin[i],none);
    check(3*n+i,Step::scattered,i,bin[i],pos[i]);
  }
}
template<Mode A,class Index>
void fixed_probe(const Fixture& f) {
  Index test;
  std::vector<Event> raw;
  raw.reserve(4*f.rows.size());
  bool overflow=false;
  const p::Morton3DOptions args{f.warm};
  const auto status=test.template rebuild_generated<A>(f.rows.size(),f.bounds,
        producer_for<typename Index::Entry>(f),args,p::Morton3DNoStop{},Listen{&raw,&overflow});
  need(status==Status::ok&&test.size()==f.rows.size()&&!overflow,"valid probe build rejected");
  check_visits(raw,f,A);
  for(P q:f.queries) {
    const auto got=test.nearest(q);
    need(got.status==Status::ok,"invalid exact probe query");
    check_query(got,f,q);
  }
}
template<class Index,class Previous>
void verify_fixture(const Fixture& f) {
  fixed_probe<M,Index>(f);fixed_probe<S,Index>(f);fixed_probe<F,Index>(f);
  Previous v;
  std::vector<typename Previous::Entry> rows;
  for(const Row& e:f.rows) rows.push_back({e.point,e.rank});
  need(v.rebuild(rows,ahc::Morton3DOptions{f.warm})==ahc::Morton3DStatus::ok,"untouched V build status");
  for(P q:f.queries) {
    const auto got=v.nearest(q);
    need(got.status==ahc::Morton3DStatus::ok,"untouched V query status");
    check_query(got,f,q);++stats.old_v_readbacks;
  }
  stats.queries_per_arm+=static_cast<unsigned>(f.queries.size());
  ++stats.fixtures;
  if constexpr(std::is_same_v<Index,Wide>) ++stats.wide_fixtures;
}
Fixture dense(std::size_t n) {
  std::vector<Row> r{{{-1000000,-1000000,-1000000},0,9991},{{1000000,1000000,1000000},1,9993}};
  for(Id i=0;i<n;++i) r.push_back({{std::int32_t(i%7),std::int32_t(i%11),std::int32_t(i%3)},i%6,100+i});
  std::vector<P> q;
  for(int i=-13;i<=23;++i) q.push_back({i,-2*i,i+4});
  return general("dominant tile",std::move(r),{1,0,1,n>1?3U:0U},std::move(q));
}
Fixture old_fixture() {
  return general("resident",{{{-301,-77,400},4,91919},{{909,67,400},4,92919}},
                 {1,0},{{0,0,0},{-301,-77,400},{-600000,1,0},{909,67,400},{300,4,400}});
}
template<Mode A>
void fixed_failures() {
  using E=Fast::Entry;
  Fast test;
  const auto old=old_fixture(),next=dense(93);
  need(test.template rebuild_generated<A>(old.rows.size(),old.bounds,producer_for<E>(old),{old.warm})
       ==Status::ok,"could not save old index");
  auto keep=[&]() {
    need(test.size()==old.rows.size(),"incorrect failed replacement size");
    for(P q:old.queries) check_query(test.nearest(q),old,q);
  };
  auto expect=[&](Status got,Status want) {
    need(got==want,"unexpected failure code");keep();++stats.error_attempts;
  };
  unsigned invoked=0;
  auto early=[&](auto&)->bool {++invoked;return true;};
  expect(test.template rebuild_generated<A>(0,next.bounds,early),Status::empty_stream_not_supported);
  expect(test.template rebuild_generated<A>(none,next.bounds,early),Status::too_many_points);
  expect(test.template rebuild_generated<A>(next.rows.size(),Box{{D,D,D},{C,C,C}},early),Status::invalid_presented_bounds);
  expect(test.template rebuild_generated<A>(next.rows.size(),Box{{C-1,0,0},{0,0,0}},early),Status::invalid_presented_bounds);
  const std::array<Id,1> warm_invalid{Id(next.rows.size())};
  expect(test.template rebuild_generated<A>(next.rows.size(),next.bounds,early,{warm_invalid}),
         Status::invalid_warm_ordinal);
  need(invoked==0,"preflight called producer for malformed certificate/length/warm");

  auto too_few=[&](auto& offer) {return offer(E{next.rows[0].point,0});};
  expect(test.template rebuild_generated<A>(next.rows.size(),next.bounds,too_few),Status::too_few_emitted);
  auto overflow=[&](auto& offer) {
    for(const auto& e:next.rows) if(!offer(E{e.point,e.rank})) return false;
    need(!offer(E{next.rows[0].point,0}),"excess row accepted");
    need(!offer(E{next.rows[0].point,0}),"excess row not sticky");
    return true;
  };
  expect(test.template rebuild_generated<A>(next.rows.size(),next.bounds,overflow),Status::too_many_emitted);
  Box loose=next.bounds; --loose.lo[0];
  expect(test.template rebuild_generated<A>(next.rows.size(),loose,producer_for<E>(next)),
         Status::shadow_bounds_mismatch);
  Box tight=next.bounds; ++tight.lo[0];
  std::vector<Event> trace;trace.reserve(8);bool over=false;
  auto swallow=[&](auto& offer)->bool {
    need(!offer(E{next.rows[0].point,next.rows[0].rank}),"too narrow certificate was trusted");
    need(!offer(E{next.rows[1].point,next.rows[1].rank}),"outside box failure not sticky");
    throw std::bad_alloc(); // must not overwrite the earlier validation failure status
  };
  expect(test.template rebuild_generated<A>(next.rows.size(),tight,swallow,{},p::Morton3DNoStop{},
                                         Listen{&trace,&over}),Status::outside_presented_bounds);
  need(trace.empty()&&!over,"bad bounds reached staging or bin assignment");
  auto wrong_metric=[&](auto& offer) {return offer(E{{C-1,0,0},0});};
  expect(test.template rebuild_generated<A>(next.rows.size(),next.bounds,wrong_metric),
         Status::coordinate_out_of_range);
  auto producer_throws=[&](auto& offer)->bool {
    need(offer(E{next.rows[0].point,0}),"valid first input rejected");
    throw std::runtime_error("artificial producer failure");
  };
  expect(test.template rebuild_generated<A>(next.rows.size(),next.bounds,producer_throws),Status::producer_failure);
  auto producer_no=[&](auto& offer)->bool {
    need(producer_for<E>(next)(offer),"producer-declined fixture was not accepted");
    return false;
  };
  expect(test.template rebuild_generated<A>(next.rows.size(),next.bounds,producer_no),Status::producer_failure);
  auto producer_alloc=[&](auto& offer)->bool {
    if(!offer(E{next.rows[0].point,0})) return false;
    throw std::bad_alloc();
  };
  expect(test.template rebuild_generated<A>(next.rows.size(),next.bounds,producer_alloc),Status::allocation_failure);

  for(auto where:{Phase::build_start,Phase::bounds,Phase::initialize,Phase::generate,Phase::count,Phase::shadow,
                  Phase::prefix,Phase::scatter,Phase::tiles,Phase::merge,Phase::publish}) {
    bool seen=false;
    auto stop=[&](p::Morton3DProgress x) noexcept {
      if(x.phase!=where) return false;
      seen=true;return true;
    };
    const auto got=test.template rebuild_generated<A>(next.rows.size(),next.bounds,
                   producer_for<E>(next),{next.warm},stop);
    need(got==Status::stopped&&seen,"stop missing boundary");keep();++stats.stop_attempts;
  }
  // Second polls in actual >256-point work, not stage entry.
  const auto larger=dense(513);
  auto mid_phase=[&](Phase where) {
    unsigned polls=0;
    auto mid=[&](p::Morton3DProgress x) noexcept {return x.phase==where && ++polls==2;};
    const auto got=test.template rebuild_generated<A>(larger.rows.size(),larger.bounds,
                  producer_for<E>(larger),{larger.warm},mid);
    need(got==Status::stopped&&polls==2,"middle stop missing");keep();++stats.stop_attempts;
  };
  mid_phase(Phase::shadow);
  // Global 256-step polling can land only on one of two interleaved labels.
  // Check distinct count and generate mid-stage in sequential arms, and
  // in every arm force a real in-producer stop regardless of the label.
  if constexpr (A!=F) {mid_phase(Phase::generate);mid_phase(Phase::count);}
  unsigned in_offer_polls=0;
  bool in_producer=false;
  auto ignore=[&](auto& offer) {
    in_producer=true;
    for(const Row& r:larger.rows) static_cast<void>(offer(E{r.point,r.rank}));
    in_producer=false;
    return true;
  };
  auto stop_in_offer=[&](p::Morton3DProgress x) noexcept {
    if(in_producer && (x.phase==Phase::generate || x.phase==Phase::count)) {
      ++in_offer_polls;
      return true;
    }
    return false;
  };
  const auto stopped=test.template rebuild_generated<A>(larger.rows.size(),larger.bounds,
                    ignore,{larger.warm},stop_in_offer);
  need(stopped==Status::stopped&&in_offer_polls==1,"ignoring emitter cancellation incorrectly published");
  keep();++stats.stop_attempts;
  const int count_expected=A==M?7:8; // six common arrays, optional tmp, and nonempty tile
  for(int ordinal=0;ordinal<count_expected;++ordinal) {
    const auto old_number=injected_faults;
    fail_array_after=ordinal;
    const auto got=test.template rebuild_generated<A>(next.rows.size(),next.bounds,producer_for<E>(next),{next.warm});
    fail_array_after=-1;
    need(got==Status::allocation_failure&&injected_faults==old_number+1,"array allocation failure not atomic");
    keep();++stats.allocation_attempts;
  }
  if constexpr(A==M) {
    const auto old_number=injected_faults;
    fail_scalar_after=0;
    const auto got=test.template rebuild_generated<A>(next.rows.size(),next.bounds,producer_for<E>(next),{next.warm});
    fail_scalar_after=-1;
    need(got==Status::allocation_failure&&injected_faults==old_number+1,"vector allocation failure not atomic");
    keep();++stats.allocation_attempts;
  }
  need(test.template rebuild_generated<A>(next.rows.size(),next.bounds,producer_for<E>(next),{next.warm})==Status::ok,
       "no valid replacement after all failures");
  for(P q:next.queries) check_query(test.nearest(q),next,q);
}
} // namespace

int main(int argc,char** argv) {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  try {
    need(argc==2&&std::string_view(argv[1])=="--fixed-qa-only","only --fixed-qa-only is available; no timing");
    verify_fixture<Fast,VFast>(q16("pure",{{0,100000,0}}));
    verify_fixture<Fast,VFast>(q16("coincident Q16",{{70000,50000,20000},{70000,50000,20000},{70000,50000,20000}}));
    verify_fixture<Fast,VFast>(q16("Q16 corners",{{0,100000,0},{100000,0,100000},{9315,8,83919},{7,436,4171}}));
    verify_fixture<Fast,VFast>(q16("slim Q16",{{4,5,6},{4361,4363,4369},{12888,12898,12908},
                                             {67354,67361,67357},{88990,88998,89007}}));
    verify_fixture<Fast,VFast>(general("full rank and same distance",{{{-7,0,0},none,11},{{7,0,0},none,22},
                                             {{0,-7,0},none,33},{{-7,0,0},none,44}},
                                             {3,1,1},{{0,0,0},{-7,0,0},{7,0,0},{0,1,0}}));
    std::vector<Row> duplicates;
    for(Id i=0;i<44;++i) duplicates.push_back({{4,-5,7},none,901+i});
    verify_fixture<Fast,VFast>(general("all same max rank",std::move(duplicates),{43,42},{{4,-5,7},{3,-4,7},{D,C,D}}));
    for(std::size_t n:{1U,31U,32U,33U,64U,65U,99U}) verify_fixture<Fast,VFast>(dense(n));
    verify_fixture<Fast,VFast>(general("unsigned64 distance",{{{C,C,C},5,9}},{0},{{D,D,D},{C,C,C},{D,C,D}}));
    verify_fixture<Fast,VFast>(general("checked64 both ends with zero span",{{{C,0,0},none,10},{{D,0,0},none,12}},
                                             {1,0},{{D,C,D},{C,D,C},{-1,0,0},{0,0,0}}));
    verify_fixture<Wide,VWide>(general("full128 distance",{{{L,L,L},none,9999}}, {},
                                             {{H,H,H},{L,L,L},{H,L,H}}));
    verify_fixture<Wide,VWide>(general("full128 both ends",{{{L,L,L},none,11},{{H,H,H},none,12},
                                             {{L,H,L},1,21},{{H,L,H},1,22},{{L,L,L},none,13}},
                                             {4,3,2},{{H,H,H},{L,L,L},{L,H,H},{H,L,L},{0,0,0},{1,-1,0}}));
    fixed_failures<M>();fixed_failures<S>();fixed_failures<F>();
    std::cout<<"fixed artificial QA only"<<'\n'
             <<"fixtures "<<stats.fixtures<<'\n'<<"wide_fixtures "<<stats.wide_fixtures<<'\n'
             <<"queries_per_M_S_F_and_V "<<stats.queries_per_arm<<'\n'
             <<"unchanged_V_readbacks "<<stats.old_v_readbacks<<'\n'
             <<"exact_event_rows_M_S_F "<<stats.exact_visit_records<<'\n'
             <<"failure_and_old_retained "<<stats.error_attempts<<'\n'
             <<"stop_and_old_retained "<<stats.stop_attempts<<'\n'
             <<"allocation_fault_and_old_retained "<<stats.allocation_attempts<<'\n';
    return 0;
  } catch(const std::exception& e) {
    std::cerr<<"fixed QA failed: "<<e.what()<<'\n';
    return 1;
  }
}
