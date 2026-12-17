#pragma GCC optimize("O3")
#include "library/morton-nearest-3d.hpp"

#include <array>
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <new>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

// Only this test executable replaces array new. The header has no test switch.
static int fail_array_after = -1;
static int blocked_allocations = 0;
[[gnu::noinline]] void* operator new[](std::size_t n) {
  if (fail_array_after==0) {
    ++blocked_allocations;
    throw std::bad_alloc();
  }
  if (fail_array_after>0) --fail_array_after;
  if (void* p=std::malloc(n?n:1)) return p;
  throw std::bad_alloc();
}
[[gnu::noinline]] void operator delete[](void* p) noexcept {std::free(p);}
[[gnu::noinline]] void operator delete[](void* p,std::size_t) noexcept {std::free(p);}

namespace {
using ahc::Morton3DStatus; using ahc::Morton3DOptions;
using ahc::Morton3DPhase;  using ahc::Morton3DProgress;
using P=std::array<std::int32_t,3>;
using U=unsigned __int128;
using Wide=ahc::MortonNearest3D<5,32,ahc::Morton3DFullInt32>;
using Fast=ahc::MortonNearest3D<5,32,ahc::Morton3DChecked64>;
using WideSmall=ahc::MortonNearest3D<1,16,ahc::Morton3DFullInt32>;
using FastSmall=ahc::MortonNearest3D<1,16,ahc::Morton3DChecked64>;

void require(bool condition, const char* message) {
  if (!condition) throw std::runtime_error(message);
}
unsigned long long checked_queries=0, bad_bounds=0, independent_modes=0;
unsigned long long cancelled_builds=0,cancelled_queries=0, allocation_checks=0;
constexpr std::int32_t L=std::numeric_limits<std::int32_t>::min();
constexpr std::int32_t H=std::numeric_limits<std::int32_t>::max();
constexpr std::uint32_t maxrank=std::numeric_limits<std::uint32_t>::max();

struct OracleHit { U d2; std::uint32_t rank; std::size_t id; };
template <class List>
std::optional<OracleHit> oracle(const List& list,const P& goal) {
  std::optional<OracleHit> best;
  for (std::size_t i=0;i<list.size();++i) {
    // Independent arithmetic: promote difference AND multiplication to signed
    // wide space, unlike the candidate's per-axis uint64 product.
    U d=0;
    for (unsigned j=0;j<3;++j) {
      const __int128 a=static_cast<__int128>(list[i].p[j])-static_cast<__int128>(goal[j]);
      d+=static_cast<U>(a*a);
    }
    const std::uint32_t r=list[i].rank;
    if (!best || d<best->d2 ||
        (d==best->d2 && (r<best->rank || (r==best->rank && i<best->id))))
      best=OracleHit{d,r,i};
  }
  return best;
}
template<class Index,class List>
void compare(const Index& a, const List& points, P q) {
  const auto b=oracle(points,q);
  const auto r=a.nearest(q);
  if (!b) require(r.status==Morton3DStatus::empty&&!r.hit,"empty returns a hit or stop status");
  else {
    require(r.status==Morton3DStatus::ok&&r.hit.has_value(),"nonempty exact query has no hit");
    require(U(r.hit->d2)==b->d2&&r.hit->rank==b->rank&&r.hit->ordinal==b->id,
            "brute distance/rank/ordinal mismatch");
    require(r.hit->p==points[b->id].p,"returned coordinates from the wrong ordinal");
  }
  ++checked_queries;
}
template<class Entry,class List>
std::vector<Entry> repack(const List& x) {
  std::vector<Entry> a;
  for (auto& p:x) a.push_back({p.p,p.rank});
  return a;
}
template<class IDX, class List>
void build(IDX& index, const List& source, Morton3DOptions opt={}) {
  require(index.rebuild(source,opt)==Morton3DStatus::ok,"unexpected build failure");
  require(index.size()==source.size(),"build published wrong source size");
}

void small_cube_ties() {
  std::vector<P> cube;
  for(int x=-1;x<=1;++x) for(int y=-1;y<=1;++y) for(int z=-1;z<=1;++z)
    cube.push_back({x,y,z});
  const std::array<std::uint32_t,2> warm{1,1};
  for(std::size_t i=0;i<cube.size();++i) for(std::size_t j=0;j<cube.size();++j) {
    const auto tail=(i+j)%3;
    const std::uint32_t p=tail==0?maxrank:tail==1?0U:7U;
    const std::uint32_t q=tail==0?maxrank:tail==1?7U:0U;
    const std::array<WideSmall::Entry,2> x{{{cube[i],p},{cube[j],q}}};
    const std::array<FastSmall::Entry,2> y{{{cube[i],p},{cube[j],q}}};
    WideSmall a; FastSmall b;
    build(a,x,{warm}); build(b,y,{warm});
    for(auto point:cube) {compare(a,x,point);compare(b,y,point);}
  }
}

void points_and_payloads() {
  const P center{0,0,0};
  const std::array<std::string_view,4> payloads{"first","same rank, slower tie","warm worse rank","far"};
  const std::array<Fast::Entry,4> x{{
      {{-2,0,0},3},{{2,0,0},3},{{0,2,0},4},{{1,2,0},0}
  }};
  Fast a;
  std::array<std::uint32_t,2> warm{2,1};
  build(a,x,{warm});
  compare(a,x,center);
  require(payloads[a.nearest(center).hit->ordinal]=="first","rank/ordinal confused with caller payload");
  const std::array<Wide::Entry,4> duplicate{{
    {{-4,5,6},maxrank},{{-4,5,6},maxrank},{{-4,5,6},maxrank},{{-4,5,6},maxrank}
  }};
  Wide b;
  build(b,duplicate,{warm});
  compare(b,duplicate,{L,H,L});
  require(payloads[b.nearest(center).hit->ordinal]=="first","equal coordinate and rank changed payload");
  std::vector<Fast::Entry> same(2'049,Fast::Entry{{7,-13,44},maxrank});
  same[2025].rank=1;
  same[2030].rank=1;
  build(a,same);
  compare(a,same,{8013,-420,10000});
  require(a.nearest({7,-13,44}).hit->ordinal==2025,"coincident AABB lost min (rank,id)");
  const std::array<Fast::Entry,1> single{{{{-10,11,12},maxrank}}};
  build(a,single);
  compare(a,single,{L/2,2,-17});

  // Input lifetime and move semantics do not alias the caller's entries.
  Fast kept;
  {
    auto copy=x;
    build(kept,copy,{warm});
    copy[0].p={32,2,4}; copy[0].rank=maxrank;
  }
  compare(kept,x,center);
  Fast moved(std::move(kept));
  compare(moved,x,center);
  require(kept.nearest(center).status==Morton3DStatus::empty,"moved-from root not empty");
  Fast move_assign;build(move_assign,single);
  move_assign=std::move(moved);
  compare(move_assign,x,center);
  require(moved.size()==0,"move assignment left live empty pointers");
}

void extreme_guards() {
  const P low{L,L,L}, high{H,H,H};
  const std::array<Wide::Entry,1> furthest{{{low,0}}};
  Wide a;
  build(a,furthest);
  compare(a,furthest,high);
  const U huge=a.nearest(high).hit->d2;
  require(huge>std::numeric_limits<std::uint64_t>::max(),"wide test did not exceed 64 bits");
  require(huge==U(3)*U(maxrank)*U(maxrank),"int32 endpoint squared sum");
  const std::array<Wide::Entry,4> wide{{{low,maxrank},{high,1},{{L,H,0},0},{{H,0,L},0}}};
  build(a,wide);
  for(P g: {low,high,P{L,H,L},P{H,L,H},P{0,0,0}}) compare(a,wide,g);

  using M=ahc::Morton3DChecked64;
  const P min_fast{M::low,M::low,M::low}, max_fast{M::high,M::high,M::high};
  const std::array<Fast::Entry,1> only{{{min_fast,7}}};
  Fast b;
  build(b,only);
  compare(b,only,max_fast);
  require(b.nearest(max_fast).hit->d2>std::uint64_t(std::numeric_limits<std::int64_t>::max()),
          "fast64 endpoint example didn't exercise unsigned64");
  for(std::int32_t invalid:{L,H,M::low-1,M::high+1}) {
    const P bad{0,invalid,0};
    const std::array<Fast::Entry,1> x{{{bad,0}}};
    require(b.rebuild(x)==Morton3DStatus::coordinate_out_of_range,"fast build silently truncated coordinates");
    auto r=b.nearest(bad);
    require(r.status==Morton3DStatus::coordinate_out_of_range&&!r.hit,"fast query silently saturated");
    compare(b,only,max_fast);
    bad_bounds+=2;
  }
  const std::array<std::uint32_t,1> invalid_warm{1};
  require(b.rebuild(only,{invalid_warm})==Morton3DStatus::invalid_warm_ordinal,"warm input isn't bounds-checked");
  compare(b,only,max_fast);
  const std::array<Fast::Entry,0> empty{};
  require(b.rebuild(empty,{invalid_warm})==Morton3DStatus::invalid_warm_ordinal,"nonexistent warm point in empty input");
  auto stop=[](auto) noexcept {return true;};
  require(b.rebuild(empty,{},stop)==Morton3DStatus::stopped,"empty rebuild disregarded build-start cancellation");
  compare(b,only,max_fast);
  build(b,empty);
  compare(b,empty,{0,0,0});
  auto r=b.nearest({0,0,0},stop);
  require(r.status==Morton3DStatus::empty&&!r.hit,"empty query confused with cancelled");
  require(Fast::layout_representable(200,2)&&!Fast::layout_representable(maxrank)&&
          !Fast::layout_representable(2,maxrank)&&
          !Fast::layout_representable(std::numeric_limits<std::size_t>::max()),"representation size guard");
  std::size_t distant=std::numeric_limits<std::size_t>::max()-6;
  require(!ahc::morton3d_detail::charge_bytes(2,4,distant),"raw byte budget overflow");
  require(distant==std::numeric_limits<std::size_t>::max()-6,"size guard modified accumulator on overflow");
}

std::vector<Fast::Entry> dense_bank(std::size_t n) {
  std::vector<Fast::Entry> items{
    {{-1'000'000,-1'000'000,-1'000'000},91},
    {{1'000'000,1'000'000,1'000'000},1},
  };
  for (std::size_t i=0;i<n;++i) 
    items.push_back({{std::int32_t(i%17-0),static_cast<std::int32_t>(i%7),
                      static_cast<std::int32_t>(i%13)},std::uint32_t((n-i)%5)});
  return items;
}
void quantization_and_tiles() {
  // The two distant endpoints make all narrow points share one Morton leaf.
  const std::array<std::uint32_t,2> warm{1,0};
  for(std::size_t n:{31U,32U,33U,64U,65U}) {
    const auto pts=dense_bank(n);
    Fast a;build(a,pts,{warm});
    for(int j=-7;j<=24;j++) compare(a,pts,{j,7-j,4});
  }
  using OneTile=ahc::MortonNearest3D<2,1,ahc::Morton3DChecked64>;
  OneTile a;
  const auto pts=repack<OneTile::Entry>(dense_bank(79));
  build(a,pts);
  for(int j=-15;j<=50;j++) compare(a,pts,{6,j,77-j});
  // Negative bases, constant axes and power-of-two range transitions.
  for(int distance:{0,1,2,3,15,16,17,31,32,33,63,64,65}) {
    Fast b;
    const std::array<Fast::Entry,3> x{{{{-45,29,0},9},{{-45+distance,29,0},9},{{-45,29,0},6}}};
    build(b,x);
    for(P q: {P{-100,29,0},P{-45,34,0},P{-45+distance,29,0},P{-45+distance/2,34,0},
              P{1<<20,-10,0}}) compare(b,x,q);
  }
}

struct Random {
  std::uint64_t state=0xb3fa7c51c8411165ULL;
  std::uint32_t next() {
    state+=0x9e3779b97f4a7c15ULL;
    std::uint64_t z=state;
    z=(z^(z>>30))*0xbf58476d1ce4e5b9ULL;
    z=(z^(z>>27))*0x94d049bb133111ebULL;
    return static_cast<std::uint32_t>((z^(z>>31))>>32);
  }
  std::int32_t wide() {return static_cast<std::int32_t>(std::int64_t(next())+L);}
  std::int32_t narrow() {return static_cast<std::int32_t>(next()%137)-68;}
};
void independent_random() {
  Random s;
  using SmallWide=ahc::MortonNearest3D<3,16,ahc::Morton3DFullInt32>;
  using SmallFast=ahc::MortonNearest3D<3,16,ahc::Morton3DChecked64>;
  for(int i=0;i<120;++i) {
    std::vector<SmallWide::Entry> w;
    std::vector<SmallFast::Entry> f;
    const auto n=1+s.next()%111;
    for(unsigned j=0;j<n;++j) {
      P x{s.wide(),s.wide(),s.wide()}, y{s.narrow(),s.narrow(),s.narrow()};
      if(i%3==0) x[1]=0;
      if(i%5==0) y[2]=-64;
      const auto r=(i%4==0) ? maxrank : s.next()%17;
      if(j&&j%7==0) {x=w.back().p;y=f.back().p;}
      w.push_back({x,r});f.push_back({y,r});
    }
    std::array<std::uint32_t,2> warm{s.next()%n,s.next()%n};
    SmallWide a; SmallFast b;
    build(a,w,{warm});build(b,f,{warm});
    for(int j=0;j<43;++j) {
      P x{s.wide(),s.wide(),s.wide()},y{s.narrow(),s.narrow(),s.narrow()};
      if(j%9==0) {x=w[j%n].p;y=f[j%n].p;}
      compare(a,w,x);compare(b,f,y); ++independent_modes;
    }
  }
}

struct Tape {
  std::array<Morton3DProgress,4096> a{};
  std::size_t n=0;
  bool overflow=false;
  bool push(Morton3DProgress p) noexcept {
    if(n==a.size()){overflow=true;return false;}
    a[n++]=p;return false;
  }
  std::size_t first(Morton3DPhase phase) const {
    for(std::size_t i=0;i<n;++i) if(a[i].phase==phase)return i;
    return n;
  }
  std::size_t advanced(Morton3DPhase phase) const {
    const auto b=first(phase);
    for(std::size_t i=b+1;i<n;++i) if(a[i].phase==phase&&a[i].work>a[b].work) return i;
    return n;
  }
};

void cancellations() {
  const std::array<Fast::Entry,2> keep{{{{-33,10,5},7},{{18,24,2},3}}};
  const P q{11,21,13};
  const auto dense=dense_bank(65);
  const std::array<std::uint32_t,2> warm{0,1};
  Fast old,complete;
  build(old,keep);
  Tape b;
  require(complete.rebuild(dense,{warm},[&](auto t) noexcept {return b.push(t);})==Morton3DStatus::ok
          &&!b.overflow,"missing build trace");
  const std::array<Morton3DPhase,9> build_phases{
      Morton3DPhase::build_start,Morton3DPhase::bounds,Morton3DPhase::initialize,
      Morton3DPhase::count,Morton3DPhase::prefix,Morton3DPhase::scatter,
      Morton3DPhase::tiles,Morton3DPhase::merge,Morton3DPhase::publish};
  auto cut_build=[&](std::size_t at) {
    std::size_t cursor=0;
    bool reached=false;
    auto t=old.rebuild(dense,{warm},[&](auto) noexcept {
      if (cursor++==at){reached=true;return true;}
      return false;
    });
    require(t==Morton3DStatus::stopped&&reached&&old.size()==keep.size(),"interrupted build erased old index");
    compare(old,keep,q);
    ++cancelled_builds;
  };
  for(auto phase:build_phases) {
    require(b.first(phase)<b.n,"required build phase wasn't visited");
    cut_build(b.first(phase));
    if (b.advanced(phase)<b.n) cut_build(b.advanced(phase));
  }

  Tape seek;
  const auto good=complete.nearest(q,[&](auto t) noexcept {return seek.push(t);});
  require(good.status==Morton3DStatus::ok&&good.hit&&!seek.overflow,"missing dense query trace");
  const std::array<Morton3DPhase,7> query_phases{
      Morton3DPhase::query_start,Morton3DPhase::warm,Morton3DPhase::boxes,
      Morton3DPhase::query_node,Morton3DPhase::query_tile,Morton3DPhase::points,
      Morton3DPhase::query_done};
  for(auto phase:query_phases) {
    require(seek.first(phase)<seek.n,"expected query phase not reached; dense fixture insufficient");
    auto stop_at=seek.first(phase);
    std::size_t cursor=0;
    auto r=complete.nearest(q,[&](auto) noexcept {return cursor++==stop_at;});
    require(r.status==Morton3DStatus::stopped&&!r.hit,"cancelled query leaked a tentative answer");
    compare(complete,dense,q);
    ++cancelled_queries;
  }
  build(old,dense,{warm});
  compare(old,dense,q);
}

void bad_alloc_rebuild() {
  const std::array<Fast::Entry,1> keep{{{{-44,-5,88},56}}};
  const std::array<std::uint32_t,1> warm{0};
  const auto dense=dense_bank(90);
  Fast a;
  build(a,keep);
  for (int at=0;at<7;++at) {
    fail_array_after=at;
    const auto r=a.rebuild(dense,{warm});
    fail_array_after=-1;
    require(r==Morton3DStatus::allocation_failure,"expected array new fault did not abort");
    require(a.size()==keep.size(),"allocation failure published unfinished index");
    compare(a,keep,{7,8,9});
    ++allocation_checks;
  }
  build(a,dense,{warm});
  compare(a,dense,{7,8,9});
}
} // namespace

int main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  try {
    small_cube_ties();
    points_and_payloads();
    extreme_guards();
    quantization_and_tiles();
    independent_random();
    cancellations();
    bad_alloc_rebuild();
    require(blocked_allocations==7,"did not inject every array allocation failure");
    std::cout<<"queries="<<checked_queries<<" random_pairs="<<independent_modes
             <<" checked64_range_rejections="<<bad_bounds<<" cancelled_builds="<<cancelled_builds
             <<" cancelled_queries="<<cancelled_queries<<" allocation_failures="<<allocation_checks<<'\n';
    return 0;
  } catch (const std::exception& e) {
    std::cerr<<"FAIL: "<<e.what()<<'\n';
    return 1;
  }
}

