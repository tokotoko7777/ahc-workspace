#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include <cfloat>
#include <climits>

#ifndef AHC_MORTON_NEAREST_3D_HPP
#define AHC_MORTON_NEAREST_3D_HPP

// Source project: https://github.com/tokotoko7777/ahc-workspace
// Static 3-D integer nearest neighbor. The grid groups points; it does not
// approximate coordinates or squared distances. Public candidate (not integrated).

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <new>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>
#if __cplusplus >= 202002L
#include <bit>
#include <span>
#endif

namespace ahc {
namespace morton3d_detail {
#if __cplusplus < 202002L
// Read-only call-lifetime view for GNU C++17. In C++20+ the public alias is
// std::span<const T>. The data is not borrowed by a completed index.
template <class T>
class View {
 public:
  constexpr View() noexcept = default;
  constexpr View(const T* ptr, std::size_t size) noexcept : ptr_(ptr), size_(size) {}
  template <std::size_t N>
  constexpr View(const T (&x)[N]) noexcept : ptr_(x), size_(N) {}
  template <std::size_t N>
  constexpr View(const std::array<T,N>& x) noexcept : ptr_(x.data()), size_(N) {}
  template <class Alloc>
  View(const std::vector<T,Alloc>& x) noexcept : ptr_(x.data()), size_(x.size()) {}
  constexpr std::size_t size() const noexcept { return size_; }
  constexpr bool empty() const noexcept { return size_ == 0; }
  constexpr const T* begin() const noexcept { return ptr_; }
  constexpr const T* end() const noexcept { return size_ ? ptr_+size_ : ptr_; }
  constexpr const T& operator[](std::size_t n) const noexcept { return ptr_[n]; }

 private:
  const T* ptr_ = nullptr;
  std::size_t size_ = 0;
};
#endif

inline constexpr unsigned width(std::uint64_t x) noexcept {
#if __cplusplus >= 202002L
  return static_cast<unsigned>(std::bit_width(x));
#else
  unsigned result = 0;
  for (; x; x >>= 1) ++result;
  return result;
#endif
}
inline unsigned low_bit_index(unsigned x) noexcept {
  // The caller always has a nonzero child mask.
#if __cplusplus >= 202002L
  return static_cast<unsigned>(std::countr_zero(x));
#elif defined(__GNUC__) || defined(__clang__)
  return static_cast<unsigned>(__builtin_ctz(x));
#else
  unsigned r = 0;
  while ((x & 1U) == 0) { x >>= 1; ++r; }
  return r;
#endif
}
inline constexpr bool charge_bytes(std::size_t n, std::size_t stride,
                                   std::size_t& total) noexcept {
  if (n > (std::numeric_limits<std::size_t>::max()-total)/stride) return false;
  total += n*stride;
  return true;
}
inline constexpr std::uint64_t square_gap(std::int32_t a, std::int32_t b) noexcept {
  const std::int64_t delta = static_cast<std::int64_t>(a) - static_cast<std::int64_t>(b);
  const std::uint64_t magnitude = static_cast<std::uint64_t>(delta < 0 ? -delta : delta);
  // magnitude <= 2^32-1, so a single square fits in uint64_t.
  return magnitude*magnitude;
}
struct Cancelled {};
}  // namespace morton3d_detail

#if __cplusplus >= 202002L
template <class T>
using Morton3DView = std::span<const T>;
#else
template <class T>
using Morton3DView = morton3d_detail::View<T>;
#endif

enum class Morton3DStatus {
  ok, empty, stopped, coordinate_out_of_range, too_many_points,
  invalid_warm_ordinal, allocation_failure
};
enum class Morton3DPhase : unsigned char {
  build_start, bounds, initialize, count, prefix, scatter, tiles, merge, publish,
  query_start, warm, boxes, query_node, query_tile, points, query_done
};
struct Morton3DProgress { Morton3DPhase phase; std::uint64_t work; };
struct Morton3DNoStop {
  constexpr bool operator()(Morton3DProgress) const noexcept { return false; }
};
struct Morton3DOptions { Morton3DView<std::uint32_t> warm_ordinals{}; };

struct Morton3DFullInt32 {
#if defined(__SIZEOF_INT128__)
  using distance_type = unsigned __int128;
  static constexpr bool available = true;
#else
  // The checked-64 policy is still usable on targets without GNU int128.
  using distance_type = std::uint64_t;
  static constexpr bool available = false;
#endif
  static constexpr bool contains(std::int32_t) noexcept { return true; }
};
struct Morton3DChecked64 {
  using distance_type = std::uint64_t;
  static constexpr bool available = true;
  static constexpr std::int32_t low = -(std::int32_t{1}<<30);
  static constexpr std::int32_t high = (std::int32_t{1}<<30)-1;
  static constexpr bool contains(std::int32_t x) noexcept { return low <= x && x <= high; }
};

template <unsigned GridBits=5, unsigned TilePoints=32,
          class Metric=Morton3DFullInt32>
class MortonNearest3D {
  static_assert(1 <= GridBits && GridBits <= 5, "dense Morton grid supports 1..5 bits/axis");
  static_assert(1 <= TilePoints && TilePoints <= 256, "tile supports 1..256 points");
  static_assert(std::is_same<Metric,Morton3DFullInt32>::value ||
                std::is_same<Metric,Morton3DChecked64>::value, "unsupported exact distance policy");
  static_assert(Metric::available, "Morton3DFullInt32 requires compiler unsigned __int128");

 public:
  using Point = std::array<std::int32_t,3>;
  using Distance = typename Metric::distance_type;
  struct Entry { Point p; std::uint32_t rank = 0; };
  struct Hit { Distance d2; Point p; std::uint32_t rank, ordinal; };
  struct QueryResult { Morton3DStatus status; std::optional<Hit> hit; };

 private:
  using Id = std::uint32_t;
  static constexpr Id none = std::numeric_limits<Id>::max();
  static constexpr unsigned bits = (1<=GridBits && GridBits<=5) ? GridBits : 1;
  static constexpr unsigned tile = (1<=TilePoints && TilePoints<=256) ? TilePoints : 1;
  static constexpr std::size_t side = std::size_t{1} << bits;
  static constexpr std::size_t leaves = std::size_t{1} << (3*bits);
  static constexpr auto offsets = [] {
    std::array<std::size_t,bits+1> a{};
    for (unsigned i=1; i<=bits; ++i) a[i] = a[i-1] + (std::size_t{1} << (3*(i-1)));
    return a;
  }();
  static constexpr std::size_t nodes = offsets[bits]+leaves;
  static constexpr auto spread = [] {
    std::array<std::uint16_t,side> a{};
    for (std::size_t i=0; i<side; ++i)
      for (unsigned k=0; k<bits; ++k)
        a[i] |= static_cast<std::uint16_t>(((i>>k)&1U) << (3*k));
    return a;
  }();

  struct HotPoint { Point p; Id source; };
  struct Box { Point lo,hi; Id first; };
  struct Node { Box box; std::uint8_t children; };
  struct Leaf { Id count, begin, next, tile_begin, tile_count; };
  static_assert(std::is_trivially_default_constructible<Node>::value &&
                std::is_trivially_default_constructible<Leaf>::value &&
                std::is_trivially_default_constructible<Box>::value &&
                std::is_trivially_default_constructible<HotPoint>::value,
                "small-step initialization assumes uninitialized POD storage");

  struct Data {
    std::unique_ptr<HotPoint[]> points, warm;
    std::unique_ptr<Id[]> ranks;
    std::unique_ptr<Node[]> hierarchy;
    std::unique_ptr<Leaf[]> leaf;
    std::unique_ptr<Box[]> tile_box;
    std::size_t size=0, warm_count=0;
    void swap(Data& other) noexcept {
      using std::swap;
      swap(points,other.points); swap(warm,other.warm); swap(ranks,other.ranks);
      swap(hierarchy,other.hierarchy); swap(leaf,other.leaf); swap(tile_box,other.tile_box);
      swap(size,other.size); swap(warm_count,other.warm_count);
    }
  };

  template <class Stop>
  class Meter {
    static_assert(std::is_nothrow_invocable_r<bool,Stop&,Morton3DProgress>::value,
                  "stop must accept Morton3DProgress and return bool noexcept");
    static constexpr bool active = !std::is_same<typename std::decay<Stop>::type,
                                                Morton3DNoStop>::value;

   public:
    explicit Meter(Stop& stop) noexcept : stop_(stop) {}
    void boundary(Morton3DPhase phase) {
      if constexpr (active) {
        entered_ |= bit(phase);
        if (stop_(Morton3DProgress{phase,work_})) throw morton3d_detail::Cancelled{};
      }
    }
    void charge(Morton3DPhase phase) {
      if constexpr (active) {
        ++work_;
        if ((work_ & 255U) == 0 || !(entered_&bit(phase))) boundary(phase);
      }
    }

   private:
    static constexpr unsigned bit(Morton3DPhase p) noexcept {
      return 1U << static_cast<unsigned>(p);
    }
    Stop& stop_;
    unsigned entered_=0;
    std::uint64_t work_=0;
  };

  struct Bound { Distance d2; Id rank, source; };
  struct Best { Distance d2{}; Point p{}; Id rank=0, source=none; };

  Data data_;

  template <class T, class Stop>
  static std::unique_ptr<T[]> allocate(std::size_t n, Meter<Stop>& m) {
    m.boundary(Morton3DPhase::initialize);
    // No value initialization of the whole POD array. Each valid element is
    // initialized explicitly in a polled phase before use.
    std::unique_ptr<T[]> out(n ? new T[n] : nullptr);
    m.boundary(Morton3DPhase::initialize);
    return out;
  }
  static bool point_in_range(const Point& p) noexcept {
    return Metric::contains(p[0])&&Metric::contains(p[1])&&Metric::contains(p[2]);
  }
  static bool better_key(Id a, Id b, const Data& data) noexcept {
    if (b==none) return true;
    const Id ar=data.ranks[a], br=data.ranks[b];
    return ar!=br ? ar<br : a<b;
  }
  static bool before(const Bound& a, const Bound& b) noexcept {
    if (a.d2!=b.d2) return a.d2<b.d2;
    return a.rank!=b.rank ? a.rank<b.rank : a.source<b.source;
  }
  static Bound key(const Best& a) noexcept { return {a.d2,a.rank,a.source}; }
  static bool pruned(const Bound& a, const Best& b) noexcept {
    return b.source!=none && !before(a,key(b));
  }
  static void include(Box& b, const Point& lo, const Point& hi, Id i,
                      const Data& data) noexcept {
    if (b.first==none) {b={lo,hi,i}; return;}
    for (unsigned j=0; j<3; ++j) {
      b.lo[j]=std::min(b.lo[j],lo[j]);
      b.hi[j]=std::max(b.hi[j],hi[j]);
    }
    if (better_key(i,b.first,data)) b.first=i;
  }
  static bool is_point(const Box& b) noexcept { return b.lo==b.hi; }
  static Distance dist2(const Point& a,const Point& b) noexcept {
    using morton3d_detail::square_gap;
    // Cast before the first addition: full int32's 3-square sum needs 66 bits.
    return static_cast<Distance>(square_gap(a[0],b[0]))+
           static_cast<Distance>(square_gap(a[1],b[1]))+
           static_cast<Distance>(square_gap(a[2],b[2]));
  }
  static std::uint16_t cell(const Point& p, const Point& lo,
                            const std::array<unsigned,3>& shift) noexcept {
    std::uint32_t code=0;
    for (unsigned j=0;j<3;++j) {
      // Inputs have already passed the min/max scan. Check/difference is
      // necessarily wide before narrowing to the small grid index.
      const auto delta=static_cast<std::uint64_t>(
        static_cast<std::int64_t>(p[j])-static_cast<std::int64_t>(lo[j]));
      code |= static_cast<std::uint32_t>(spread[delta >> shift[j]]) << j;
    }
    return static_cast<std::uint16_t>(code);
  }
  static Node& at(Data& d,unsigned level, Id i) noexcept {
    return d.hierarchy[offsets[level]+i];
  }
  static const Node& at(const Data& d,unsigned level, Id i) noexcept {
    return d.hierarchy[offsets[level]+i];
  }
  template <class Stop>
  Bound bound(const Box& b, const Point& query, Meter<Stop>& meter) const {
    meter.charge(Morton3DPhase::boxes);
    Point close{};
    for (unsigned j=0;j<3;++j)
      close[j]=std::clamp(query[j],b.lo[j],b.hi[j]);
    return {dist2(query,close),data_.ranks[b.first],b.first};
  }
  template <class Stop>
  void offer(const Point& p, Id i, const Point& query, Best& best,
             Meter<Stop>& meter, Morton3DPhase phase=Morton3DPhase::points) const {
    meter.charge(phase);
    const Distance d=dist2(p,query);
    if (best.source!=none && d>best.d2) return;
    const Id r=data_.ranks[i];
    if (best.source==none || before({d,r,i},key(best))) best={d,p,r,i};
  }
  template <class Stop>
  void iterate(Id begin, Id end, const Point& query, Best& best, Meter<Stop>& meter) const {
    for (Id j=begin; j<end; ++j) {
      const auto& p=data_.points[j];
      offer(p.p,p.source,query,best,meter);
    }
  }
  template <class Stop>
  void visit(unsigned level, Id id, const Bound& candidate,
             const Point& q, Best& best, Meter<Stop>& meter) const {
    meter.charge(Morton3DPhase::query_node);
    if (pruned(candidate,best)) return;
    const auto& nd=at(data_,level,id);
    if (is_point(nd.box)) {
      offer(nd.box.lo,nd.box.first,q,best,meter);
      return;
    }
    if (level==bits) {
      const auto& l=data_.leaf[id];
      if (!l.tile_count) {
        iterate(l.begin,l.begin+l.count,q,best,meter);
        return;
      }
      for (Id i=0;i<l.tile_count;++i) {
        meter.charge(Morton3DPhase::query_tile);
        const Box& box=data_.tile_box[l.tile_begin+i];
        if (pruned(bound(box,q,meter),best)) continue;
        if (is_point(box)) offer(box.lo,box.first,q,best,meter);
        else {
          const Id at_offset=i*tile;
          const Id a=l.begin+at_offset;
          iterate(a,a+std::min<Id>(tile,l.count-at_offset),q,best,meter);
        }
      }
      return;
    }
    struct Child { Bound lower; Id id; };
    std::array<Child,8> next;
    unsigned count=0;
    for (unsigned m=nd.children;m;m&=m-1) {
      const Id child=(id<<3)|morton3d_detail::low_bit_index(m);
      const Bound test=bound(at(data_,level+1,child).box,q,meter);
      if (pruned(test,best)) continue;
      unsigned j=count++;
      while (j && before(test,next[j-1].lower)) { next[j]=next[j-1]; --j; }
      next[j]={test,child};
    }
    for (unsigned j=0;j<count;++j) {
      if (pruned(next[j].lower,best)) break;
      visit(level+1,next[j].id,next[j].lower,q,best,meter);
    }
  }

 public:
  MortonNearest3D() noexcept = default;
  MortonNearest3D(const MortonNearest3D&) = delete;
  MortonNearest3D& operator=(const MortonNearest3D&) = delete;
  MortonNearest3D(MortonNearest3D&& other) noexcept { data_.swap(other.data_); }
  MortonNearest3D& operator=(MortonNearest3D&& other) noexcept {
    if (this!=&other) {
      Data next;
      next.swap(other.data_);
      data_.swap(next);
    }
    return *this;
  }
  std::size_t size() const noexcept { return data_.size; }

  // A representation guard, not a guarantee of available RAM. Tests may
  // exercise integer overflow at fake sizes without constructing invalid spans.
  static constexpr bool layout_representable(std::size_t n, std::size_t warm_count=0) noexcept {
    if (n>=none || warm_count>=none) return false;
    std::size_t bytes=0;
    using morton3d_detail::charge_bytes;
    return charge_bytes(n,sizeof(HotPoint),bytes) &&
           charge_bytes(n,sizeof(Id),bytes) &&
           charge_bytes(n,sizeof(std::uint16_t),bytes) &&
           charge_bytes(n,sizeof(Box),bytes) &&  // conservative upper bound: <= n tiles
           charge_bytes(warm_count,sizeof(HotPoint),bytes) &&
           charge_bytes(nodes,sizeof(Node),bytes) &&
           charge_bytes(leaves,sizeof(Leaf),bytes);
  }

  template <class Stop=Morton3DNoStop>
  Morton3DStatus rebuild(Morton3DView<Entry> input, Morton3DOptions options={}, Stop stop={}) {
    const std::size_t n=input.size(), n_warm=options.warm_ordinals.size();
    if (!layout_representable(n,n_warm)) return Morton3DStatus::too_many_points;
    Meter<Stop> m(stop);
    try {
      m.boundary(Morton3DPhase::build_start);
      Data next;
      next.size=n;
      next.warm_count=n_warm;
      for (Id i:options.warm_ordinals) {
        m.charge(Morton3DPhase::bounds);
        if (i>=n) return Morton3DStatus::invalid_warm_ordinal;
      }
      if (!n) {
        m.boundary(Morton3DPhase::publish);
        data_.swap(next);
        return Morton3DStatus::ok;
      }
      m.boundary(Morton3DPhase::bounds);
      Point lo=input[0].p,hi=lo;
      for (const auto& x:input) {
        m.charge(Morton3DPhase::bounds);
        if (!point_in_range(x.p)) return Morton3DStatus::coordinate_out_of_range;
        for (unsigned j=0;j<3;++j) {
          lo[j]=std::min(lo[j],x.p[j]);
          hi[j]=std::max(hi[j],x.p[j]);
        }
      }
      std::array<unsigned,3> shift{};
      for (unsigned j=0;j<3;++j) {
        const auto width=morton3d_detail::width(static_cast<std::uint64_t>(
            static_cast<std::int64_t>(hi[j])-static_cast<std::int64_t>(lo[j])));
        shift[j]=width>bits ? width-bits : 0;
      }
      next.points=allocate<HotPoint>(n,m);
      next.ranks=allocate<Id>(n,m);
      next.warm=allocate<HotPoint>(n_warm,m);
      next.hierarchy=allocate<Node>(nodes,m);
      next.leaf=allocate<Leaf>(leaves,m);
      auto bins=allocate<std::uint16_t>(n,m);
      for (std::size_t i=0;i<nodes;++i) {
        m.charge(Morton3DPhase::initialize);
        next.hierarchy[i].box.first=none;
        next.hierarchy[i].children=0;
      }
      for (std::size_t i=0;i<leaves;++i) {
        m.charge(Morton3DPhase::initialize);
        next.leaf[i]={0,0,0,0,0};
      }
      m.boundary(Morton3DPhase::count);
      for (Id i=0;i<static_cast<Id>(n);++i) {
        m.charge(Morton3DPhase::count);
        const auto& x=input[i];
        next.ranks[i]=x.rank;  // both ranks used by include() are already initialized
        const auto k=cell(x.p,lo,shift);
        bins[i]=k;
        ++next.leaf[k].count;
        include(at(next,bits,k).box,x.p,x.p,i,next);
      }
      m.boundary(Morton3DPhase::prefix);
      Id from=0;
      for (std::size_t i=0;i<leaves;++i) {
        m.charge(Morton3DPhase::prefix);
        auto& l=next.leaf[i];
        l.begin=l.next=from;
        from+=l.count;  // partial sums <= n < none
      }
      m.boundary(Morton3DPhase::scatter);
      for (Id i=0;i<static_cast<Id>(n);++i) {
        m.charge(Morton3DPhase::scatter);
        auto& f=next.leaf[bins[i]];
        next.points[f.next++]={input[i].p,i};
      }
      bins.reset();
      for (std::size_t i=0;i<n_warm;++i) {
        m.charge(Morton3DPhase::scatter);
        const Id r=options.warm_ordinals[i];
        next.warm[i]={input[r].p,r};
      }
      m.boundary(Morton3DPhase::tiles);
      Id tile_offset=0;
      for (Id i=0;i<leaves;++i) {
        m.charge(Morton3DPhase::tiles);
        auto& l=next.leaf[i];
        if (l.count<=tile || is_point(at(next,bits,i).box)) continue;
        l.tile_count=1+(l.count-1)/tile;
        l.tile_begin=tile_offset;
        tile_offset+=l.tile_count;  // every emitted tile contains >=1 source point
      }
      next.tile_box=allocate<Box>(tile_offset,m);
      m.boundary(Morton3DPhase::tiles);
      for (Id i=0;i<leaves;++i) {
        m.charge(Morton3DPhase::tiles);
        const auto& l=next.leaf[i];
        for (Id j=0;j<l.tile_count;++j) {
          Box b; b.first=none;
          const Id first=j*tile, count=std::min<Id>(tile,l.count-first);
          for (Id k=0;k<count;++k) {
            m.charge(Morton3DPhase::tiles);
            const auto& pt=next.points[l.begin+first+k];
            include(b,pt.p,pt.p,pt.source,next);
          }
          next.tile_box[l.tile_begin+j]=b;
        }
      }
      m.boundary(Morton3DPhase::merge);
      for (unsigned level=bits;level>0;--level) {
        const Id count=Id(1)<<(3*level);
        for (Id k=0;k<count;++k) {
          m.charge(Morton3DPhase::merge);
          const Box& here=at(next,level,k).box;
          if (here.first==none) continue;
          auto& above=at(next,level-1,k>>3);
          above.children|=static_cast<std::uint8_t>(1U<<(k&7U));
          include(above.box,here.lo,here.hi,here.first,next);
        }
      }
      m.boundary(Morton3DPhase::publish);
      data_.swap(next);
      return Morton3DStatus::ok;
    } catch (const morton3d_detail::Cancelled&) {
      return Morton3DStatus::stopped;
    } catch (const std::bad_alloc&) {
      return Morton3DStatus::allocation_failure;
    }
  }

  template <class Stop=Morton3DNoStop>
  QueryResult nearest(const Point& q, Stop stop={}) const {
    if (!data_.size) return {Morton3DStatus::empty,std::nullopt};
    if (!point_in_range(q)) return {Morton3DStatus::coordinate_out_of_range,std::nullopt};
    Meter<Stop> m(stop);
    try {
      m.boundary(Morton3DPhase::query_start);
      Best answer;
      for (std::size_t i=0;i<data_.warm_count;++i)
        offer(data_.warm[i].p,data_.warm[i].source,q,answer,m,Morton3DPhase::warm);
      const auto& root=at(data_,0,0).box;
      visit(0,0,bound(root,q,m),q,answer,m);
      m.boundary(Morton3DPhase::query_done);
      return {Morton3DStatus::ok,Hit{answer.d2,answer.p,answer.rank,answer.source}};
    } catch (const morton3d_detail::Cancelled&) {
      return {Morton3DStatus::stopped,std::nullopt};
    }
  }
};

}  // namespace ahc
#endif  // AHC_MORTON_NEAREST_3D_HPP


#ifndef AHC048_MIRROR
#define AHC048_MIRROR 1
#endif
// Public frozen baseline: https://github.com/tokotoko7777/ahc-workspace/blob/2264494b2ec7fa3fa9cc1161c9cc7d3891649bcb/problems/ahc048/main.cpp
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <vector>

#if !defined(AHC048_2GRAM_POOL) && !defined(AHC048_RECIPES_ONLY) && !defined(AHC048_DILUTION_ONLY)
#define AHC048_RESERVOIR
#endif

using Color=std::array<double,3>;
struct Operation {int type,well,tube;};
struct Option {
    Color color{};
    int well=-1,tube=-1,second=-1,used=0;
    bool keeps=false;
    double priority=std::numeric_limits<double>::infinity();
};
struct Result {
    std::vector<Operation> ops;
    long long score=0;
    int capacity=2;
};
static Color mix(const Color& a,const Color& b) {
    return {(a[0]+b[0])*.5,(a[1]+b[1])*.5,(a[2]+b[2])*.5};
}
static double error(const Color& a,const Color& b) {
    double x=a[0]-b[0],y=a[1]-b[1],z=a[2]-b[2];
    return std::sqrt(x*x+y*y+z*z);
}
struct Solver {
    int n,k,h,t,d;
    std::vector<Color> tube,target;
    Result run(bool dilution) const {
        const int wells=n*(n/2);
        std::vector<Color> cache(wells);
        std::vector<unsigned char> occupied(wells);
        struct Recipe {Color color;int a,b;};
        std::vector<Recipe> recipes;
        for(int a=0;a<k;++a) for(int b=a+1;b<k;++b)
            recipes.push_back({mix(tube[a],tube[b]),a,b});
        Result result;
        result.ops.reserve(3*h);
        double cumulative_error=0;
        int total_poured=0,stock=0;
        for(int i=0;i<h;++i) {
            int empty=-1;
            for(int j=0;j<wells;++j) if(!occupied[j]) {empty=j;break;}
            assert(empty>=0);
            const Color& wanted=target[i];
            const int spare=wells-stock;
            const int left=h-i-1;
            const int their_turns=t-int(result.ops.size())-2*left;
            // The value of creating one spare gram decays as the collection
            // fills up or the remaining target list becomes short.
            const double value_stock=d*.65*
                std::min(1.,double(left)/(6*(stock+1)));
            Option best;
            auto consider=[&](Color color,int j,int a,int b,int used,bool keeps) {
                if(used+1>their_turns) return;
                const int stock_diff=int(keeps)-int(occupied[j]);
                const double priority=1e4*error(color,wanted)+d*used-value_stock*stock_diff;
                if(priority<best.priority) best={color,j,a,b,used,keeps,priority};
            };
            for(int a=0;a<k;++a) consider(tube[a],empty,a,-1,1,false);
            if(spare>=2) for(auto [color,a,b]:recipes)
                consider(color,empty,a,b,2,true);
            for(int j=0;j<wells;++j) if(occupied[j]) {
                consider(cache[j],j,-1,-1,0,false);
                if(dilution) for(int a=0;a<k;++a)
                    consider(mix(cache[j],tube[a]),j,a,-1,1,true);
            }
            assert(best.well>=0);
            if(best.tube>=0) result.ops.push_back({1,best.well,best.tube});
            if(best.second>=0) result.ops.push_back({1,best.well,best.second});
            result.ops.push_back({2,best.well,-1});
            stock+=int(best.keeps)-int(occupied[best.well]);
            occupied[best.well]=best.keeps;
            if(best.keeps) cache[best.well]=best.color;
            total_poured+=best.used;
            cumulative_error+=error(best.color,wanted);
        }
        assert(total_poured-h==stock && int(result.ops.size())<=t);
        result.score=1+1LL*d*(total_poured-h)+std::llround(1e4*cumulative_error);
        return result;
    }
#if defined(AHC048_RESERVOIR) || defined(AHC048_RESERVOIR_ONLY)
    Result run_reservoir() const {
        constexpr int capacity=3;
        const int wells=n*(n/capacity);
        Result result;
        result.capacity=capacity;
        std::vector<Color> stored(wells);
        std::vector<int> volume(wells);
        auto add=[](const Color& color,int mass,const Color& fresh) {
            Color next{};
            for(int i=0;i<3;++i) next[i]=(mass*color[i]+fresh[i])/(mass+1);
            return next;
        };
        struct Recipe {Color color;std::array<int,3> tube{};int grams=0;};
        std::vector<Recipe> recipes;
        for(int a=0;a<k;++a) {
            recipes.push_back({tube[a],{a,-1,-1},1});
            for(int b=a+1;b<k;++b) {
                const auto pair=add(tube[a],1,tube[b]);
                recipes.push_back({pair,{a,b,-1},2});
                for(int c=b;c<k;++c) recipes.push_back({add(pair,2,tube[c]),{a,b,c},3});
                if(b==a+1) continue;
                recipes.push_back({add(tube[a],2,tube[b]),{a,a,b},3});
            }
            if(a+1<k) recipes.push_back({add(tube[a],2,tube[a+1]),{a,a,a+1},3});
        }
        int total=0,poured=0,nonempty=0;
        double total_error=0;
        for(int i=0;i<h;++i) {
            const int left=h-i-1,min_action=t-int(result.ops.size())-2*left;
            const double store_value=d*.65*std::min(1.,double(left)/(6*(total+1)));
            double value=std::numeric_limits<double>::infinity();
            Recipe best;
            int empty=-1,where=-1;
            auto consider=[&](const Recipe& x,int j) {
                const double estimate=1e4*error(x.color,target[i])+
                    d*x.grams-store_value*(x.grams-1);
                if(estimate<value) value=estimate,best=x,where=j;
            };
            for(int j=0;j<wells;++j) {
                const int v=volume[j];
                if(v==0) {
                    if(empty<0) empty=j;
                    continue;
                }
                consider({stored[j],{-1,-1,-1},0},j);
                if(v==capacity || min_action<2) continue;
                for(int a=0;a<k;++a) {
                    const auto next=add(stored[j],v,tube[a]);
                    consider({next,{a,-1,-1},1},j);
                    if(v+2<=capacity && min_action>=3)
                        for(int b=a;b<k;++b) consider({add(next,v+1,tube[b]),{a,b,-1},2},j);
                }
            }
            assert(empty>=0);
            for(const auto& x:recipes)
                if(x.grams+1<=min_action && (x.grams==1 || wells-nonempty>=2))
                    consider(x,empty);
            assert(where>=0);
            for(int k=0;k<best.grams;++k) result.ops.push_back({1,where,best.tube[k]});
            result.ops.push_back({2,where,-1});
            nonempty-=volume[where]>0;
            volume[where]+=best.grams-1;
            nonempty+=volume[where]>0;
            stored[where]=best.color;
            total+=best.grams-1;
            poured+=best.grams;
            total_error+=error(best.color,target[i]);
        }
        assert(total==poured-h && int(result.ops.size())<=t);
        result.score=1+1LL*d*(poured-h)+std::llround(1e4*total_error);
        return result;
    }
#endif

};


#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <chrono>
#include <limits>
#include <numeric>
#include <optional>
#include <utility>
#include <vector>

namespace split_reserve {
using Color=std::array<double,3>;
using Clock=std::chrono::steady_clock;
constexpr int gram=1<<16;
constexpr int max_pours=4;

// This arithmetic is exact (the colors still use double). Set integer_only
// to permit only 1g+2g -> deliver 1g -> 1g+1g, or the same resulting masses.
inline int residual_each(int a,int b,bool integer_only) {
    if(a<=0||b<=0||a+b<gram)return -1;
    const int left=a+b-gram;
    if(left&1)return -1;
    if(integer_only && (left/2)%gram)return -1;
    return left/2;
}

inline double norm_squared(const Color& a,const Color& b) {
    const double x=a[0]-b[0],y=a[1]-b[1],z=a[2]-b[2];
    return (x*x+y*y)+z*z;
}
inline Color combine(const Color& a,const Color& b,int m,int n) {
    assert(m+n>0);
    return {(a[0]*m+b[0]*n)/(m+n),(a[1]*m+b[1]*n)/(m+n),
            (a[2]*m+b[2]*n)/(m+n)};
}

struct Recipe {
    Color sum{};
    std::array<int,max_pours> ids{};
    int index=0;
};
class Recipes {
    struct Tree {
        std::vector<Recipe> nodes;
        std::vector<unsigned char> dimension;
        void build(int begin,int end) {
            if(begin>=end)return;
            int split=0;
            Color lo=nodes[begin].sum,hi=lo;
            for(int j=begin+1;j<end;++j)for(int a=0;a<3;++a) {
                lo[a]=std::min(lo[a],nodes[j].sum[a]);hi[a]=std::max(hi[a],nodes[j].sum[a]);
            }
            for(int a=1;a<3;++a)if(hi[a]-lo[a]>hi[split]-lo[split])split=a;
            int middle=(begin+end)/2;
            std::nth_element(nodes.begin()+begin,nodes.begin()+middle,nodes.begin()+end,
                [&](const Recipe& a,const Recipe& b){
                    return std::pair(a.sum[split],a.index)<std::pair(b.sum[split],b.index);
                });
            dimension[middle]=split;
            build(begin,middle);build(middle+1,end);
        }
        void build() {
            dimension.resize(nodes.size());
            build(0,nodes.size());
        }
        void find(int a,int b,const Color& q,int& at,double& v) const {
            if(a>=b)return;
            int m=(a+b)/2;
            const auto& z=nodes[m];
            const double d=norm_squared(q,z.sum);
            if(d<v||(d==v && z.index<nodes[at].index))v=d,at=m;
            const double dd=q[dimension[m]]-z.sum[dimension[m]];
            if(dd<=0) {
                find(a,m,q,at,v);
                if(dd*dd<=v)find(m+1,b,q,at,v);
            } else {
                find(m+1,b,q,at,v);
                if(dd*dd<=v)find(a,m,q,at,v);
            }
        }
        const Recipe& nearest(const Color& q)const{
            double d=std::numeric_limits<double>::infinity();
            int at=0;
            find(0,nodes.size(),q,at,d);
            return nodes[at];
        }
    };
    std::array<Tree,max_pours+1> tree;
public:
    explicit Recipes(const std::vector<Color>& tubes) {
        Recipe p;p.ids.fill(-1);
        auto enumerate=[&](auto&& self,int size,int first) -> void {
            if(size>0) {
                p.index=tree[size].nodes.size();
                tree[size].nodes.push_back(p);
            }
            if(size==max_pours)return;
            for(int i=first;i<int(tubes.size());++i) {
                auto saved=p; p.ids[size]=i;
                for(int j=0;j<3;++j)p.sum[j]+=tubes[i][j];
                self(self,size+1,i);
                p=saved;
            }
        };
        enumerate(enumerate,0,0);
        for(int i=1;i<=max_pours;++i)tree[i].build();
    }
    const Recipe& get(int p,const Color& target) const {return tree[p].nearest(target);}
};

struct Action {int type,a,b=-1,tube=-1;}; // a,b are flat cell IDs, not well IDs.
struct Plan {
    std::vector<Action> events;
    int cells=3,pours=0,pairs=0,fractional=0,fract_fusions=0;
    double sum_error=0;
    long long absolute=0;
    int stage=-1;
};
struct Batch {
    int mass=0;
    Color color{};
};
struct Policy {int cap;double credit,speed;};

struct Engine {
    int n,h,T,D;
    const std::vector<Color>& tube;
    const std::vector<Color>& target;
    const Recipes recipes;
    Engine(int n_,int h_,int T_,int D_,const std::vector<Color>& a,const std::vector<Color>& b)
       :n(n_),h(h_),T(T_),D(D_),tube(a),target(b),recipes(a) {}

    std::optional<Plan> run(Policy p,int mode,Clock::time_point deadline)const {
        // mode: 0 static, 1 merge and split if integer, 2 dyadic fractional.
        struct Edge {int a,b,u,v;};
        const int cap=p.cap,bins=n/cap,wells=n*bins;
        std::vector<Batch> store(wells);
        std::vector<Edge> neighbor;
        auto cell=[&](int w){return (w/bins)*n+cap*(w%bins);};
        if(mode)for(int r=0;r<n;++r)for(int c=0;c<bins;++c) {
            const int i=r*bins+c;
            if(c+1<bins) neighbor.push_back({i,i+1,cell(i)+cap-1,cell(i+1)});
            if(r+1<n) neighbor.push_back({i,i+bins,cell(i),cell(i+bins)});
        }
        Plan answer;answer.cells=cap;answer.events.reserve(5*h);
        int total_units=0,filled=0;
        for(int i=0;i<h;++i) {
            if((i&15)==0&&Clock::now()>=deadline)return std::nullopt;
            const int left=h-i-1;
            const int now=T-int(answer.events.size())-2*left;
            const double used_credit=D*p.credit*std::min(1.,double(left)/(p.speed*(1.+double(total_units)/gram)));
            const auto& wanted=target[i];
            struct Pick {
                int a=-1,other=-1,pours=0,tail_mass=0;
                Color color{};
                std::array<int,max_pours> ingredients{};
                double obj=std::numeric_limits<double>::infinity(),error=0;
            } best;
            auto consider=[&](int a,int e,int q,int remain,const Color& recipe,const Recipe* ref) {
                const double diff=std::sqrt(norm_squared(wanted,recipe));
                const double objective=10000*diff+D*q-used_credit*(q-1);
                if(objective<best.obj) {
                    best.a=a;best.other=e;best.pours=q;best.tail_mass=remain;
                    best.color=recipe;best.obj=objective;best.error=diff;
                    if(ref)best.ingredients=ref->ids;
                }
            };
            // Same ordinary recipes and budget in all arms.
            auto pour=[&](int a,int count) {
                if(count<=0)return;
                const auto& before=store[a];
                const double old=double(before.mass)/gram,weight=old+count;
                Color wish{};
                for(int f=0;f<3;++f)wish[f]=wanted[f]*weight-before.color[f]*old;
                const auto& item=recipes.get(count,wish);
                Color c{};
                for(int j=0;j<3;++j)c[j]=(before.color[j]*old+item.sum[j])/weight;
                consider(a,-1,count,before.mass+(count-1)*gram,c,&item);
            };
            int empty=-1;
            for(int a=0;a<wells;++a) {
                const auto& b=store[a];
                if(!b.mass) {if(empty<0)empty=a;continue;}
                if(b.mass>=gram) consider(a,-1,0,b.mass-gram,b.color,nullptr);
                const int add=std::min({max_pours,cap-b.mass/gram-(b.mass%gram!=0),now-1});
                for(int q=1;q<=add;++q) pour(a,q);
            }
            assert(empty>=0);
            const int add=std::min({max_pours,cap,now-1,wells-filled>=2?max_pours:1});
            for(int q=1;q<=add;++q)pour(empty,q);
            if(mode && now>=3)for(int e=0;e<int(neighbor.size());++e) {
                const auto& edge=neighbor[e];
                const auto& a=store[edge.a];const auto& b=store[edge.b];
                const int v=residual_each(a.mass,b.mass,mode==1);
                if(v<0)continue;
                const auto c=combine(a.color,b.color,a.mass,b.mass);
                consider(edge.a,e,0,v,c,nullptr);
            }
            assert(best.a>=0);
            if(best.other>=0) {
                const auto& e=neighbor[best.other];
                auto& a=store[e.a];auto& b=store[e.b];
                filled-=(a.mass>0)+(b.mass>0);
                answer.fract_fusions+=a.mass%gram!=0||b.mass%gram!=0;
                a=b={best.tail_mass,best.color};
                filled+=2*(best.tail_mass>0);
                answer.events.push_back({4,e.u,e.v});
                answer.events.push_back({2,cell(best.a)});
                answer.events.push_back({4,e.u,e.v});
                ++answer.pairs;
                answer.fractional+=best.tail_mass%gram!=0;
            } else {
                const auto a=best.a;
                for(int j=0;j<best.pours;++j)
                    answer.events.push_back({1,cell(a),-1,best.ingredients[j]});
                answer.events.push_back({2,cell(a)});
                filled-=(store[a].mass>0);
                store[a]={best.tail_mass,best.color};
                filled+=best.tail_mass>0;
            }
            total_units+=(best.pours-1)*gram;
            answer.pours+=best.pours;
            answer.sum_error+=best.error;
        }
        assert(total_units==(answer.pours-h)*gram && int(answer.events.size())<=T);
        answer.absolute=1+1LL*D*(answer.pours-h)+std::llround(answer.sum_error*1e4);
        return answer;
    }
};
}




namespace split_reserve {
struct TailStats {
    uint64_t candidates=0,positions=0;
    int links=0;
    double saved_error=0;
};

// Only fuse after the last pour into both labels. From then on, both colors
// would otherwise remain fixed until consumed. The entire affected suffix of
// both wells is visible, so this is a certified improvement, not a proxy.
inline Plan finish_sealed_tails(const Plan& original,int n,int h,int T,int D,
                    const std::vector<Color>& tube,const std::vector<Color>& target,
                    Clock::time_point deadline,TailStats* stats=nullptr) {
    if(int(original.events.size())>=T || n%2)return original;
    for(const auto& a:original.events)if(a.type!=1&&a.type!=2)return original;
    const int w=original.cells,bins=n/w,total=n*bins;
    struct Draw{int pos,desired;double raw;};
    struct Suffix {
        Color color{};
        int mass=0,last=-1;
        std::vector<Draw> tail;
    };
    std::vector<Suffix> well(total);
    int delivery=0,pours=0;
    double E=0;
    auto group=[&](int flat) {return (flat/n)*bins+flat%n/w;};
    for(int i=0;i<int(original.events.size());++i) {
        const auto& a=original.events[i];
        auto& q=well[group(a.a)];
        if(a.type==1) {
            assert(q.mass<w);
            q.color=combine(q.color,tube[a.tube],q.mass,1);
            ++q.mass;++pours;q.last=i;q.tail.clear();
        } else {
            assert(q.mass>0 && delivery<h);
            double cost=std::sqrt(norm_squared(q.color,target[delivery]));
            E+=cost;q.tail.push_back({i,delivery++,cost});--q.mass;
        }
    }
    assert(delivery==h && pours==original.pours);
    struct Edge {int a,b,pos;double gain;};
    std::vector<Edge> picks;
    uint64_t cases=0,tries=0;
    for(int a=0;a<total&&Clock::now()<deadline;++a)for(int b=a+1;b<total;++b) {
        const auto& x=well[a]; const auto& y=well[b];
        if((x.tail.empty()&&!x.mass)||(y.tail.empty()&&!y.mass)) continue;
        const int lock=std::max(x.last,y.last);
        auto after=[&](const auto& v) {
            return std::upper_bound(v.begin(),v.end(),lock,
                [](int t,const Draw& d){return t<d.pos;});
        };
        auto i=after(x.tail),j=after(y.tail);
        const auto m=x.tail.end(),r=y.tail.end();
        if((i==m&&!x.mass)||(j==r&&!y.mass)) continue;
        ++cases;
        double gain=0;
        int at=-1;
        while(i!=m||j!=r) {
            const int a_grams=(m-i)+x.mass,b_grams=(r-j)+y.mass;
            if(!a_grams||!b_grams)break;
            const bool x_first=(j==r||(i!=m&&i->pos<j->pos));
            const int tick=x_first?i->pos:j->pos;
            const auto c=combine(x.color,y.color,a_grams,b_grams);
            double g=0.;
            for(auto k=i;k!=m;++k) g+=k->raw-std::sqrt(norm_squared(c,target[k->desired]));
            for(auto k=j;k!=r;++k) g+=k->raw-std::sqrt(norm_squared(c,target[k->desired]));
            ++tries;
            if(g>gain)gain=g,at=tick;
            if(x_first)++i;else ++j;
        }
        if(gain>1e-9)picks.push_back({a,b,at,gain});
    }
    if(stats){stats->candidates=cases;stats->positions=tries;}
    if(picks.empty())return original;
    std::sort(picks.begin(),picks.end(),[](const Edge& a,const Edge& b) {
        if(a.gain!=b.gain)return a.gain>b.gain;
        if(a.pos!=b.pos)return a.pos<b.pos;
        return std::pair(a.a,a.b)<std::pair(b.a,b.b);
    });
    std::vector<int> map(total,-1),used(total);
    std::vector<std::pair<int,int>> at(original.events.size(),{-1,-1});
    int count=0;
    double error=E;
    for(auto [a,b,pos,gain]:picks) {
        if(int(original.events.size())+count==T)break;
        if(map[a]>=0||map[b]>=0)continue;
        // Each pair is placed vertically across rows 2r and 2r+1; the
        // membership permutation is free because all initial wells are equal.
        int u=2*(count/bins)*bins+count%bins,v=u+bins;
        assert(v<total && at[pos].first<0);
        map[a]=u;map[b]=v;
        used[u]=used[v]=1;
        at[pos]={u,v};
        ++count;error-=gain;
    }
    const long long score=1+1LL*D*(pours-h)+std::llround(error*1e4);
    if(!count||score>=original.absolute)return original;
    int j=0;
    for(int i=0;i<total;++i)if(map[i]<0) {
        while(used[j])++j;
        map[i]=j;used[j]=1;
    }
    auto cell=[&](int a){return (a/bins)*n+(a%bins)*w;};
    Plan out=original;
    out.events.clear();out.events.reserve(original.events.size()+count);
    for(int i=0;i<int(original.events.size());++i) {
        const auto [u,v]=at[i];
        if(u>=0) out.events.push_back({4,cell(u),cell(v)});
        auto a=original.events[i];
        a.a=cell(map[group(a.a)]);
        out.events.push_back(a);
    }
    out.pairs+=count;out.sum_error=error;out.absolute=score;
    if(stats){stats->links=count;stats->saved_error=E-error;}
    return out;
}
}

namespace terminal48 {
using namespace split_reserve;
constexpr double INF=1e50;
struct Stats {
    int windows=0,improved=0,window_rows=0,window_changes=0;
    int tail_rows=0,tail_cols=0,tail_changes=0,drop_attempts=0,drop_accepted=0,pours_removed=0;
    long long gain_windows=0,gain_tail=0,window_us=0,tail_us=0;
};
struct Slot {
    int well=-1,begin=-1,end=-1,mass=0,after_draw=-1,batch=0;
    Color color{};
};
struct Layout {
    int n,h,bin,w;
    std::vector<Slot> stages;
    std::vector<int> at,job,before,terminal;
    Layout(int n_,int h_,int cap):n(n_),h(h_),bin(n_/cap),w(cap){}
    int label(int cell)const{return (cell/n)*bin+(cell%n)/w;}
    int cell(int a)const{return (a/bin)*n+(a%bin)*w;}
};
bool collect(const Plan& p,Layout& t,const std::vector<Color>& tube) {
    for(const auto& a:p.events)if(a.type!=1&&a.type!=2)return false;
    const int nb=t.n*t.bin,nsteps=int(p.events.size());
    t.terminal.assign(nb,-1);
    std::vector<int> live(nb),last_draw(nb,-1),batch(nb);
    std::vector<Color> colors(nb);
    t.at.resize(t.h);
    int i=0;
    for(int q=0;q<nsteps;++q) {
        const auto& e=p.events[q];
        const int j=t.label(e.a);
        if(e.type==1) {
            if(t.terminal[j]>=0)t.stages[t.terminal[j]].end=q;
            colors[j]=combine(colors[j],tube[e.tube],live[j],1);
            ++batch[j];
            ++live[j];assert(live[j]<=t.w);
            t.terminal[j]=int(t.stages.size());
            t.stages.push_back({j,q,nsteps,live[j],last_draw[j],batch[j],colors[j]});
        } else {
            assert(i<t.h && live[j]>0 && t.terminal[j]>=0);
            --live[j];batch[j]=0;last_draw[j]=q;
            t.at[i++]=q;t.job.push_back(t.terminal[j]);
        }
    }
    assert(i==t.h);
    t.before=t.job;
    return true;
}
double difference(const Slot& w,const Color& q){
    return std::sqrt(norm_squared(w.color,q));
}
int64_t cost(int D,int pours,int H,double e){return 1+1LL*D*(pours-H)+std::llround(1e4*e);}
struct Matrix {
    int n,m;std::vector<double> c;
    bool sparse=false;
    std::vector<std::vector<int>> adj;
    void prepare(int mode=0){
        int arcs=0;for(double x:c)arcs+=x<INF/2;
        sparse=mode==2||(mode==0&&arcs*5<n*m*2);
        if(!sparse)return;
        adj.assign(n,{});
        for(int i=0;i<n;++i)for(int j=0;j<m;++j)if((*this)(i,j)<INF/2)
            adj[i].push_back(j+1);
    }
    Matrix(int n_,int m_):n(n_),m(m_),c(std::size_t(n)*m,INF){}
    double& operator()(int i,int j){return c[std::size_t(i)*m+j];}
    double operator()(int i,int j)const{return c[std::size_t(i)*m+j];}
};
struct Matching {
    // Column j (1-indexed) has row p[j]. Column zero is only a dummy.
    std::vector<int> p;
    std::vector<double> u,v;
    std::vector<unsigned char> dead;
    Matching(int n,int m):p(m+1),u(n+1),v(m+1),dead(m+1){}
    bool augment_sparse(int row,const Matrix& a,Clock::time_point stop){
        std::vector<double> lo(a.m+1,INF);
        std::vector<int> way(a.m+1),active,visited;
        std::vector<unsigned char> seen=dead;
        active.reserve(a.m);visited.reserve(a.m+1);
        p[0]=row;int j0=0,work=0;
        do{
            if((work++&7)==0&&Clock::now()>=stop)return false;
            seen[j0]=1;visited.push_back(j0);const int i=p[j0];
            const double* raw=a.c.data()+std::size_t(i-1)*a.m;
            for(int j:a.adj[i-1])if(!seen[j]){
                const double c=raw[j-1]-u[i]-v[j];
                if(c<lo[j]){
                    if(lo[j]>=INF/2)active.push_back(j);
                    lo[j]=c;way[j]=j0;
                }
            }
            double d=INF;int j1=0;
            for(int j:active)if(!seen[j]&&(lo[j]<d||(lo[j]==d&&j<j1)))d=lo[j],j1=j;
            if(j1==0||d>=INF/2)return false;
            for(int j:visited)u[p[j]]+=d,v[j]-=d;
            for(int j:active)if(!seen[j])lo[j]-=d;
            j0=j1;
        }while(p[j0]);
        do {int j1=way[j0];p[j0]=p[j1];j0=j1;}while(j0);
        return true;
    }
    bool augment(int row,const Matrix& a,Clock::time_point stop){
        if(a.sparse)return augment_sparse(row,a,stop);
        std::vector<double> lo(a.m+1,INF);
        std::vector<int> way(a.m+1);
        std::vector<unsigned char> seen=dead;
        p[0]=row;int j0=0,work=0;
        do {
            if((work++&7)==0 && Clock::now()>=stop)return false;
            seen[j0]=1;
            const int i=p[j0];
            int j1=0;double d=INF;
            const double* raw=a.c.data()+std::size_t(i-1)*a.m;
            for(int j=1;j<=a.m;++j)if(!seen[j]) {
                double c=raw[j-1]-u[i]-v[j];
                if(c<lo[j])lo[j]=c,way[j]=j0;
                if(lo[j]<d)d=lo[j],j1=j;
            }
            if(j1==0||d>=INF/2)return false;
            for(int j=0;j<=a.m;++j) {
                if(dead[j])continue;
                if(seen[j])u[p[j]]+=d,v[j]-=d;
                else lo[j]-=d;
            }
            j0=j1;
        } while(p[j0]);
        do {
            int j1=way[j0];p[j0]=p[j1];j0=j1;
        } while(j0);
        return true;
    }
    bool solve(const Matrix& a,Clock::time_point stop){
        if(a.n>a.m)return false;
        for(int i=1;i<=a.n;++i)if(!augment(i,a,stop))return false;
        return true;
    }
    std::vector<int> result(int n)const{
        std::vector<int> r(n,-1);
        for(int j=1;j<int(p.size());++j)if(!dead[j]&&p[j])r[p[j]-1]=j-1;
        return r;
    }
    double score(const Matrix& a)const{
        double e=0;for(int j=1;j<=a.m;++j)if(!dead[j]&&p[j])e+=a(p[j]-1,j-1);
        return e;
    }
    bool remove(const Matrix& a,const std::vector<int>& tokens,Clock::time_point stop){
        std::vector<int> lost;
        for(int j:tokens) {
            ++j;assert(!dead[j]);dead[j]=1;
            if(p[j])lost.push_back(p[j]),p[j]=0;
        }
        for(int i:lost)if(!augment(i,a,stop))return false;
        return true;
    }
};
bool allowed(const Layout& t,int pos,int epoch){
    const auto& e=t.stages[epoch];return e.begin<t.at[pos]&&t.at[pos]<e.end;
}
int windows(Layout& t,const std::vector<Color>& targets,int width,int passes,Clock::time_point stop,Stats& c){
    auto start=Clock::now();int total=0;
    for(int round=0;round<passes&&Clock::now()<stop;++round){
        for(int l=(round&1)?-width/2:0;l<t.h;l+=width){
            if(Clock::now()>=stop)break;
            const int a=std::max(0,l),b=std::min(t.h,l+width),m=b-a;
            if(m<=1)continue;
            Matrix s(m,m);double old=0.;
            for(int i=0;i<m;++i){
                for(int j=0;j<m;++j){
                    int label=t.job[a+j];
                    if(allowed(t,a+i,label))s(i,j)=difference(t.stages[label],targets[a+i]);
                }
                old+=s(i,i);
            }
            s.prepare();
            Matching h(m,m);
            if(!h.solve(s,stop))break;
            ++c.windows;c.window_rows+=m;
            if(h.score(s)+1e-11>=old)continue;
            std::vector<int> next=h.result(m),r(m);
            int gain=0;
            for(int i=0;i<m;++i){
                r[i]=t.job[a+next[i]];
                gain+=r[i]!=t.job[a+i];
            }
            std::copy(r.begin(),r.end(),t.job.begin()+a);
            ++c.improved;c.window_changes+=gain;total+=gain;
        }
    }
    c.window_us+=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start).count();
    return total;
}
double error(const Layout& t,const std::vector<Color>& target){
    double z=0;for(int i=0;i<t.h;++i)z+=difference(t.stages[t.job[i]],target[i]);return z;
}
Plan render(const Plan& base,const Layout& t,const std::vector<Color>& target,int D,const std::vector<unsigned char>& skip={}){
    Plan out=base;int i=0;
    out.events.clear();out.pours=0;
    if(!skip.empty())assert(skip.size()==t.terminal.size());
    for(int q=0;q<int(base.events.size());++q) {
        auto a=base.events[q];int w=t.label(a.a);
        if(a.type==1){
            if(!skip.empty()&&skip[w]&&q>t.stages[t.terminal[w]].after_draw)continue;
            ++out.pours;
        } else {
            const int epoch=t.job[i];
            assert(q==t.at[i]&&allowed(t,i,epoch));
            if(!skip.empty()&&skip[t.stages[epoch].well])assert(t.stages[epoch].end<int(base.events.size()));
            a.a=t.cell(t.stages[epoch].well);++i;
        }
        out.events.push_back(a);
    }
    assert(i==t.h&&out.pours>=t.h);
    out.sum_error=error(t,target);out.absolute=cost(D,out.pours,t.h,out.sum_error);
    return out;
}
std::vector<unsigned char> optimize_tail(Layout& t,const Plan& base,const std::vector<Color>& target,int D,
                         int mode,Clock::time_point stop,Stats& c){
    auto start=Clock::now();const int N=t.terminal.size(),tail_end=base.events.size();
    std::vector<int> rows,columns;
    double frozen_error=0;
    for(int i=0;i<t.h;++i)if(t.stages[t.job[i]].end==tail_end)rows.push_back(i);
       else frozen_error+=difference(t.stages[t.job[i]],target[i]);
    std::vector<std::vector<int>> bins(N);
    for(int e:t.terminal)if(e>=0){
        const auto& w=t.stages[e];
        for(int k=0;k<w.mass;++k){bins[w.well].push_back(columns.size());columns.push_back(e);}
    }
    const int n=rows.size(),m=columns.size();c.tail_rows=n;c.tail_cols=m;
    std::vector<unsigned char> skip(N);
    if(n<=0||n>m||Clock::now()>=stop)return skip;
    Matrix a(n,m);
    for(int i=0;i<n;++i){
        if((i&15)==0&&Clock::now()>=stop)return skip;
        for(int e:t.terminal)if(e>=0 && allowed(t,rows[i],e)){
            double x=difference(t.stages[e],target[rows[i]]);
            for(int j:bins[t.stages[e].well])a(i,j)=x;
        }
    }
    a.prepare();
    Matching h(n,m);
    if(!h.solve(a,stop))return skip;
    int removed=0;
    auto trim=[&](){
        for(int w=0;w<N;++w)if(!skip[w]&&!bins[w].empty()) {
            bool unused=true;
            for(int j:bins[w])if(h.p[j+1])unused=false;
            if(!unused)continue;
            if(mode<2)continue;
            skip[w]=1;
            removed+=t.stages[t.terminal[w]].batch;
            for(int j:bins[w])h.dead[j+1]=1;
        }
    };
    trim();
    if(mode>=2)for(int pass=0;pass<2&&Clock::now()<stop;++pass){
        std::vector<std::pair<double,int>> v;
        for(int w=0;w<N;++w)if(!skip[w]&&!bins[w].empty()){
            int q=0;for(int j:bins[w])q+=h.p[j+1]!=0;assert(q);
            const auto& x=t.stages[t.terminal[w]];
            v.push_back({-double(x.batch)/q,w});
        }
        std::sort(v.begin(),v.end());
        int picks=0;bool changed=false;
        for(auto [order,w]:v){
            if(skip[w])continue;
            if(Clock::now()>=stop||++picks>32)break;
            ++c.drop_attempts;
            Matching nu=h;
            if(!nu.remove(a,bins[w],stop))continue;
            const int take=t.stages[t.terminal[w]].batch;
            const int64_t old=cost(D,base.pours-removed,t.h,frozen_error+h.score(a));
            const int64_t upd=cost(D,base.pours-removed-take,t.h,frozen_error+nu.score(a));
            if(upd>=old)continue;
            h=std::move(nu);skip[w]=1;removed+=take;++c.drop_accepted;changed=true;
            trim();
        }
        if(!changed)break;
    }
    const auto r=h.result(n);
    for(int i=0;i<n;++i){
        assert(r[i]>=0&&a(i,r[i])<INF/2&&allowed(t,rows[i],columns[r[i]]));
        c.tail_changes+=t.job[rows[i]]!=columns[r[i]];
        t.job[rows[i]]=columns[r[i]];
    }
    c.pours_removed=removed;
    c.tail_us=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start).count();
    return skip;
}
Plan finish(const Plan& p,int n,int H,int D,const std::vector<Color>& tube,const std::vector<Color>& target,
            int wmode,int tailmode,Clock::time_point work,Stats& stats){
    if(wmode==0&&tailmode==0)return p;
    Layout t(n,H,p.cells);
    if(!collect(p,t,tube))return p;
    Plan incumbent=p;
    if(wmode>0){
        const auto now=Clock::now();
        auto end=tailmode?now+(work-now)*45/100:work;
        int width=wmode==1?48:wmode==2?72:wmode==4?t.h:32;
        int passes=wmode==1?2:wmode==2?2:wmode==4?1:4;
        if(windows(t,target,width,passes,end,stats)){
            auto out=render(p,t,target,D);
            assert(out.absolute<=incumbent.absolute+1 && out.pours==p.pours);
            if(out.absolute<incumbent.absolute)incumbent=std::move(out);
        }
        stats.gain_windows=p.absolute-incumbent.absolute;
    }
    if(tailmode>0&&Clock::now()<work){
        auto skip=optimize_tail(t,p,target,D,tailmode,work,stats);
        if(stats.tail_changes||stats.pours_removed){
            auto out=render(p,t,target,D,skip);
            assert(out.pours==p.pours-stats.pours_removed);
            if(out.absolute<incumbent.absolute){
                stats.gain_tail=incumbent.absolute-out.absolute;
                incumbent=std::move(out);
            }
        }
    }
    return incumbent;
}
} // namespace terminal48
namespace refit48 {
using namespace split_reserve;
using terminal48::Layout;
struct Stat {int pours=0,parts=0,trials=0,changed=0,pairs=0,links=0;long long gain=0,us=0;};
struct Edge {int job;double weight;};
struct Model {
    std::vector<Color> made;
    std::vector<std::vector<Edge>> influence;
    std::vector<std::vector<int>> groups;
    explicit Model(int H,int N):made(H),influence(N){}
};
bool prepare(const Plan& p,int n,int H,const std::vector<Color>& pigment,Model& model,
                 Clock::time_point stop){
    for(const auto& a:p.events)if(a.type!=1&&a.type!=2)return false;
    Layout t(n,H,p.cells);const int N=t.bin*n;
    struct State {
        Color mix{};
        int mass=0;
        std::vector<std::pair<int,double>> members;
        std::vector<int> batch;
    };
    std::vector<State> v(N);int j=0;
    for(int i=0;i<int(p.events.size());++i){
        if((i&31)==0&&Clock::now()>=stop)return false;
        const auto& a=p.events[i];auto& w=v[t.label(a.a)];
        if(a.type==1){
            const double scale=double(w.mass)/(w.mass+1);
            int keep=0;
            for(auto [id,c]:w.members)if(c*scale>2e-12)w.members[keep++]={id,c*scale};
            w.members.resize(keep);w.members.push_back({i,1./(w.mass+1)});
            w.mix=combine(w.mix,pigment[a.tube],w.mass,1);++w.mass;w.batch.push_back(i);
        }else{
            assert(w.mass>0 && j<H);
            model.made[j]=w.mix;
            for(auto [id,c]:w.members)model.influence[id].push_back({j,c});
            if(!w.batch.empty()){model.groups.push_back(std::move(w.batch));w.batch.clear();}
            --w.mass;++j;
        }
    }
    assert(j==H);return true;
}
Color algebra(Color a,Color b){for(int d=0;d<3;++d)a[d]-=b[d];return a;}
Color sum(Color a,Color b){for(int d=0;d<3;++d)a[d]+=b[d];return a;}
double value(const std::vector<Edge>& v,const std::vector<Color>& residual,const Color& delta){
    double ans=0;
    for(auto [j,c]:v){
        double a=residual[j][0]+c*delta[0],b=residual[j][1]+c*delta[1],d=residual[j][2]+c*delta[2];
        ans+=std::sqrt(a*a+b*b+d*d);
    }
    return ans;
}
void apply(const std::vector<Edge>& v,std::vector<Color>& residual,const Color& delta){
    for(auto [j,c]:v)for(int k=0;k<3;++k)residual[j][k]+=c*delta[k];
}
Plan improve(const Plan& input,int n,int H,int D,const std::vector<Color>& tube,const std::vector<Color>& target,
             int mode,Clock::time_point stop,Stat& stat){
    const auto start=Clock::now();
    Model m(H,input.events.size());
    if(Clock::now()>=stop||!prepare(input,n,H,tube,m,stop))return input;
    for(int j=0;j<H;++j)m.made[j]=algebra(m.made[j],target[j]);
    std::vector<std::tuple<Color,int,int>> all_pairs;
    for(int i=0;i<int(tube.size());++i)for(int j=i;j<int(tube.size());++j)
        all_pairs.push_back({sum(tube[i],tube[j]),i,j});
    Plan out=input;bool finished=false;
    for(int pass=0;pass<3&&!finished;++pass){
        bool changed=false;
        const int w=m.groups.size();
        for(int k=0;k<w;++k){
            if((k&3)==0&&Clock::now()>=stop){finished=true;break;}
            const auto& group=m.groups[(pass&1)?k:w-1-k];
            const int g=group.size();
            ++stat.parts;
            auto attempt_single=[&](int i){
                const auto& v=m.influence[i];
                if(v.empty())return;
                auto& e=out.events[i];int prev=e.tube,best=prev;
                double a=value(v,m.made,{});
                for(int j=0;j<int(tube.size());++j)if(j!=prev){
                    double f=value(v,m.made,algebra(tube[j],tube[prev]));++stat.trials;
                    if(f+1e-12<a)a=f,best=j;
                }
                if(best==prev)return;
                apply(v,m.made,algebra(tube[best],tube[prev]));
                e.tube=best;changed=true;++stat.changed;
            };
            if(mode>=2&&g>=2&&pass<=1){
                for(int o=0;o+1<g;++o){
                    const int i=group[o],j=group[o+1];const auto& v=m.influence[i],&u=m.influence[j];
                    bool same=v.size()==u.size()&&!v.empty();
                    for(int z=0;z<int(v.size())&&same;++z)same=v[z].job==u[z].job&&std::abs(v[z].weight-u[z].weight)<1e-13;
                    if(!same)continue;
                    const int t=out.events[i].tube,s=out.events[j].tube;
                    const auto x=sum(tube[t],tube[s]);
                    double a=value(v,m.made,{});int b=t,c=s;Color delta{};
                    for(auto [q,ti,tj]:all_pairs) {
                        double f=value(v,m.made,algebra(q,x));++stat.trials;
                        if(f+1e-12<a)a=f,b=ti,c=tj,delta=algebra(q,x);
                    }
                    if(b==t&&c==s)continue;
                    apply(v,m.made,delta);out.events[i].tube=b;out.events[j].tube=c;
                    changed=true;++stat.pairs;
                }
            }
            for(int i:group)attempt_single(i);
        }
        if(!changed)break;
    }
    if(!stat.changed&&!stat.pairs)return input;
    Layout layout(n,H,out.cells);const bool ok=terminal48::collect(out,layout,tube);assert(ok);
    out.sum_error=terminal48::error(layout,target);out.absolute=terminal48::cost(D,out.pours,H,out.sum_error);
    stat.pours=input.pours;for(const auto& e:m.influence)stat.links+=e.size();
    stat.us=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start).count();
    if(out.absolute>=input.absolute)return input;
    stat.gain=input.absolute-out.absolute;
    return out;
}
} // namespace refit48
namespace remove48 {
using namespace split_reserve;
struct Stat {int tested=0,drops=0,W=0;long long gain=0,us=0;};
struct Event {int i,tube,desired;};
struct Outcome{bool ok;double error;int leftover;};
Outcome evaluate(const std::vector<Event>& events,int cap,const std::vector<Color>& tube,
                 const std::vector<Color>& target,const std::vector<unsigned char>& gone,int removed){
    int grams=0;Color c{};double e=0;
    for(auto [i,who,q]:events){
        if(gone[i]||i==removed)continue;
        if(q==-1){
            if(grams>=cap)return {false,e,grams};
            c=combine(c,tube[who],grams,1);++grams;
        } else {
            if(grams<=0)return {false,e,grams};
            --grams;e+=std::sqrt(norm_squared(c,target[q]));
        }
    }
    return {true,e,grams};
}
Plan prune(const Plan& original,int n,int H,int D,const std::vector<Color>& tube,
           const std::vector<Color>& target,Clock::time_point stop,Stat& stats){
    const auto start=Clock::now();
    terminal48::Layout layout(n,H,original.cells);
    std::vector<std::vector<Event>> well(n*layout.bin);
    std::vector<unsigned char> gone(original.events.size());
    int q=0;
    for(int i=0;i<int(original.events.size());++i){
        const auto a=original.events[i];if(a.type!=1&&a.type!=2)return original;
        well[layout.label(a.a)].push_back({i,a.tube,a.type==1?-1:q++});
    }
    assert(q==H);
    std::vector<Outcome> old;double sum=0.;
    for(const auto& t:well){
        Outcome z=evaluate(t,original.cells,tube,target,gone,-1);assert(z.ok);sum+=z.error;old.push_back(z);
    }
    int pours=original.pours;
    for(int w=0;w<int(well.size())&&Clock::now()<stop;++w){
        if(old[w].leftover<=0)continue;
        ++stats.W;const auto& x=well[w];
        while(old[w].leftover>0&&Clock::now()<stop){
            int live=0,last_dry=-1;
            for(int j=0;j<int(x.size());++j)if(!gone[x[j].i]){
                if(x[j].desired==-1)++live;
                else if(--live==0)last_dry=j;
            }
            int pick=-1;double err=old[w].error,after=0;
            auto best=terminal48::cost(D,pours,H,sum);
            for(int j=int(x.size())-1;j>last_dry;--j)if(x[j].desired==-1&&!gone[x[j].i]){
                if((stats.tested&15)==0&&Clock::now()>=stop)break;
                ++stats.tested;
                const auto t=evaluate(x,original.cells,tube,target,gone,x[j].i);assert(t.ok);
                auto v=terminal48::cost(D,pours-1,H,sum-old[w].error+t.error);
                if(v<best||(pick>=0&&v==best&&t.error<err)){
                    best=v;pick=x[j].i;err=t.error;after=t.leftover;
                }
            }
            if(pick<0)break;
            gone[pick]=1;--pours;++stats.drops;
            sum+=err-old[w].error;old[w]={true,err,int(after)};
        }
    }
    stats.us=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start).count();
    if(!stats.drops)return original;
    Plan out=original;out.events.clear();out.pours=pours;
    for(int i=0;i<int(original.events.size());++i)if(!gone[i])out.events.push_back(original.events[i]);
    terminal48::Layout result(n,H,out.cells);
    const bool ok=terminal48::collect(out,result,tube);assert(ok&&pours>=H);
    out.sum_error=terminal48::error(result,target);
    out.absolute=terminal48::cost(D,pours,H,out.sum_error);
    if(out.absolute>=original.absolute)return original;
    stats.gain=original.absolute-out.absolute;
    return out;
}
}

#ifndef AHC048_MS
#define AHC048_MS 2350
#endif
#ifndef AHC048_POST
#define AHC048_POST 115
#endif
namespace dose48 {
using namespace std;
#ifndef AHC048_MIRROR
#define AHC048_MIRROR 0
#endif
bool arrangement(int n,int bands){
    return AHC048_MIRROR?5*((bands+1)/2)<=n:3*bands<=n;
}
using C=array<double,3>;
using Clock=chrono::steady_clock;
struct Recipe {
    float x,y,z;
    uint64_t lo=0,hi=0;
    array<uint8_t,10> ids{};
    int serial=0;
    float get(int k)const{return k==0?x:(k==1?y:z);}
};
struct Tree {
    struct Node{int l,r,a=-1,b=-1;array<float,3> lo{},hi{};};
    vector<Node> node;
    vector<Recipe>& source;
    explicit Tree(vector<Recipe>& points):source(points){node.reserve(points.size()/5+3);build(0,points.size());}
    int build(int l,int r){
        const int index=node.size();Node u{l,r};
        for(int k=0;k<3;++k){u.lo[k]=FLT_MAX;u.hi[k]=-FLT_MAX;}
        for(int i=l;i<r;++i)for(int k=0;k<3;++k){u.lo[k]=min(u.lo[k],source[i].get(k));u.hi[k]=max(u.hi[k],source[i].get(k));}
        node.push_back(u);
        if(r-l>16){
            int k=0;for(int i=1;i<3;++i)if(u.hi[i]-u.lo[i]>u.hi[k]-u.lo[k])k=i;
            const int m=(l+r)/2;
            nth_element(source.begin()+l,source.begin()+m,source.begin()+r,[&](const Recipe& a,const Recipe& b){
                return a.get(k)<b.get(k)||(a.get(k)==b.get(k)&&a.serial<b.serial);
            });
            const int a=build(l,m),b=build(m,r);node[index].a=a;node[index].b=b;
        }
        return index;
    }
    float bound(const array<float,3>& p,int id)const{
        const auto& r=node[id];float z=0;
        for(int k=0;k<3;++k){
            float d=p[k]<r.lo[k]?r.lo[k]-p[k]:(p[k]>r.hi[k]?p[k]-r.hi[k]:0);
            z+=d*d;
        }
        return z;
    }
    void query(const array<float,3>& p,int id,uint64_t a,uint64_t b,uint64_t ga,uint64_t gb,double& e,int& best)const{
        const auto& u=node[id];
        if(u.a<0)for(int j=u.l;j<u.r;++j){
            const auto& r=source[j];
            const float x=r.x-p[0],y=r.y-p[1],z=r.z-p[2];const float d=x*x+y*y+z*z;
            if(d>e||(d==e&&(best<0||r.serial>=source[best].serial))||((a-r.lo)&ga)!=ga||((b-r.hi)&gb)!=gb)continue;
            e=d;best=j;
        }else{
            const float x=bound(p,u.a),y=bound(p,u.b);
            const int f=x<=y?u.a:u.b,g=x<=y?u.b:u.a;
            if(min(x,y)<=e)query(p,f,a,b,ga,gb,e,best);
            if(max(x,y)<=e)query(p,g,a,b,ga,gb,e,best);
        }
    }
};
struct Plate {
    int N=20,K,H,T,D,q,bands,per;
    vector<C> tube,target;
    vector<vector<int>> horiz,vert;
    vector<int> count,ready;
    vector<bool> awake;
    vector<array<int,5>> ops;
    vector<array<uint8_t,10>> recipes;
    int pours=0,used=0;
    int donor(int j)const{
        const int b=j/per;
        return AHC048_MIRROR?5*(b/2)+(b%2?4:0):3*b;
    }
    int valve(int j)const{
        const int b=j/per;
        return AHC048_MIRROR?5*(b/2)+(b%2?3:1):3*b+1;
    }
    int bus(int j)const{return AHC048_MIRROR?5*((j/per)/2)+2:3*(j/per)+2;}
    int left(int j)const{return 1+q*(j%per);}
    void pour(int r,int c,int k){ops.push_back({1,r,c,k,0});++pours;}
    void edge(int r,int c,int y,int x){ops.push_back({4,r,c,y,x});}
    void serve(){ops.push_back({2,2,0,0,0});}
    void emit(){
        horiz.assign(N,vector<int>(N-1,1));vert.assign(N-1,vector<int>(N,1));
        for(int r=0;r<N-1;++r)vert[r][0]=0;
        for(int g=0;g<bands;++g){
            const int r=bus(g*per);
            fill(horiz[r].begin(),horiz[r].end(),0);
        }
        for(int j=0;j<K;++j)if(count[j]){
            ++used;
            const int r=donor(j),l=left(j);
            for(int d=0;d<q;++d){if(d)horiz[r][l+d-1]=0;vert[min(r,valve(j))][l+d]=0;}
        }
        ready.assign(K,q);awake.assign(K,false);
        vector<int> remaining=count;
        for(int t=0;t<H;++t){
            const auto r=recipes[t];
            if(r[0]==255){
                pour(2,0,r[1]);serve();continue;
            }
            vector<pair<int,int>> links;
            for(int j=0;j<q;++j){
                int k=r[j],v=valve(k),z=left(k);
                if(!awake[k]){
                    awake[k]=true;
                    pour(donor(k),z,k);pour(donor(k),z,k);
                    for(int i=0;i<q;++i)edge(donor(k),z+i,v,z+i);
                }
                assert(ready[k]>0);const int a=z+q-ready[k];--ready[k];--remaining[k];
                edge(v,a,bus(k),a);links.push_back({k,a});
            }
            serve();
            for(auto [k,x]:links)edge(valve(k),x,bus(k),x);
            int prev=-1;
            for(auto [k,x]:links)if(k!=prev){
                if(ready[k]==0){
                    if(remaining[k]>0){
                        const int r=donor(k),v=valve(k),z=left(k);
                        for(int j=0;j<q;++j)edge(r,z+j,v,z+j);
                        pour(r,z,k);
                        for(int j=0;j<q;++j)edge(r,z+j,v,z+j);
                    }
                    ready[k]=q;
                }
                prev=k;
            }
        }
    }
    long long solve(int z,Clock::time_point stop,bool use_kd=true){
        q=z;per=(N-1)/q;if(!per)return LLONG_MAX;
        bands=(K+per-1)/per;
        if(!arrangement(N,bands))return LLONG_MAX;
        long long combos=1;
        for(int i=1;i<=q;++i)combos=combos*(K+i-1)/i;
        if(combos>275000)return LLONG_MAX;
        const int dose_bound=(T-2*H-(3*q+3)*K)/(4*q);
        const int nd=min(H,max(0,dose_bound));
        if(nd<=0)return LLONG_MAX;
        vector<Recipe> bank;
        array<uint8_t,10> ids{};vector<int> alloc(K);
        const auto make=[&](auto&& self,int l,int at,C sum,uint64_t lo,uint64_t hi)->void{
            if(at==q){bank.push_back({float(sum[0]/q),float(sum[1]/q),float(sum[2]/q),lo,hi,ids,int(bank.size())});return;}
            for(int j=l;j<K;++j){
                ids[at]=uint8_t(j);
                C a=sum;for(int m=0;m<3;++m)a[m]+=tube[j][m];
                self(self,j,at+1,a,lo+(j<12?(1ULL<<(5*j)):0),hi+(j>=12?(1ULL<<(5*(j-12))):0));
            }
        };
        make(make,0,0,C{},0,0);
        if(Clock::now()>=stop)return LLONG_MAX;
        optional<Tree> tree;
        if(use_kd)tree.emplace(bank);
        double err=0.;
        auto norm=[](C a,C b){double s=0.;for(int j=0;j<3;++j)s+=(a[j]-b[j])*(a[j]-b[j]);return s;};
        vector<int> single(H);vector<double> sd(H);vector<pair<double,int>> difficult;
        for(int i=0;i<H;++i){
            sd[i]=DBL_MAX;for(int j=0;j<K;++j){double v=norm(tube[j],target[i]);if(v<sd[i])sd[i]=v,single[i]=j;}
            difficult.emplace_back(-sd[i],i);
        }
        sort(difficult.begin(),difficult.end());vector<unsigned char> dose(H);
        for(int i=0;i<nd;++i)dose[difficult[i].second]=1;
        ready.assign(K,q);count.assign(K,0);recipes.clear();
        // Generate the lane guard instead of relying on a literal width.
        uint64_t ga=0,gb=0;
        for(int j=0;j<K;++j)if(j<12)ga|=1ULL<<(5*j+4);else gb|=1ULL<<(5*(j-12)+4);
        for(int i=0;i<H;++i){
            if(!(i&15)&&Clock::now()>=stop)return LLONG_MAX;
            double e=sd[i];int best=-1;
            if(dose[i]){
                uint64_t av0=ga,av1=gb;
                for(int j=0;j<K;++j)if(j<12)av0|=uint64_t(ready[j])<<(5*j);else av1|=uint64_t(ready[j])<<(5*(j-12));
                const float x=target[i][0],y=target[i][1],z=target[i][2];
                int j=-1;
                if(tree)tree->query({x,y,z},0,av0,av1,ga,gb,e,best);
                else for(const auto& r:bank){
                    ++j;
                    float dx=r.x-x,dy=r.y-y,dz=r.z-z;
                    float dd=dx*dx+dy*dy+dz*dz;
                    if(dd>=e||((av0-r.lo)&ga)!=ga||((av1-r.hi)&gb)!=gb)continue;
                    e=dd;best=j;
                }
            }
            if(best<0){
                array<uint8_t,10> a{};a[0]=255;a[1]=single[i];recipes.push_back(a);err+=sqrt(sd[i]);
            }else{
                const auto& a=bank[best].ids;recipes.push_back(a);C result{};
                for(int j=0;j<q;++j){
                    int k=a[j];--ready[k];++count[k];
                    for(int m=0;m<3;++m)result[m]+=tube[k][m]/q;
                }
                for(int j=0;j<q;++j)if(!ready[a[j]])ready[a[j]]=q;
                err+=sqrt(norm(result,target[i]));
            }
        }
        emit();assert(int(ops.size())<=T);
        return 1+1LL*D*(pours-H)+llround(1e4*err);
    }
    void print()const{
        for(const auto& z:horiz)for(int j=0;j<int(z.size());++j)cout<<z[j]<<(j+1==int(z.size())?'\n':' ');
        for(const auto& z:vert)for(int j=0;j<int(z.size());++j)cout<<z[j]<<(j+1==int(z.size())?'\n':' ');
        for(auto [op,r,c,k,d]:ops){cout<<op<<' '<<r<<' '<<c;if(op==1)cout<<' '<<k;if(op==4)cout<<' '<<k<<' '<<d;cout<<'\n';}
    }
};

pair<long long,Plate> plan(Plate source,Clock::time_point stop){
    vector<pair<double,int>> schedule;
    for(int q=2;q<=10;++q){
        int per=(source.N-1)/q;
        if(!per||!dose48::arrangement(source.N,(source.K+per-1)/per))continue;
        int slots=max(0,min(source.H,(source.T-2*source.H-(3*q+3)*source.K)/(4*q)));
        if(slots<source.H*3/5)continue;
        // Favor finer resolution if enough deliveries can fit. Try only
        // measurable, turn-feasible options, not a formula for adoption.
        schedule.emplace_back(-double(slots*slots)*q/(source.H*source.H),q);
    }
    sort(schedule.begin(),schedule.end());
    long long score=LLONG_MAX;Plate best;
    for(auto [priority,q]:schedule){
        if(Clock::now()>=stop)break;
        auto p=source;auto x=p.solve(q,stop);
        if(x<score)score=x,best=std::move(p);
    }
    return {score,std::move(best)};
}

}
// https://github.com/tokotoko7777/ahc-workspace
#include <cassert>
#include <cstdint>

namespace ahc {
/// Counters for lazily refilled batches of identical capacity.
/// A successful draw cannot span a batch boundary. "ready" includes the next
/// full batch if there is no partial batch, even if it has not been filled yet.
struct BatchUsage {
    std::uint64_t fills, depleted, ready;
};
constexpr BatchUsage batch_usage(std::uint64_t capacity,std::uint64_t units_used) {
    assert(capacity);
    const auto m=units_used/capacity,r=units_used%capacity;
    return {m+std::uint64_t(r!=0),m,capacity-r};
}
struct BatchDrawDelta {
    bool allowed=false, new_batch=false, depleted=false;
};
constexpr BatchDrawDelta batch_draw(std::uint64_t capacity,std::uint64_t units_used,std::uint64_t take) {
    assert(capacity);
    const auto r=units_used%capacity, ready=capacity-r;
    if(!take||take>ready)return {};
    return {true,r==0,take==ready};
}
} // namespace ahc
// A contiguous pure-dose lane next to an always empty collector after each serving.
// Uses the original Plate geometry interface, and leaves recipes unchanged.
namespace strip48 {
using namespace std;
struct Size {
    int ops=0, pours=0, mixed=0;
    vector<int> units, occurs;
};
template<class Plate> Size size_of(const Plate& p,bool direct,bool moving=false) {
    assert(!moving||direct);
    Size s;
    s.units.assign(p.K,0);s.occurs.assign(p.K,0);
    vector<int> last(p.K,-1);
    for(int t=0;t<p.H;++t){
        const auto& r=p.recipes[t];
        if(r[0]==255) continue;
        ++s.mixed;
        for(int j=0;j<p.q;++j){
            int k=r[j];assert(0<=k&&k<p.K);
            ++s.units[k];s.occurs[k]+=(last[k]!=t);last[k]=t;
        }
    }
    s.pours=p.H-s.mixed;s.ops=2*(p.H-s.mixed)+s.mixed;
    for(int k=0;k<p.K;++k){
        int u=s.units[k],n=s.occurs[k];
        if(u){
            const auto summary=ahc::batch_usage(p.q,u);
            const int cycles=summary.fills,exhausted=summary.depleted;
            s.pours+=cycles+!direct;
            s.ops+=moving?2*n-exhausted+2*cycles-1:4*n-exhausted+(direct?0:2*cycles);
        }
    }
    return s;
}
template<class Plate> void emit(Plate& p, const Size& b, bool direct, bool compact=false) {
    assert(!compact||direct);
    const auto row=[&](int k){int g=k/p.per;return compact?3*(g/2)+((g&1)?2:0):p.valve(k);};
    const auto highway=[&](int k){int g=k/p.per;return compact?3*(g/2)+1:p.bus(k);};
    p.horiz.assign(p.N,vector<int>(p.N-1,1));p.vert.assign(p.N-1,vector<int>(p.N,1));
    for(int r=0;r+1<p.N;++r)p.vert[r][0]=0; // common path
    for(int band=0;band<p.bands;++band){
        const int r=highway(band*p.per);
        assert(r<p.N&&row(band*p.per)<p.N);
        fill(p.horiz[r].begin(),p.horiz[r].end(),0);
    }
    p.ops.clear();p.ops.reserve(b.ops);p.pours=p.used=0;p.count=b.units;
    p.ready.assign(p.K,p.q);p.awake.assign(p.K,false);
    for(int k=0;k<p.K;++k)if(b.units[k]){
        ++p.used;
        int donor=p.donor(k),v=row(k),l=p.left(k),r=l+p.q-1;
        assert(1<=l&&r<p.N);
        for(int c=l;c<r;++c)p.horiz[v][c]=0;
        if(!direct){
            for(int c=l;c<r;++c)p.horiz[donor][c]=0;
            // Exactly one reserve/strip edge; all strip/collector edges closed.
            p.vert[min(donor,v)][r]=0;
        }
    }
    vector<int> remaining=b.units;
    vector<int> used_now(p.K);
    vector<array<int,3>> links;links.reserve(p.q);
    vector<int> used_tubes;used_tubes.reserve(p.q);
    for(int t=0;t<p.H;++t){
        const auto& r=p.recipes[t];
        if(r[0]==255){
            p.pour(2,0,r[1]);p.serve();continue;
        }
        used_tubes.clear();
        for(int j=0;j<p.q;++j){
            int k=r[j];
            if(!used_now[k]++)used_tubes.push_back(k);
        }
        links.clear();
        for(int k:used_tubes){
            int d=p.donor(k),v=row(k),l=p.left(k),bus=highway(k),right=l+p.q-1;
            int first=right+1-p.ready[k],last=first+used_now[k]-1;
            assert(l<=first&&last<=right);
            if(!p.awake[k]){
                assert(first==l);
                p.awake[k]=true;
                if(direct)p.pour(v,l,k);
                else {p.pour(d,l,k);p.pour(d,l,k);p.edge(d,right,v,right);}
            }
            if(last<right)p.edge(v,last,v,last+1); // disconnect selected k cells before opening bus
            p.edge(v,first,bus,first);
            links.push_back({k,first,last});
            p.ready[k]-=used_now[k];remaining[k]-=used_now[k];used_now[k]=0;
        }
        p.serve();
        for(auto [k,first,last]:links)p.edge(row(k),first,highway(k),first);
        for(auto [k,first,last]:links){
            int d=p.donor(k),v=row(k),l=p.left(k),right=l+p.q-1;
            if(first>l)p.edge(v,first-1,v,first); // connect two empty intervals
            if(!p.ready[k]){
                if(remaining[k]>0){
                    if(direct)p.pour(v,l,k);
                    else {p.edge(d,right,v,right);p.pour(d,l,k);p.edge(d,right,v,right);}
                }
                p.ready[k]=p.q;
            }
        }
    }
    assert(p.pours==b.pours&&int(p.ops.size())==b.ops);
}

// Same connected strip but keep the prefix open to the collector.
// Move its sole closed seam (or the initial fixed outlet) forward, never
// closing/opening around every serving. Refill only after a complete serving.
template<class Plate> void emit_moving(Plate& p,const Size& s,bool compact) {
    const auto row=[&](int k){int g=k/p.per;return compact?3*(g/2)+((g&1)?2:0):p.valve(k);};
    const auto highway=[&](int k){int g=k/p.per;return compact?3*(g/2)+1:p.bus(k);};
    p.horiz.assign(p.N,vector<int>(p.N-1,1));p.vert.assign(p.N-1,vector<int>(p.N,1));
    for(int r=0;r+1<p.N;++r)p.vert[r][0]=0;
    for(int band=0;band<p.bands;++band){
        const int r=highway(band*p.per);
        assert(r<p.N&&row(band*p.per)<p.N);
        fill(p.horiz[r].begin(),p.horiz[r].end(),0);
    }
    p.ops.clear();p.ops.reserve(s.ops);p.pours=p.used=0;p.count=s.units;
    p.ready.assign(p.K,p.q);p.awake.assign(p.K,false);
    for(int k=0;k<p.K;++k)if(s.units[k]){
        ++p.used;
        const int v=row(k),l=p.left(k),r=l+p.q-1;
        assert(1<=l&&r<p.N);
        for(int c=l;c<r;++c)p.horiz[v][c]=0;
    }
    vector<int> remaining=s.units,used_now(p.K);
    vector<int> chosen;chosen.reserve(p.q);
    for(int t=0;t<p.H;++t){
        const auto& recipe=p.recipes[t];
        if(recipe[0]==255){
            p.pour(2,0,recipe[1]);p.serve();continue;
        }
        chosen.clear();
        for(int j=0;j<p.q;++j){int k=recipe[j];if(!used_now[k]++)chosen.push_back(k);}
        for(int k:chosen){
            const int v=row(k),l=p.left(k),right=l+p.q-1;
            const int first=right+1-p.ready[k],last=first+used_now[k]-1;
            assert(l<=first&&last<=right);
            if(!p.awake[k]){
                // This strip was never connected to the collector.
                assert(first==l);
                p.awake[k]=true;p.pour(v,l,k);
            }
            if(last<right)p.edge(v,last,v,last+1); // isolate still-live suffix before opening
            if(first==l)p.edge(v,l,highway(k),l); // the opening for a newly full strip
            else p.edge(v,first-1,v,first); // earlier spent part can stay on the collector
            p.ready[k]-=used_now[k];remaining[k]-=used_now[k];used_now[k]=0;
        }
        p.serve();
        // All open prefixes and the collector are dry now (never refill halfway through taking a recipe).
        for(int k:chosen)if(!p.ready[k]&&remaining[k]>0){
            const int v=row(k),l=p.left(k);
            p.edge(v,l,highway(k),l);p.pour(v,l,k);p.ready[k]=p.q;
        }
    }
    assert(p.pours==s.pours&&int(p.ops.size())==s.ops);
}
} // namespace strip48
#include <fstream>
#include <memory>
#include <ctime>
namespace residue48 {
using namespace std;
using dose48::Plate;
using dose48::C;
struct Budget{
    int need=0,ops=0,active=0,first=0,refills=0;
};
static int ceil_by(int u,int q){return (u+q-1)/q;}
static Budget budget(const vector<int>& amounts,int q,int h,int mixed){
    Budget out;out.need=h-mixed;out.ops=2*(h-mixed)+(2*q+1)*mixed;
    for(int v:amounts)if(v){
        const int ref=ceil_by(v,q)-1;
        out.need+=2+ref;out.ops+=q+2+(2*q+1)*ref;++out.active;out.first+=2;out.refills+=ref;
    }
    return out;
}
static int channel_turns(int v,int q){
    return v>0?q+2+(2*q+1)*(ceil_by(v,q)-1):0;
}
static int channel_pours(int v,int q){
    return v>0?ceil_by(v,q)+1:0;
}
static double dist(const C& a,const C& b){
    double d=0.;
    for(int j=0;j<3;++j){const double v=a[j]-b[j];d+=v*v;}
    return sqrt(d);
}
struct Check {
    vector<int> amounts;
    vector<double> error;
    int mixed=0;
    double E=0.;
    Budget b;
    long long score=0;
};
static Check inspect(const Plate& p){
    assert(int(p.recipes.size())==p.H&&p.q>=2&&p.q<=10);
    Check a;a.amounts.assign(p.K,0);a.error.resize(p.H);
    for(int i=0;i<p.H;++i){
        auto r=p.recipes[i];C x{};
        if(r[0]==255){assert(r[1]<p.K);x=p.tube[r[1]];}
        else{
            ++a.mixed;
            vector<int> t(p.K);
            for(int j=0;j<p.q;++j){
                assert(r[j]<p.K);
                ++t[r[j]];
                for(int k=0;k<3;++k)x[k]+=p.tube[r[j]][k]/p.q;
            }
            for(int k=0;k<p.K;++k){
                const int ready=p.q-a.amounts[k]%p.q;
                assert(t[k]<=ready);
                a.amounts[k]+=t[k];
            }
        }
        a.error[i]=dist(x,p.target[i]);a.E+=a.error[i];
    }
    a.b=budget(a.amounts,p.q,p.H,a.mixed);
    assert(a.b.need>=p.H&&a.b.ops<=p.T);
    a.score=1+1LL*p.D*(a.b.need-p.H)+llround(1e4*a.E);
    return a;
}
struct Term{int at,s,old_a;array<double,11> e;};
struct Trace{uint8_t from=255,x=255;};
struct Cache {
    struct Step {std::array<uint8_t,11> next{};uint8_t first=0,last=0;};
    const int q;std::vector<Step> list;
    explicit Cache(int Q):q(Q),list(Q*(Q+1)*(4*Q)) {
        for(int mod=0;mod<q;++mod)for(int s=0;s<=q;++s)for(int at=0;at<4*q;++at){
            const int flags=at/q,ra=at%q,rb=(mod+q-ra)%q;
            auto& b=list[(mod*(q+1)+s)*(4*q)+at];
            b.first=max(0,s-(q-rb));b.last=min(s,q-ra)+1;
            if(b.first>b.last)b.first=b.last;
            for(int x=b.first;x<b.last;++x){
                const int y=s-x,flag=flags|(x>0?1:0)|(y>0?2:0);
                b.next[x]=(ra+x)%q+flag*q;
            }
        }
    }
    const Step* begin(int mod,int s)const{return &list[(mod*(q+1)+s)*(4*q)];}
};
static const Cache& transitions(int q){
    static std::array<std::unique_ptr<const Cache>,11> caches;
    if(!caches[q])caches[q]=std::make_unique<const Cache>(q);
    return *caches[q];
}
struct Pick {
    vector<Term> terms;
    vector<int> take;
    long long cost=LLONG_MAX;
    double error=DBL_MAX;
    int pours=0,ops=0,arcs=0,merged=0,pruned_lanes=0,terminal=0,bound_reject=0;
};
static Pick optimize(const Plate& p,const Check& base,int a,int b,bool errors_only=false,bool speed=false,bool cutoff=false){
    Pick out;const int q=p.q;
    double inert=0;
    int sum=0;
    for(int i=0;i<p.H;++i){
        const auto& old=p.recipes[i];
        if(old[0]==255){inert+=base.error[i];continue;}
        int s=0,old_a=0;C other{};
        for(int j=0;j<q;++j){
            const int v=old[j];
            if(v==a||v==b){++s;old_a+=v==a;}
            else if(!speed)for(int k=0;k<3;++k)other[k]+=p.tube[v][k]/q;
        }
        if(!s){inert+=base.error[i];continue;}
        if(speed)for(int j=0;j<q;++j){
            const int v=old[j];if(v==a||v==b)continue;
            for(int k=0;k<3;++k)other[k]+=p.tube[v][k]/q;
        }
        Term now{i,s,old_a,{}};
        for(int x=0;x<=s;++x){
            C c=other;
            for(int k=0;k<3;++k)c[k]+=(p.tube[a][k]*x+p.tube[b][k]*(s-x))/q;
            now.e[x]=dist(c,p.target[i]);
        }
        out.terms.push_back(now);sum+=s;
    }
    if(out.terms.empty()){
        out.cost=base.score;out.error=base.E;out.ops=base.b.ops;out.pours=base.b.need;
        return out;
    }
    const int past_pours=base.b.need-channel_pours(base.amounts[a],q)-channel_pours(base.amounts[b],q);
    const int past_ops=base.b.ops-channel_turns(base.amounts[a],q)-channel_turns(base.amounts[b],q);
    cutoff &= !errors_only;
    const int m=out.terms.size();
    vector<array<double,3>> suffix;
    vector<array<uint16_t,2>> safe;
    const double other_price=1+1LL*p.D*(past_pours+ceil_by(sum,q)-p.H);
    if(cutoff){
        suffix.resize(m+1);
        safe.resize(m+1);
        safe[m][0]=safe[m][1]=(1U<<q)-1;
        for(int i=m;i--;){
            const auto& t=out.terms[i];
            double minerr=DBL_MAX;
            for(int x=0;x<=t.s;++x)minerr=min(minerr,t.e[x]);
            suffix[i][0]=suffix[i+1][0]+minerr;
            suffix[i][1]=suffix[i+1][1]+t.e[t.s];
            suffix[i][2]=suffix[i+1][2]+t.e[0];
            for(int v=0;v<2;++v)for(int r=0;r<q;++r){
                if(r+t.s>q)continue;
                if((safe[i+1][v]>>((r+t.s)%q))&1)
                    safe[i][v]|=1U<<r;
            }
        }
    }
    constexpr int capacity=40;
    array<double,capacity> current,next;
    vector<array<Trace,capacity>> history(out.terms.size());
    current.fill(DBL_MAX);current[0]=0;
    int total=0;
    const Cache* cache=speed?&transitions(q):nullptr;
    for(int layer=0;layer<int(out.terms.size());++layer){
        const auto& term=out.terms[layer];
        next.fill(DBL_MAX);
        const auto canBeat=[&](int at){
            if(!cutoff)return true;
            const int flags=at/q,ra=at%q;
            double lb=suffix[layer][0]*1e4+2*p.D;
            // A one-color suffix has fixed choices. Check whether staying
            // with one active color until the end is physically possible.
            if(!(flags&2)&&((safe[layer][0]>>ra)&1))
                lb=min(lb,suffix[layer][1]*1e4+p.D);
            if(!(flags&1)){
                const int rb=(total%q+q-ra)%q;
                if((safe[layer][1]>>rb)&1)
                    lb=min(lb,suffix[layer][2]*1e4+p.D);
            }
            const double lower=other_price+lb+(inert+current[at])*1e4;
            const bool ok=lower<=base.score+.50001;
            out.bound_reject+=!ok;
            return ok;
        };
        if(cache){
            const auto table=cache->begin(total%q,term.s);
            for(int at=0;at<4*q;++at)if(current[at]!=DBL_MAX&&canBeat(at)){
                const auto& step=table[at];
                out.pruned_lanes+=term.s+1-(step.last-step.first);
                for(int x=step.first;x<step.last;++x){
                    const auto dest=step.next[x];const double value=current[at]+term.e[x];
                    out.merged+=next[dest]!=DBL_MAX;++out.arcs;
                    if(value>=next[dest])continue;
                    next[dest]=value;history[layer][dest]={uint8_t(at),uint8_t(x)};
                }
            }
        }else for(int at=0;at<4*q;++at)if(current[at]!=DBL_MAX&&canBeat(at)){
            const int flags=at/q,ra=at%q,rb=(total%q+q-ra)%q;
            for(int x=0;x<=term.s;++x){
                const int y=term.s-x;
                if(x>q-ra||y>q-rb){++out.pruned_lanes;continue;}
                const int mask=flags|(x>0?1:0)|(y>0?2:0);
                const int there=(ra+x)%q+mask*q;
                const double value=current[at]+term.e[x];
                out.merged+=next[there]!=DBL_MAX;
                ++out.arcs;
                if(value>=next[there])continue;
                next[there]=value;history[layer][there]={uint8_t(at),uint8_t(x)};
            }
        }
        current=next;total+=term.s;
    }
    assert(total==sum);
    int last=-1;
    for(int t=0;t<4*q;++t)if(current[t]!=DBL_MAX){
        const int ra=t%q,rb=(total%q+q-ra)%q,flag=t/q;
        const int ca=(q-ra)%q,cb=(q-rb)%q;
        const int active=popcount(unsigned(flag));
        assert((total+ca+cb)%q==0);
        const int ceil_sum=(total+ca+cb)/q;
        const int extra=ceil_sum-active;
        assert(extra>=0);
        const int op=past_ops+(q+2)*active+(2*q+1)*extra;
        if(op>p.T)continue;
        const int pours=past_pours+active+ceil_sum;
        const double err=inert+current[t];
        const long long cost=1+1LL*p.D*(pours-p.H)+llround(1e4*err);
        ++out.terminal;
        const bool merit=last==-1||(errors_only?
               tuple{err,cost,op}<tuple{out.error,out.cost,out.ops}:
               tuple{cost,op,err}<tuple{out.cost,out.ops,out.error});
        if(merit){last=t;out.ops=op;out.pours=pours;out.cost=cost;out.error=err;}
    }
    assert(last>=0&&(!errors_only?out.cost<=base.score:out.error<=base.E+1e-10));
    out.take.resize(out.terms.size());
    for(int i=int(out.terms.size())-1;i>=0;--i){
        auto t=history[i][last];assert(t.from!=255&&t.x<=out.terms[i].s);
        out.take[i]=t.x;last=t.from;
    }
    assert(last==0);
    return out;
}
static void apply(Plate& p,const Pick&pck,int a,int b){
    for(int i=0;i<int(pck.terms.size());++i){
        const auto& t=pck.terms[i];
        const auto take=pck.take[i];
        if(t.old_a==take)continue;
        auto& r=p.recipes[t.at];
        int s=0;
        for(int j=0;j<p.q;++j)if(r[j]!=a&&r[j]!=b)r[s++]=r[j];
        for(int j=0;j<take;++j)r[s++]=uint8_t(a);
        for(int j=0;j<t.s-take;++j)r[s++]=uint8_t(b);
        assert(s==p.q);
        sort(r.begin(),r.begin()+p.q);
    }
}
struct Metric {
    int pairs=0, accepted=0, actions=0, paidSaved=0,maxDelta=0, errors_go_up=0;
    long long arcs=0, merged=0, rejected=0, floor_rejected=0;
};
static Check polish(Plate& p,bool errors_only,Metric&m,bool fast=false,bool bound=false,dose48::Clock::time_point stop=dose48::Clock::time_point::max()){
    auto now=inspect(p);
    vector<tuple<int,double,int,int>> pairs;
    for(int a=0;a<p.K;++a)for(int b=a+1;b<p.K;++b){
        if(now.amounts[a]+now.amounts[b]==0)continue;
        int r=(p.q-now.amounts[a]%p.q)%p.q+(p.q-now.amounts[b]%p.q)%p.q;
        pairs.emplace_back(-r,dist(p.tube[a],p.tube[b]),a,b);
    }
    sort(pairs.begin(),pairs.end());
    for(auto [_,d,a,b]:pairs){
        if(dose48::Clock::now()>=stop)break;
        ++m.pairs;
        auto best=optimize(p,now,a,b,errors_only,fast,bound);
        m.arcs+=best.arcs;m.merged+=best.merged;m.rejected+=best.pruned_lanes;m.floor_rejected+=best.bound_reject;
        if(tuple{best.cost,best.ops}>=tuple{now.score,now.b.ops})continue;
        int touches=0;for(int i=0;i<int(best.take.size());++i)touches+=best.terms[i].old_a!=best.take[i];
        if(!touches)continue;
        apply(p,best,a,b);
        auto next=inspect(p);
        assert(next.b.ops==best.ops&&next.b.need==best.pours&&abs(next.E-best.error)<1e-9);
        assert(next.score==best.cost&&next.score<=now.score);
        m.actions+=touches;m.paidSaved+=now.b.need-next.b.need;
        m.errors_go_up+=next.E>now.E+1e-12; ++m.accepted;
        now=move(next);
    }
    p.ops.clear();p.pours=0;p.used=0;p.count=now.amounts;
    p.emit();
    assert(p.pours==now.b.need&&int(p.ops.size())==now.b.ops&&p.used==now.b.active);
    return now;
}
static void emit(const Plate& p,const Check& c,const string& out,const string& arm){
    ofstream file(out+"."+arm+".out");assert(file);
    auto* old=cout.rdbuf(file.rdbuf());p.print();cout.rdbuf(old);
    cout<<setprecision(12)<<"result "<<arm<<' '<<c.score<<' '<<c.b.need<<' '<<c.b.ops<<' '<<c.b.active<<' '<<c.mixed<<' '<<c.E<<'\n';
}
}

#ifndef AHC048_ARM
#define AHC048_ARM 17
#endif
#ifndef AHC048_UNIT
#include <bit>
static void trace_add(uint64_t& h,uint64_t v) {
    h^=v+0x9e3779b97f4a7c15ULL+((h<<6)|(h>>58));h*=0x100000001b3ULL;
}
static uint64_t trace_plan(const split_reserve::Plan& p){
    uint64_t x=0x21e2ba9321842ULL;
    trace_add(x,p.cells);trace_add(x,p.pours);trace_add(x,p.absolute);
    for(auto [op,a,b,k]:p.events){
        trace_add(x,unsigned(op));trace_add(x,unsigned(a));trace_add(x,unsigned(b));trace_add(x,unsigned(k));
    }
    return x;
}
static void print_integer(std::ostream& out,int n,const split_reserve::Plan& p) {
    const int bin=n/p.cells;
    for(int i=0;i<n;++i)for(int j=0;j<n-1;++j)
        out<<((j+1)%p.cells==0||j+1>=p.cells*bin)<<(j+2==n?'\n':' ');
    for(int i=0;i<n-1;++i)for(int j=0;j<n;++j)
        out<<1<<(j+1==n?'\n':' ');
    for(auto [op,a,b,k]:p.events) {
        out<<op<<' '<<a/n<<' '<<a%n;
        if(op==1)out<<' '<<k;
        if(op==4)out<<' '<<b/n<<' '<<b%n;
        out<<'\n';
    }
}
// Four fixed pigment types; official generator uses integer coordinates / 100000.
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <limits>

namespace tetra48 {
using I=std::int64_t;
using V=std::array<I,3>;
using W=std::array<int,4>;
inline constexpr I INF=std::numeric_limits<I>::max();
struct Input { int q; W cap; std::array<V,4> tube; V goal; };
struct Answer {
    I error=INF;W weight{};
    friend bool operator==(const Answer&,const Answer&)=default;
    bool feasible()const{return error<INF;}
};
struct Count { std::uint64_t pairs=0, evaluations=0, flat=0, boundaries=0, bisectors=0; };
inline I dot(const V& a,const V& b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
inline V sub(const V& a,const V& b){return {a[0]-b[0],a[1]-b[1],a[2]-b[2]};}
inline V addmul(const V& a,const V& b,I t){return {a[0]+b[0]*t,a[1]+b[1]*t,a[2]+b[2]*t};}
inline V scale(const V& a,I t){return {a[0]*t,a[1]*t,a[2]*t};}
inline I error(const Input& p,const W& w){
    const V d=scale(p.goal,-p.q);
    const V r=addmul(addmul(addmul(addmul(d,p.tube[0],w[0]),p.tube[1],w[1]),p.tube[2],w[2]),p.tube[3],w[3]);
    return dot(r,r);
}
inline bool legal(const Input& p,const W& u){
    int total=0;
    for(int i=0;i<4;++i){if(u[i]<0||u[i]>p.cap[i])return false;total+=u[i];}
    return p.q==total;
}
inline bool feasible_instance(const Input& p){
    assert(1<=p.q&&p.q<=120);
    for(int i:p.cap)assert(0<=i&&i<=p.q);
    for(const auto& c:p.tube)for(auto z:c)assert(0<=z&&z<=1'000'000);
    for(auto z:p.goal)assert(0<=z&&z<=1'000'000);
    return p.cap[0]+p.cap[1]+p.cap[2]+p.cap[3]>=p.q;
}
/// Independent enumeration in the exact legacy sorted-token order.
/// Same mixture-color/distance ties choose the sorted tube-index string that is first.
inline Answer exhaustive(const Input& p,Count* c=nullptr){
    if(!feasible_instance(p))return {};
    Answer r;
    for(int a=p.cap[0];a>=0;--a)
        for(int b=std::min(p.q-a,p.cap[1]);b>=0;--b)
            for(int x=std::min(p.q-a-b,p.cap[2]);x>=0;--x){
                const int y=p.q-a-b-x;
                if(y>p.cap[3])break;
                const W w={a,b,x,y};const I e=error(p,w);
                if(c)++c->evaluations;
                if(e<r.error){r.error=e;r.weight=w;}
            }
    return r;
}
/// Number of feasible outer pairs for this choice of enumerated coordinates.
/// It uses a closed-form count and does not enumerate the other two.
inline I pair_volume(int q,int a,int b,int other){
    const auto unbounded=[](I x)->I{return x<0?0:(x+1)*(x+2)/2;};
    const auto count=[&](I x)->I{
        return unbounded(x)-unbounded(x-a-1)-unbounded(x-b-1)+unbounded(x-a-b-2);
    };
    return count(q)-count(q-other-1);
}
inline std::array<int,4> order(const Input& p,bool adaptive){
    std::array<int,4> choice{0,1,2,3};
    if(!adaptive)return choice;
    I smallest=INF;
    for(int i=0;i<4;++i)for(int j=i+1;j<4;++j){
        const auto v=pair_volume(p.q,p.cap[i],p.cap[j],p.cap[0]+p.cap[1]+p.cap[2]+p.cap[3]-p.cap[i]-p.cap[j]);
        if(v<smallest){
            smallest=v;choice[0]=i;choice[1]=j;
            for(int x=0,id=2;x<4;++x)if(x!=i&&x!=j)choice[id++]=x;
        }
    }
    return choice;
}
/// Fix the first two counts; minimize the one remaining integer coordinate.
/// The optimized arm selects exactly one representative of any tie.
template<bool Adaptive,bool OneEval>
inline Answer nearest(const Input& p,Count* c=nullptr){
    if(!feasible_instance(p))return {};
    auto [i,j,k,l]=order(p,Adaptive);assert(k<l);
    const auto a=sub(p.tube[i],p.tube[l]),b=sub(p.tube[j],p.tube[l]),u=sub(p.tube[k],p.tube[l]);
    const auto r=scale(sub(p.tube[l],p.goal),p.q);
    const I A=dot(u,u),db=dot(b,u);
    const int cap0=p.cap[i],cap1=p.cap[j],cap2=p.cap[k],cap3=p.cap[l];
    const int lo=std::max(0,p.q-cap1-cap2-cap3),hi=cap0;
    Answer res;
    for(int x=lo;x<=hi;++x){
        const int total=p.q-x,bl=std::max(0,total-cap2-cap3),bh=std::min(total,cap1);
        const auto dx=addmul(r,a,x);
        auto d=addmul(dx,b,bl);I n=-dot(d,u);
        for(int y=bl;y<=bh;++y,d=addmul(d,b,1),n-=db){
            if(c)++c->pairs;
            const int left=std::max(0,total-y-cap3),right=std::min(total-y,cap2);
            auto offer=[&](int step){
                const auto residual=addmul(d,u,step);
                const I z=dot(residual,residual);
                W w{};w[i]=x;w[j]=y;w[k]=step;w[l]=total-y-step;
                if(c)++c->evaluations;
                if(z<res.error||(z==res.error&&w>res.weight))res={z,w};
            };
            if(A==0){if(c)++c->flat;offer(right);continue;}
            if(n<=I(left)*A){if(c)++c->boundaries;offer(left);continue;}
            if(n>=I(right)*A){if(c)++c->boundaries;offer(right);continue;}
            // Inside the integer interval, n >= 0 and exact floor division is safe.
            const int below=int(n/A);
            const auto mod=n-I(below)*A;
            if(c&&mod*2==A)++c->bisectors;
            if constexpr(OneEval){offer(below+int(mod*2>=A));}
            else{offer(below);if(mod)offer(below+1);}
        }
    }
    return res;
}
} // namespace tetra48


namespace pathdose48 {
using namespace std;
struct Layout {
    int n=0,spine=0;
    vector<vector<int>> paths;
};
/// Independent colored paths, joined only through a port at the first cell.
/// Every other grid adjacency may remain a wall, even on folded paths.
static Layout path_layout(int n,int k,int q,int spine) {
    assert(0<=spine&&spine<n&&q>0);
    Layout b{n,spine,{}};
    for(auto [dir,w]:array<pair<int,int>,2>{{{-1,spine},{1,n-1-spine}}}){
        if(!w)continue;
        const int height=(q+w-1)/w;
        for(int r=0;r+height<=n&&int(b.paths.size())<k;r+=height){
            vector<int> p;p.reserve(q);
            for(int a=0;a<q;++a){
                const int dr=a/w,j=a%w;
                const int col=spine+dir*(1+((dr&1)?w-1-j:j));
                p.push_back((r+dr)*n+col);
            }
            b.paths.push_back(move(p));
        }
    }
    return b;
}
static Layout choose_layout(int n,int k,int q) {
    Layout a{n,0,{}};
    for(int c=0;c<n;++c){
        auto b=path_layout(n,k,q,c);
        if(b.paths.size()>a.paths.size())a=move(b);
        if(int(a.paths.size())==k)break;
    }
    return a;
}
template<class Plate>
void emit(Plate& p,const strip48::Size& s,const Layout& g){
    const int n=p.N,q=p.q;
    assert(g.n==p.N&&int(g.paths.size())==p.K);
    p.horiz.assign(n,vector<int>(n-1,1));p.vert.assign(n-1,vector<int>(n,1));
    p.ops.clear();p.ops.reserve(s.ops);p.pours=p.used=0;p.count=s.units;
    p.ready.assign(p.K,q);p.awake.assign(p.K,false);
    for(int r=0;r+1<n;++r)p.vert[r][g.spine]=0;
    const auto open=[&](int a,int b){
        int r=a/n,c=a%n,x=b/n,y=b%n;
        assert(abs(r-x)+abs(c-y)==1);
        (r==x?p.horiz[r][min(c,y)]:p.vert[min(r,x)][c])=0;
    };
    const auto edge=[&](int a,int b){
        int r=a/n,c=a%n,x=b/n,y=b%n;
        assert(abs(r-x)+abs(c-y)==1);
        p.edge(r,c,x,y);
    };
    const auto inlet=[&](int a){return a/n*n+g.spine;};
    const auto pour_in=[&](int a,int k){p.pour(a/n,a%n,k);};
    const auto serve=[&](){p.ops.push_back({2,0,g.spine,0,0});};
    vector<bool> all(n*n,false);
    for(int k=0;k<p.K;++k)if(s.units[k]){
        ++p.used;
        const auto& row=g.paths[k];
        assert(int(row.size())==q&&abs(row[0]%n-g.spine)==1);
        for(int j=0;j<q;++j){
            int u=row[j];assert(u>=0&&u<n*n&&u%n!=g.spine&&!all[u]);all[u]=true;
            if(j)open(row[j-1],u);
        }
    }
    vector<int> remaining=s.units,used_now(p.K),chosen;chosen.reserve(min(q,p.K));
    for(int t=0;t<p.H;++t){
        const auto& recipe=p.recipes[t];
        if(recipe[0]==255){p.pour(0,g.spine,recipe[1]);serve();continue;}
        chosen.clear();
        for(int j=0;j<q;++j){int k=recipe[j];if(!used_now[k]++)chosen.push_back(k);}
        for(int k:chosen){
            const auto& row=g.paths[k];
            const int first=q-p.ready[k],last=first+used_now[k]-1;
            assert(0<=first&&last<q);
            if(!p.awake[k]){
                assert(first==0);p.awake[k]=true;
                pour_in(row[0],k);
            }
            if(last+1<q)edge(row[last],row[last+1]);
            edge(first?row[first-1]:inlet(row[0]),row[first]);
            p.ready[k]-=used_now[k];remaining[k]-=used_now[k];used_now[k]=0;
        }
        serve();
        for(int k:chosen)if(!p.ready[k]&&remaining[k]>0){
            const int a=g.paths[k][0];edge(a,inlet(a));pour_in(a,k);p.ready[k]=q;
        }
    }
    assert(p.pours==s.pours&&int(p.ops.size())==s.ops);
}
} // namespace pathdose48

// https://github.com/tokotoko7777/ahc-workspace

namespace path_cross48 {
using namespace std;
struct Request {
    int pure=-1;
    vector<int> k;
};
struct Size {
    vector<int> units;
    int ops=0,pours=0,mixed=0,isolated=0,positive=0,wraps=0,chunks=0,
        depletions=0,leftover=0,detaches=0,cuts=0,opens=0;
};
static Size size_of(int q,int K,const vector<Request>& req){
    assert(q>0&&K>0);
    Size a;a.units.assign(K,0);
    for(const auto& r:req){
        if(r.pure>=0){
            assert(r.pure<K&&all_of(r.k.begin(),r.k.end(),[](int z){return z==0;}));++a.pours;continue;
        }
        assert(int(r.k.size())==K&&accumulate(r.k.begin(),r.k.end(),0)==q);
        ++a.mixed;
        for(int c=0;c<K;++c)if(r.k[c]){
            assert(0<r.k[c]&&r.k[c]<=q);
            ++a.positive;
            a.wraps+=r.k[c]>q-a.units[c]%q;
            a.units[c]+=r.k[c];
        }
    }
    for(int c=0;c<K;++c)if(a.units[c]){
        ++a.isolated;
        const auto b=ahc::batch_usage(q,a.units[c]);
        a.pours+=int(b.fills);a.depletions+=int(b.depleted);
        a.leftover+=q*int(b.fills)-a.units[c];a.detaches+=int(b.fills)-1;
    }
    a.chunks=a.positive+a.wraps;
    a.opens=a.chunks;a.cuts=a.chunks-a.depletions;
    a.ops=int(req.size())+a.pours+a.opens+a.cuts+a.detaches;
    assert(a.leftover==q*(a.pours-int(req.size())));
    return a;
}
template<class Plate>
void emit(Plate& p,const Size& s,const pathdose48::Layout& layout,const vector<Request>& requests){
    const int n=p.N,q=p.q,K=p.K;
    assert(layout.n==n&&int(layout.paths.size())==2*K&&int(requests.size())==p.H&&s.ops<=p.T);
    p.horiz.assign(n,vector<int>(n-1,1));p.vert.assign(n-1,vector<int>(n,1));
    p.ops.clear();p.ops.reserve(s.ops);p.pours=p.used=0;
    for(int r=0;r+1<n;++r)p.vert[r][layout.spine]=0;
    const auto open=[&](int a,int b){
        const int r=a/n,c=a%n,x=b/n,y=b%n;
        assert(abs(r-x)+abs(c-y)==1);
        (r==x?p.horiz[r][min(c,y)]:p.vert[min(r,x)][c])=0;
    };
    const auto edge=[&](int a,int b){
        const int r=a/n,c=a%n,x=b/n,y=b%n;
        assert(abs(r-x)+abs(c-y)==1);
        p.edge(r,c,x,y);
    };
    const auto inlet=[&](int a){return a/n*n+layout.spine;};
    vector<bool> cells(n*n,false),active(2*K,false),pending(2*K,false);
    for(int b=0;b<2*K;++b)if(s.units[b/2]){
        ++p.used;
        const auto& lane=layout.paths[b];
        assert(int(lane.size())==q&&abs(lane[0]%n-layout.spine)==1);
        for(int j=0;j<q;++j){
            const int u=lane[j];
            assert(0<=u&&u<n*n&&u%n!=layout.spine&&!cells[u]);cells[u]=true;
            if(j)open(lane[j-1],u);
        }
    }
    vector<int> ready(2*K),side(K),remaining=s.units,exhausted;
    int wraps=0,detach=0,openings=0,cuts=0;
    for(const auto& r:requests){
        assert(exhausted.empty());
        if(r.pure>=0){
            p.pour(0,layout.spine,r.pure);p.ops.push_back({2,0,layout.spine,0,0});continue;
        }
        for(int c=0;c<K;++c)if(r.k[c]){
            int k=r.k[c],chunks=0;
            while(k){
                ++chunks;
                const int index=2*c+side[c];
                auto& z=ready[index];const auto& lane=layout.paths[index];
                assert(!pending[index]);
                if(!z){
                    assert(!active[index]);z=q;
                    p.pour(lane[0]/n,lane[0]%n,c);
                }
                const int first=q-z,take=min(z,k),last=first+take-1;
                assert(0<=first&&first<=last&&last<q&&active[index]==(first>0));
                if(last+1<q)edge(lane[last],lane[last+1]),++cuts;
                edge(first?lane[first-1]:inlet(lane[0]),lane[first]);++openings;
                active[index]=true;k-=take;z-=take;remaining[c]-=take;
                assert(remaining[c]>=0);
                if(!z){
                    side[c]^=1;
                    if(remaining[c]){exhausted.push_back(index);pending[index]=true;}
                }
            }
            assert(chunks==1||chunks==2);wraps+=chunks==2;
        }
        p.ops.push_back({2,0,layout.spine,0,0});
        for(int index:exhausted){
            // Before serving this lane is *not dry*: its former prefix shares the mix.
            // It is safe to detach only now.
            assert(ready[index]==0&&active[index]&&pending[index]);
            const int v=layout.paths[index][0];
            edge(v,inlet(v));++detach;active[index]=pending[index]=false;
        }
        exhausted.clear();
    }
    assert(all_of(remaining.begin(),remaining.end(),[](int x){return x==0;}));
    assert(p.pours==s.pours&&int(p.ops.size())==s.ops&&wraps==s.wraps&&detach==s.detaches&&openings==s.opens&&cuts==s.cuts);
}
} // namespace path_cross48

namespace k4dual48 {
using namespace std;
using tetra48::I;using tetra48::V;
using Clock=chrono::steady_clock;
struct Plan{
    int N=20,K=4,H=1000,T=0,D=0,q=19,pours=0,used=0;
    vector<vector<int>> horiz,vert;
    vector<array<int,5>> ops;
    void pour(int r,int c,int k){ops.push_back({1,r,c,k,0});++pours;}
    void edge(int r,int c,int y,int x){ops.push_back({4,r,c,y,x});}
    void print(ostream& out)const{
        for(const auto& v:horiz)for(int i=0;i<int(v.size());++i)out<<v[i]<<(i+1==int(v.size())?'\n':' ');
        for(const auto& v:vert)for(int i=0;i<int(v.size());++i)out<<v[i]<<(i+1==int(v.size())?'\n':' ');
        for(auto [op,r,c,y,x]:ops){
            out<<op<<' '<<r<<' '<<c;
            if(op==1)out<<' '<<y;
            if(op==4)out<<' '<<y<<' '<<x;
            out<<'\n';
        }
    }
};
struct Pick{
    long long score=LLONG_MAX,us=0;
    int done=0,wraps=0,walls=0;
    Plan p;
};
struct Build{
    bool eligible=false;
    Pick q19,q38;
    long long prep_us=0,total_us=0;
};
static long long usec(Clock::time_point t,Clock::time_point e) {
    return chrono::duration_cast<chrono::microseconds>(e-t).count();
}
constexpr int sufficient(int h,int k){
    // U chunks <= (K+1)m; the terminal phase term 2b-g-a <= K.
    return 2*h+2*(k+1)*h+k;
}
template<class Solver>
Build construct(const Solver& s,Clock::time_point start,bool force){
    Build b;
    if(s.k!=4||s.t<sufficient(s.h,s.k))return b;
    const auto begin=Clock::now();
    b.eligible=true;
    assert(s.n==20&&s.h==1000);
    vector<V> goals(s.h);
    array<V,4> tube;
    const auto cv=[](const auto& x){
        return V{llround(x[0]*100000),llround(x[1]*100000),llround(x[2]*100000)};
    };
    for(int c=0;c<4;++c)tube[c]=cv(s.tube[c]);
    for(int i=0;i<s.h;++i)goals[i]=cv(s.target[i]);
    vector<pair<I,int>> direct(s.h,{LLONG_MAX,0});
    for(int i=0;i<s.h;++i)
        for(int c=0;c<4;++c){
            const auto r=tetra48::sub(tube[c],goals[i]);
            const auto e=tetra48::dot(r,r);
            if(e<direct[i].first)direct[i]={e,c};
        }
    const auto prepared=Clock::now();b.prep_us=usec(begin,prepared);
    const auto plan=[&](int q,Clock::time_point cutoff){
        const auto now=Clock::now();Pick ans;
        vector<path_cross48::Request> w;w.reserve(s.h);
        long double err=0;
        for(int i=0;i<s.h;++i){
            if(!(i&15)&&!force&&Clock::now()+chrono::milliseconds(4)>=cutoff)break;
            const auto a=tetra48::nearest<true,true>({q,{q,q,q,q},tube,goals[i]});
            assert(a.feasible()&&a.error<=direct[i].first*q*q);
            const bool improved=a.error<direct[i].first*q*q;
            if(improved)w.push_back({-1,{a.weight.begin(),a.weight.end()}});
            else w.push_back({direct[i].second,vector<int>(4,0)});
            err+=sqrtl(a.error);
        }
        ans.done=int(w.size());
        if(ans.done==s.h&&(force||Clock::now()+chrono::milliseconds(2)<cutoff)){
            auto& p=ans.p;
            p.N=s.n;p.K=s.k;p.H=s.h;p.T=s.t;p.D=s.d;p.q=q;
            const auto g=pathdose48::choose_layout(p.N,2*p.K,p.q);
            assert(int(g.paths.size())==2*p.K);
            const auto z=path_cross48::size_of(p.q,p.K,w);
            assert(z.ops<=sufficient(p.H,p.K)&&z.ops<=p.T);
            path_cross48::emit(p,z,g,w);
            ans.walls=z.ops-p.H-z.pours;ans.wraps=z.wraps;
            if(force||Clock::now()<=cutoff)
                ans.score=1+I(p.D)*(z.pours-p.H)+llround(1e4L*err/(q*1e5L));
        }
        ans.us=usec(now,Clock::now());return ans;
    };
    b.q19=plan(19,start+chrono::milliseconds(29));
    b.q38=plan(38,start+chrono::milliseconds(80));
    b.total_us=usec(begin,Clock::now());return b;
}
} // namespace k4dual48

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <limits>

namespace exact5grid {
using I=long long;
using B=__int128_t;
using V=std::array<I,3>;
using T=std::array<V,5>;
using W=std::array<int,5>;
struct Ans{
    I err=std::numeric_limits<I>::max();
    W w{};
    friend bool operator==(const Ans&,const Ans&)=default;
};
struct Counts{
    uint64_t pairs=0,plane_drop=0,plane_zero=0,plane_saved=0,inner=0,interval_tests=0,interval_empty=0,interval_saved=0,seeded=0;
    Counts& operator+=(const Counts& a) {
        pairs+=a.pairs; plane_drop+=a.plane_drop; plane_zero+=a.plane_zero; plane_saved+=a.plane_saved;
        inner+=a.inner; interval_tests+=a.interval_tests; interval_empty+=a.interval_empty; interval_saved+=a.interval_saved; seeded+=a.seeded;
        return *this;
    }
};
inline I dot(const V& a,const V& b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
inline B dotB(const V& a,const V& b){return B(a[0])*b[0]+B(a[1])*b[1]+B(a[2])*b[2];}
inline V sub(const V& a,const V& b){return {a[0]-b[0],a[1]-b[1],a[2]-b[2]};}
inline V mul(const V& a,I z){return {a[0]*z,a[1]*z,a[2]*z};}
inline V addmul(const V& a,const V& b,I z){return {a[0]+b[0]*z,a[1]+b[1]*z,a[2]+b[2]*z};}
inline V cross(const V& a,const V& b){return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};}
inline void offer(Ans& r,I err,const W& w){if(err<r.err||(err==r.err&&w>r.w))r={err,w};}
inline I score(const T& t,const V& g,int q,const W& w){
    V r=mul(g,-q);
    int s=0;
    for(int i=0;i<5;++i){assert(w[i]>=0);r=addmul(r,t[i],w[i]);s+=w[i];}
    assert(s==q);return dot(r,r);
}
struct Pairing {
    int i,j,k,l,m; // outer i,j; z=k; exact one-dimensional coordinate l, complement m; l<m.
    V a,b,c,u,n,cu;
    I A,ad,bd,DC;
    B norm,cz;
    long double priority;
};
inline Pairing prep(const T& t,int i,int j) {
    std::array<int,3> other{};for(int x=0,h=0;x<5;++x)if(x!=i&&x!=j)other[h++]=x;
    auto [k,l,m]=other;
    V a=sub(t[i],t[m]),b=sub(t[j],t[m]),c=sub(t[k],t[m]),u=sub(t[l],t[m]),n=cross(c,u),cu=n;
    const I ad=dot(n,a),bd=dot(n,b);
    const B norm=dotB(n,n);
    long double p=norm>0?(static_cast<long double>(ad)*ad+static_cast<long double>(bd)*bd-static_cast<long double>(ad)*bd)/static_cast<long double>(norm):-1;
    return {i,j,k,l,m,a,b,c,u,n,cu,dot(u,u),ad,bd,dot(c,u),norm,dotB(cu,cu),p};
}
struct Bank {
    T tubes;
    Pairing fixed,adaptive;
    explicit Bank(T t):tubes(t),fixed(prep(t,0,1)),adaptive(fixed) {
        for(int i=0;i<5;++i)for(int j=i+1;j<5;++j){
            const auto x=prep(t,i,j);
            if(x.priority>adaptive.priority)adaptive=x;
        }
    }
};
inline Ans init(const Bank& t,const V& g,int q) {
    Ans r;
    for(int i=0;i<5;++i){
        W w{};w[i]=q;const V d=mul(sub(t.tubes[i],g),q);offer(r,dot(d,d),w);
    }
    return r;
}
template<class X>
inline int round_clamp(X n,X d,int max) {
    assert(d>0&&max>=0);
    if(n<=0)return 0;
    if(n>=d*max)return max;
    return int(n/d+(2*(n%d)>=d));
}
// Arm0 plain; 1 exact plane fixed outer indices; 2 exact plane adaptive;
// 3 arm2 + q/2 warm incumbent; 4 arm3 + independent, exact line-distance interval at q38.
template<int Arm,bool Track=false>
Ans exact(const Bank& t,const V& g,int q,Counts& z,const Ans* warm=nullptr){
    static_assert(0<=Arm&&Arm<=4);
    assert(1<=q&&q<=38);
    const Pairing& h=Arm<=1?t.fixed:t.adaptive;
    const V d=mul(sub(t.tubes[h.m],g),q);
    I nd=dot(h.n,d),d0=dot(d,h.u);
    Ans best=init(t,g,q);
    if constexpr(Arm>=3)if(warm){
        assert(q%2==0&&warm->err!=std::numeric_limits<I>::max());
        W w=warm->w;for(int& s:w)s*=2;
        const I e=4*warm->err;
        assert(score(t.tubes,g,q,w)==e);
        if constexpr(Track)z.seeded+=e<best.err;
        offer(best,e,w);
    }
    const I ud_a=dot(h.a,h.u),ud_b=dot(h.b,h.u);
    for(int x=0;x<=q;++x,nd+=h.ad,d0+=ud_a){
        const V ax=addmul(d,h.a,x);
        I dy=nd,ey=d0;
        for(int y=0;y<=q-x;++y,dy+=h.bd,ey+=ud_b){
            const int m=q-x-y;
            if constexpr(Track){++z.pairs;z.plane_zero+=h.norm==0;}
            if constexpr(Arm>=1){
                // If n=0 the inequality is false and no subtree is removed.
                if(h.norm>0&&B(dy)*dy>B(best.err)*h.norm){
                    if constexpr(Track){++z.plane_drop;z.plane_saved+=m+1;}
                    continue;
                }
            }
            const V dr=addmul(ax,h.b,y);
            int lo=0,hi=m;
            if constexpr(Arm==4)if(q==38&&m>=8&&h.A>0&&h.cz>0) {
                // For integer z, minimize the continuous distance along in-plane u.
                // It is a convex quadratic in z. The exact sublevel set is an interval.
                if constexpr(Track)++z.interval_tests;
                const V cr=cross(dr,h.u);
                const B c=dotB(cr,cr), b=dotB(cr,h.cu), limit=B(best.err)*h.A;
                const auto F=[&](int u){return (h.cz*u+2*b)*u+c;};
                const int mid=round_clamp(-b,h.cz,m);
                if(F(mid)>limit){
                    if constexpr(Track){++z.interval_empty;z.interval_saved+=m+1;}
                    continue;
                }
                if(F(lo)>limit){
                    int a=lo,b=mid;while(b-a>1){const int j=(a+b)/2;if(F(j)<=limit)b=j;else a=j;}lo=b;
                }
                if(F(hi)>limit){
                    int a=mid,b=hi;while(b-a>1){const int j=(a+b)/2;if(F(j)<=limit)a=j;else b=j;}hi=a;
                }
                if constexpr(Track)z.interval_saved+=m+1-(hi-lo+1);
            }
            auto r=addmul(dr,h.c,lo);
            I numerator=-ey-I(lo)*h.DC;
            for(int z0=lo;z0<=hi;++z0,r=addmul(r,h.c,1),numerator-=h.DC){
                if constexpr(Track)++z.inner;
                const int rem=m-z0;
                int w=h.A==0?rem:round_clamp(numerator,h.A,rem);
                const auto f=addmul(r,h.u,w);
                const I e=dot(f,f);
                W ww{};ww[h.i]=x;ww[h.j]=y;ww[h.k]=z0;ww[h.l]=w;ww[h.m]=rem-w;
                offer(best,e,ww);
            }
        }
    }
    assert(score(t.tubes,g,q,best.w)==best.err);
    return best;
}
inline Ans exhaustive(const T& t,const V& g,int q){
    Ans r;
    for(int a=0;a<=q;++a)for(int b=0;b<=q-a;++b)
        for(int c=0;c<=q-a-b;++c)for(int d=0;d<=q-a-b-c;++d){
            W w{a,b,c,d,q-a-b-c-d};offer(r,score(t,g,q,w),w);
        }
    return r;
}
} // namespace exact5grid

namespace k5pilot48 {
using namespace std;
using Clock=chrono::steady_clock;
constexpr int H5=1000;
constexpr int K5=5;
constexpr int LIMIT=k4dual48::sufficient(H5,K5);
static_assert(LIMIT==14005);
struct Pick {
    long long score=LLONG_MAX,us=0;
    int done=0,ops=0,wraps=0;
    uint64_t hash=14695981039346656037ULL;
    k4dual48::Plan p;
};
struct Both {Pick q19,q38;long long us=0;};
inline uint64_t accumulate_hash(uint64_t x,const exact5grid::Ans& a) {
    x=(x^uint64_t(a.err))*1099511628211ULL;
    for(int w:a.w)x=(x^uint64_t(w))*1099511628211ULL;
    return x;
}
template<class Solver>
Both build(const Solver& s,Clock::time_point start,bool force) {
    assert(s.k==K5&&s.n==20&&s.h==H5&&s.t>=LIMIT);
    const auto tb=Clock::now();
    exact5grid::T t{};
    vector<exact5grid::V> goals(s.h);
    for(int i=0;i<5;++i)for(int c=0;c<3;++c)t[i][c]=llround(100000*s.tube[i][c]);
    for(int i=0;i<s.h;++i)for(int c=0;c<3;++c)goals[i][c]=llround(100000*s.target[i][c]);
    exact5grid::Bank bank(t);
    vector<exact5grid::Ans> warm;warm.reserve(s.h);
    const auto plan=[&](int q,Clock::time_point cut) {
        const auto st=Clock::now();Pick ans;
        vector<path_cross48::Request> w;w.reserve(s.h);
        long double err=0.;
        exact5grid::Counts counts;
        for(int i=0;i<s.h;++i) {
            if(!force&&!(i&7)&&Clock::now()+chrono::milliseconds(5)>=cut)break;
            exact5grid::Ans a;
            if(q==19){a=exact5grid::exact<2>(bank,goals[i],q,counts);warm.push_back(a);}
            else a=exact5grid::exact<4>(bank,goals[i],q,counts,int(warm.size())==s.h?&warm[i]:nullptr);
            ans.hash=accumulate_hash(ans.hash,a);
            const int n=count_if(a.w.begin(),a.w.end(),[](int x){return x>0;});
            if(n==1)w.push_back({int(find(a.w.begin(),a.w.end(),q)-a.w.begin()),vector<int>(5,0)});
            else w.push_back({-1,{a.w.begin(),a.w.end()}});
            err+=sqrtl(a.err)/(q*1e5L);
        }
        ans.done=int(w.size());
        if(ans.done==s.h&&(force||Clock::now()+chrono::milliseconds(3)<cut)) {
            auto& p=ans.p;p.N=s.n;p.K=s.k;p.H=s.h;p.T=s.t;p.D=s.d;p.q=q;
            const auto g=pathdose48::choose_layout(s.n,2*s.k,q);
            assert(int(g.paths.size())==2*s.k);
            const auto z=path_cross48::size_of(q,s.k,w);
            assert(z.ops<=LIMIT&&z.ops<=s.t&&z.pours<=s.h+4);
            path_cross48::emit(p,z,g,w);
            ans.ops=z.ops;ans.wraps=z.wraps;
            if(force||Clock::now()<=cut)
                ans.score=1+1LL*s.d*(z.pours-s.h)+llround(1e4L*err);
        }
        ans.us=k4dual48::usec(st,Clock::now());return ans;
    };
    Both b;
    b.q19=plan(19,start+chrono::milliseconds(100));
    b.q38=plan(38,start+chrono::milliseconds(160));
    b.us=k4dual48::usec(tb,Clock::now());
    return b;
}
static bool select(Both& b,int arm,long long old) {
    assert(arm>=1&&arm<=3);
    const auto& a=b.q19;const auto& d=b.q38;
    const auto& p=(arm==3&&d.score<a.score)?d:a;
    const bool ok=arm!=1&&p.score<old;
    cerr<<"K5PILOT arm "<<arm<<" old "<<old<<" q19 "<<a.score<<" q38 "<<d.score
        <<" n19 "<<a.done<<" n38 "<<d.done<<" w19 "<<a.hash<<" w38 "<<d.hash
        <<" ops19 "<<a.ops<<" ops38 "<<d.ops<<" pours19 "<<a.p.pours<<" pours38 "<<d.p.pours
        <<" wraps19 "<<a.wraps<<" wraps38 "<<d.wraps<<" us19 "<<a.us<<" us38 "<<d.us<<" build_us "<<b.us
        <<" chosen "<<(ok?p.p.q:0)<<" actual "<<(ok?p.score:old)<<'\n';
    if(ok)p.p.print(cout);
    return ok;
}
} // namespace k5pilot48

#include <bits/stdc++.h>
namespace k6 {
using namespace std;
using I=int64_t;using J=__int128_t;
using V=array<I,3>;using W=array<int,6>;using T=array<V,6>;
struct Ans{I e=numeric_limits<I>::max();W w{}; friend bool operator==(Ans,Ans)=default;};
struct PlaneLog {uint64_t outer=0,slab=0,slab_kept=0,root=0,z=0,line=0,line_eval=0,points=0;};
struct TreeLog {uint64_t boxes=0,cut=0,points=0;};
inline V minusv(V a,V b){for(int d=0;d<3;++d)a[d]-=b[d];return a;}
inline V madd(V a,V b,I w){for(int d=0;d<3;++d)a[d]+=w*b[d];return a;}
inline V mul(V a,I x){for(auto& y:a)y*=x;return a;}
inline I dot(V a,V b){I c=0;for(int i=0;i<3;++i)c+=a[i]*b[i];return c;}
inline J dotJ(V a,V b){J c=0;for(int i=0;i<3;++i)c+=J(a[i])*b[i];return c;}
inline V cross(V a,V b){return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};}
inline I err(V r){return dot(r,r);}
inline void offer(Ans& a,I e,W w){if(e<a.e||(e==a.e&&w>a.w))a={e,w};}
inline Ans initial(const T& t,V g,int q){
    Ans a;
    for(int i=0;i<6;++i){W w{};w[i]=q;offer(a,err(mul(minusv(t[i],g),q)),w);}
    return a;
}
inline I check(const T& t,V g,int q,W w){
    V d=mul(g,-q);int n=0;
    for(int i=0;i<6;++i){assert(w[i]>=0);n+=w[i];d=madd(d,t[i],w[i]);}
    assert(n==q);return err(d);
}
template<class Z>int round_clamp(Z n,Z d,int m){
    assert(d>0&&m>=0);
    if(n<=0)return 0;
    if(n>=d*m)return m;
    return int(n/d+(2*(n%d)>=d));
}
inline I floordiv(I n,I d){assert(d>0);return n/d-(n%d<0);}
inline I ceildiv(I n,I d){return -floordiv(-n,d);}
inline I floor_sqrt(J x){
    assert(x>=0);I m=I(sqrtl(static_cast<long double>(x)));
    while(J(m)*m>x)--m;
    while(J(m+1)*(m+1)<=x)++m;
    return m;
}
struct Axis{
    int ia,ib,iz,il,iu,im;
    V a,b,z,l,u,n,ln; // Outer ia,ib,iz, inner il,iu,im; iu < im for last tie.
    I na,nb,nz,uu,lu;
    J nn,LL;
};
inline Axis prepare_plane(const T& t){
    long double peak=-1., secondary=-1.;
    Axis out{};
    for(int i=0;i<6;++i)for(int j=i+1;j<6;++j)for(int k=j+1;k<6;++k){
        array<int,3> in={i,j,k},other{};
        for(int h=0,z=0;h<6;++h)if(h!=i&&h!=j&&h!=k)other[z++]=h;
        for(int ii=0;ii<3;++ii){
            int l=in[ii],u=in[(ii+1)%3],m=in[(ii+2)%3];if(u>m)swap(u,m);
            const V vl=minusv(t[l],t[m]),vu=minusv(t[u],t[m]),n=cross(vl,vu);
            const J nn=dotJ(n,n);const I uu=dot(vu,vu);
            for(int zz=0;zz<3;++zz){
                int z=other[zz],a=other[(zz+1)%3],b=other[(zz+2)%3];if(a>b)swap(a,b);
                const V va=minusv(t[a],t[m]),vb=minusv(t[b],t[m]),vz=minusv(t[z],t[m]);
                const I na=dot(n,va),nb=dot(n,vb),nz=dot(n,vz);
                const long double p=nn>0?static_cast<long double>(nz)*nz/static_cast<long double>(nn):0.L;
                const long double s=static_cast<long double>(nn)+uu;
                if(p>peak||(p==peak&&s>secondary)){
                    peak=p;secondary=s;out={a,b,z,l,u,m,va,vb,vz,vl,vu,n,n,na,nb,nz,uu,dot(vl,vu),nn,nn};
                }
            }
        }
    }
    return out;
}
inline uint64_t charge(const PlaneLog& l){return l.outer+l.z+l.line_eval+l.points;}
template<class Continue>
optional<Ans> plane_guarded(const T& t,const Axis& h,V g,int q,PlaneLog& log,Continue keep){
    if(!keep(log))return nullopt;
    assert(1<=q&&q<=30);
    auto best=initial(t,g,q);
    const V d=mul(minusv(t[h.im],g),q);
    I plane_best=-1,width=0;
    const I nd=dot(h.n,d);
    for(int x=0;x<=q;++x){
        const V dx=madd(d,h.a,x);const I n0=nd+h.na*x;
        for(int y=0;y<=q-x;++y){
            if(!(log.outer&15U)&&!keep(log))return nullopt;
            ++log.outer;
            const int r=q-x-y;
            int lo=0,hi=r;
            if(h.nn){
                ++log.slab;
                if(plane_best!=best.e){plane_best=best.e;width=floor_sqrt(J(plane_best)*h.nn);++log.root;}
                I c=n0+h.nb*y,s=h.nz;
                if(s<0){c=-c;s=-s;}
                if(!s){
                    if(c< -width||c>width)continue;
                }else{
                    const I a=max<I>(0,ceildiv(-width-c,s)),b=min<I>(r,floordiv(width-c,s));
                    if(a>b)continue;
                    lo=int(a);hi=int(b);
                }
            }
            log.slab_kept+=hi-lo+1;
            const V dy=madd(dx,h.b,y);
            V dz=madd(dy,h.z,lo);
            for(int z=lo;z<=hi;++z,dz=madd(dz,h.z,1)){
                ++log.z;
                const int left=r-z;
                int a=0,b=left;
                if(h.uu){
                    ++log.line;
                    const V cr=cross(dz,h.u);
                    const J f0=dotJ(cr,cr),f1=dotJ(cr,h.ln),limit=J(best.e)*h.uu;
                    auto F=[&](int v){++log.line_eval;return (h.LL*v+2*f1)*v+f0;};
                    if(h.LL==0){if(F(0)>limit)continue;}
                    else{
                        const int c=round_clamp(-f1,h.LL,left);
                        if(F(c)>limit)continue;
                        if(a<c&&F(a)>limit){int x0=a,x1=c;while(x1-x0>1){int k=(x0+x1)/2;if(F(k)<=limit)x1=k;else x0=k;}a=x1;}
                        if(c<b&&F(b)>limit){int x0=c,x1=b;while(x1-x0>1){int k=(x0+x1)/2;if(F(k)<=limit)x0=k;else x1=k;}b=x0;}
                    }
                }
                auto dl=madd(dz,h.l,a);I num=-dot(dl,h.u);
                for(int l=a;l<=b;++l,dl=madd(dl,h.l,1),num-=h.lu){
                    ++log.points;
                    const int L=left-l;
                    const int u=h.uu?round_clamp(num,h.uu,L):L;
                    const V v=madd(dl,h.u,u);
                    W w{};w[h.ia]=x;w[h.ib]=y;w[h.iz]=z;w[h.il]=l;w[h.iu]=u;w[h.im]=L-u;
                    offer(best,err(v),w);
                }
            }
        }
    }
    if(!keep(log))return nullopt;
    assert(best.e==check(t,g,q,best.w));
    return best;
}
} // namespace k6

// q30 older legitimate primary exact kernel/body: AHC048 K6 research.
// No other mode calls this namespace's construction function.
namespace k6pilot48 {
using namespace std;
using Clock=chrono::steady_clock;
constexpr int Q=30,K=6,N=20,H=1000;
constexpr int LIMIT=k4dual48::sufficient(H,K);
static_assert(LIMIT==16006);
inline bool eligible(int n,int k,int h,int t){return n==N&&k==K&&h==H&&t>=LIMIT;}

// For a nonconstant collinear tube set use endpoints only if the orthogonal
// projection of the goal is outside that segment (including its endpoints).
// Achieving a scalar endpoint can only use its duplicate tubes; all of the
// dose goes to the earliest label to preserve the original lexicographic tie.
struct Endpoints {
    k6::V anchor{},direction{};
    k6::I low=0,high=0;
    int first_low=0,first_high=0;
    bool line=true,point=true;
    explicit Endpoints(const k6::T& t):anchor(t[0]){
        for(int i=1;i<K;++i)if(t[i]!=anchor){direction=k6::minusv(t[i],anchor);point=false;break;}
        if(point)return;
        for(int i=0;i<K;++i){
            const auto v=k6::minusv(t[i],anchor);
            if(k6::cross(direction,v)!=k6::V{}){line=false;return;}
            const auto q=k6::dot(v,direction);
            if(q<low){low=q;first_low=i;}
            if(q>high){high=q;first_high=i;}
        }
    }
    int pure(k6::V g)const{
        if(!line)return -1;
        if(point)return 0;
        const auto a=k6::dot(k6::minusv(g,anchor),direction);
        return a<=low?first_low:a>=high?first_high:-1;
    }
};
struct Pick {
    long long score=LLONG_MAX;
    int done=0,operations=0,pours=0,wraps=0,shortcuts=0,spine=-1;
    uint64_t polls=0;
    string_view stop="before-plan";
    uint64_t hash=14695981039346656037ULL;
    k6::PlaneLog work;
    k4dual48::Plan plan;
    vector<k6::W> trace;
};
inline uint64_t fingerprint(uint64_t r,const k6::Ans& a){
    r=(r^uint64_t(a.e))*1099511628211ULL;
    for(int c:a.w)r=(r^uint64_t(c))*1099511628211ULL;
    return r;
}
template<class Solver>
Pick build(const Solver& s,Clock::time_point cut,bool force,bool trace,
           uint64_t node_limit=numeric_limits<uint64_t>::max()){
    assert(eligible(s.n,s.k,s.h,s.t));
    Pick z;
    const auto soon=[&](int margin){
        return !force&&Clock::now()+chrono::milliseconds(margin)>=cut;
    };
    if(soon(4)){z.stop="deadline-before-plan";return z;}
    const auto keep=[&](const k6::PlaneLog& log) {
        ++z.polls;
        if(k6::charge(log)>node_limit){z.stop="counter-cap";return false;}
        if(soon(4)){z.stop="deadline-during-plane";return false;}
        return true;
    };
    k6::T tubes{};
    const auto convert=[](const auto& x){
        k6::V v{};for(int j=0;j<3;++j){v[j]=llround(x[j]*100000);assert(0<=v[j]&&v[j]<=100000);}
        return v;
    };
    for(int c=0;c<K;++c)tubes[c]=convert(s.tube[c]);
    const Endpoints special(tubes);
    const auto geom=k6::prepare_plane(tubes);
    vector<path_cross48::Request> recipe;recipe.reserve(H);
    if(trace)z.trace.reserve(H);
    long double err=0.L;
    for(int i=0;i<H;++i){
        if(soon(4)){z.stop="deadline-before-target";break;}
        auto g=convert(s.target[i]);
        k6::Ans a;
        if(const int c=special.pure(g);c>=0){
            a.w[c]=Q;a.e=k6::err(k6::mul(k6::minusv(tubes[c],g),Q));++z.shortcuts;
        }else{
            auto exact=k6::plane_guarded(tubes,geom,g,Q,z.work,keep);
            if(!exact)break;
            a=*exact;
        }
        z.hash=fingerprint(z.hash,a);
        if(trace)z.trace.push_back(a.w);
        const auto pure=find(a.w.begin(),a.w.end(),Q);
        if(pure!=a.w.end())recipe.push_back({int(pure-a.w.begin()),vector<int>(K,0)});
        else recipe.push_back({-1,{a.w.begin(),a.w.end()}});
        err+=sqrtl(a.e)/(Q*1e5L);
    }
    z.done=int(recipe.size());
    if(z.done!=H)return z;
    if(soon(3)){z.stop="deadline-before-render";return z;}
    const auto layout=pathdose48::path_layout(N,2*K,Q,3);
    if(int(layout.paths.size())!=2*K)return z;
    const auto stat=path_cross48::size_of(Q,K,recipe);
    if(stat.ops>LIMIT||stat.ops>s.t||stat.pours>H+5)return z;
    auto& p=z.plan;
    p.N=N;p.K=K;p.H=H;p.T=s.t;p.D=s.d;p.q=Q;
    path_cross48::emit(p,stat,layout,recipe);
    z.operations=stat.ops;z.pours=stat.pours;z.wraps=stat.wraps;z.spine=layout.spine;
    if(!soon(0)){
        z.score=1+1LL*s.d*(stat.pours-H)+llround(1e4L*err);z.stop="complete";
    }else z.stop="deadline-after-render";
    return z;
}
inline bool select(const Pick& a,int arm,long long old,const string& prefix){
    assert(arm==1||arm==2);
    assert(!arm||old<LLONG_MAX); // existing legal fallback, even if this candidate is partial
    const bool complete=a.score<LLONG_MAX;
    if(complete&&!prefix.empty()){
        ofstream os(prefix+".k6.out");assert(os);a.plan.print(os);
        ofstream rx(prefix+".k6.dose");assert(rx&&a.trace.size()==H);
        rx<<H<<' '<<Q<<'\n';
        for(auto w:a.trace){for(int c=0;c<K;++c)rx<<w[c]<<(c+1==K?'\n':' ');}
    }
    const bool chosen=arm==2&&complete&&a.score<old;
    cerr<<"K6PILOT arm "<<arm<<" old "<<old<<" ready "<<complete<<" score "<<a.score
        <<" done "<<a.done<<" hash "<<a.hash<<" ops "<<a.operations<<" pours "<<a.pours
        <<" wraps "<<a.wraps<<" shortcuts "<<a.shortcuts<<" spine "<<a.spine
        <<" outer "<<a.work.outer<<" line "<<a.work.line_eval<<" leaf "<<a.work.points
        <<" charge "<<k6::charge(a.work)<<" polls "<<a.polls<<" stop "<<a.stop<<" chosen "<<(chosen?Q:0)<<" actual "<<(chosen?a.score:old)<<'\n';
    if(chosen)a.plan.print(cout);
    return chosen;
}
} // namespace k6pilot48


// AHC048 q16 pool. Independent of old solver components; append before main.
#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <iostream>
#include <limits>
#include <memory>
#include <new>
#include <string_view>
#include <utility>
#include <vector>

namespace q16medium48 {
using Clock=std::chrono::steady_clock;
using I=std::int64_t;
using U=std::uint64_t;
using X=__uint128_t;
using P=std::array<int,3>;
constexpr int N=20,Q=16,CAP=23,HK=1000;
constexpr I INF=std::numeric_limits<I>::max();
constexpr int LOW=14000,HIGH=24000;
constexpr auto SLICE=std::chrono::milliseconds(100),MARGIN=std::chrono::milliseconds(80);
static_assert(20+23*16==388 && 10*HK+2*(20-1)==10038);

inline bool eligible(int n,int k,int h,int t) {
    return n==N && 15<=k && k<=20 && h==HK && LOW<=t && t<HIGH;
}
inline Clock::time_point stop_at(Clock::time_point global,Clock::time_point now) {
    return std::min(global-MARGIN,now+SLICE);
}
struct Stop{const char* why;};
constexpr inline void need(bool pred,const char* why){if(!pred)throw Stop{why};}
struct Watch {
    Clock::time_point cut;
    bool live;
    U limit=std::numeric_limits<U>::max(),charge=0,polls=0;
#ifdef AHC048_Q16_MORTON_QA
    std::string_view qa_phase{};
    unsigned qa_skip=0;
#endif
    constexpr void poll(const char* w) {
        ++polls;
#ifdef AHC048_Q16_MORTON_QA
        if(qa_phase==w && qa_skip--==0)throw Stop{w};
#endif
        if(charge>=limit || (live && Clock::now()>=cut))throw Stop{w};
    }
    constexpr void tick(const char* w) {
        if((++charge&4095)==0)poll(w);
    }
};
constexpr U HS=14695981039346656037ULL;
constexpr inline void mix(U& h,U a){h=(h^a)*1099511628211ULL;}

struct Recipe {
    P p{};
    std::array<std::uint8_t,6> term{};
    std::uint8_t n=0;
    constexpr int col(int i)const{return term[2*i];}
    constexpr int w(int i)const{return term[2*i+1];}
};
constexpr inline bool tie_less(const Recipe& a,const Recipe& b){
    return a.n!=b.n?a.n<b.n:a.term<b.term;
}
constexpr inline Recipe make_recipe(const std::vector<P>& tube,std::initializer_list<std::pair<int,int>> a){
    Recipe r;int last=-1,sum=0;
    for(auto [c,w]:a){
        need(r.n<3 && last<c && c<int(tube.size()) && 0<w && w<=Q,"recipe");
        const int j=2*r.n++;r.term[j]=c;r.term[j+1]=w;sum+=w;last=c;
        for(int i=0;i<3;++i)r.p[i]+=w*tube[c][i];
    }
    need(sum==Q,"recipe-volume");return r;
}
constexpr std::size_t points(int k){return k+15*k*(k-1)/2+105*k*(k-1)*(k-2)/6;}

struct Node{int l=0,r=0,a=-1,b=-1;P lo{},hi{};};
struct KD {
    std::vector<Recipe> items;
    std::vector<Node> node;
    Watch& ran;
    int root=-1;
    std::size_t mesh=0;
    constexpr KD(const std::vector<P>& tube,Watch& w):ran(w) {
        const int k=tube.size();items.reserve(points(k));
        auto add=[&](std::initializer_list<std::pair<int,int>> ts) {
            ran.tick("deadline-recipes");
            items.push_back(make_recipe(tube,ts));
        };
        for(int i=0;i<k;++i)add({{i,Q}});
        for(int i=0;i<k;++i)for(int j=i+1;j<k;++j)for(int a=1;a<Q;++a)
            add({{i,a},{j,Q-a}});
        for(int i=0;i<k;++i)for(int j=i+1;j<k;++j)for(int z=j+1;z<k;++z)
            for(int a=1;a+1<Q;++a)for(int b=1;a+b<Q;++b)
                add({{i,a},{j,b},{z,Q-a-b}});
        mesh=items.size();need(mesh==points(k),"mesh-count");
        ran.poll("deadline-before-sort");
        std::sort(items.begin(),items.end(),[&](const Recipe& a,const Recipe& b) {
            ran.tick("deadline-sort");
            return a.p!=b.p?a.p<b.p:tie_less(a,b);
        });
        items.erase(std::unique(items.begin(),items.end(),[&](const Recipe& a,const Recipe& b){
            ran.tick("deadline-dedup");
            return a.p==b.p;
        }),items.end());
        ran.poll("deadline-before-tree");
        node.reserve(items.size()/6+3);
        root=build(0,static_cast<int>(items.size()));
        ran.poll("deadline-after-tree");
    }
    constexpr int build(int l,int r){
        need(l<r,"tree-empty");
        Node n{l,r,-1,-1,items[l].p,items[l].p};
        for(int x=l+1;x<r;++x){
            ran.tick("deadline-tree-bounds");
            for(int j=0;j<3;++j){
                n.lo[j]=std::min(n.lo[j],items[x].p[j]);n.hi[j]=std::max(n.hi[j],items[x].p[j]);
            }
        }
        const int id=node.size();node.push_back(n);
        if(r-l<=24)return id;
        int axis=0;
        for(int j=1;j<3;++j)if(n.hi[j]-n.lo[j]>n.hi[axis]-n.lo[axis])axis=j;
        const int m=l+(r-l)/2;
        std::nth_element(items.begin()+l,items.begin()+m,items.begin()+r,[&](const Recipe& a,const Recipe& b){
            ran.tick("deadline-tree-partition");
            return a.p[axis]!=b.p[axis]?a.p[axis]<b.p[axis]:a.p<b.p;
        });
        const int a=build(l,m),b=build(m,r);
        node[id].a=a;node[id].b=b;return id;
    }
    static constexpr I dist(const P& a,const P& b){
        I z=0;for(int j=0;j<3;++j){const I d=I(a[j])-b[j];z+=d*d;}return z;
    }
    constexpr I bound(int i,const P& x)const{
        const auto& n=node[i];P p{};
        for(int j=0;j<3;++j)p[j]=std::clamp(x[j],n.lo[j],n.hi[j]);
        return dist(x,p);
    }
    constexpr void offer(int i,int& best,I& d,const P& x)const{
        const I z=dist(x,items[i].p);
        if(z<d||(z==d&&(best<0||tie_less(items[i],items[best]))))d=z,best=i;
    }
    constexpr void search(int i,I b,const P& x,int& best,I& d)const {
        if(b>d)return; // A tie can change the material path, so ties are not pruned.
        ran.tick("deadline-query");
        auto& n=node[i];
        if(n.a<0){
            for(int j=n.l;j<n.r;++j){ran.tick("deadline-query-leaf");offer(j,best,d,x);}
            return;
        }
        int a=n.a,c=n.b;I aa=bound(a,x),cc=bound(c,x);
        if(aa>cc){std::swap(aa,cc);std::swap(a,c);}
        search(a,aa,x,best,d);search(c,cc,x,best,d);
    }
    constexpr Recipe closest(P x)const {
        for(int& a:x)a*=Q;
        int i=-1;I d=INF;search(root,bound(root,x),x,i,d);
        need(i>=0,"query-empty");return items[i];
    }
    constexpr Recipe scan(P x)const {
        for(int& a:x)a*=Q;
        int i=-1;I d=INF;
        for(int j=0;j<int(items.size());++j)offer(j,i,d,x);
        need(i>=0,"scan-empty");return items[i];
    }
};

// Insert in q16medium48 immediately after KD. The old bank is retained as a fixed oracle.
using Rank=std::uint32_t;
constexpr Rank RMAX=std::numeric_limits<Rank>::max();
constexpr int GRID_BITS=5, GRID_LEAVES=1<<(3*GRID_BITS), BLOCK_POINTS=32;
constexpr std::array<int,GRID_BITS+1> GOFF{0,1,9,73,585,4681};
constexpr int GNODES=GOFF.back()+GRID_LEAVES;
constexpr Rank pack_rank(const Recipe& r){
    Rank x=Rank(r.n)<<30;
    for(int i=0;i<2*r.n;++i)x|=Rank(r.term[i])<<(25-5*i);
    return x;
}
constexpr Recipe recover(P p,Rank rank){
    Recipe r;r.p=p;r.n=rank>>30;
    for(int i=0;i<2*r.n;++i)r.term[i]=(rank>>(25-5*i))&31;
    return r;
}
constexpr auto Morton5=[]{
    std::array<std::uint16_t,32> x{};
    for(int i=0;i<32;++i)for(int j=0;j<GRID_BITS;++j)x[i]|=((i>>j)&1)<<(3*j);
    return x;
}();
struct GridStats{
    U initialized=0,recipes=0,prefix=0,scatter=0,merges=0,tiles=0,tile_build_points=0;
    U occupied=0,max_leaf=0,box_tests=0,tree_visits=0,leaves=0,tiles_tested=0,tiles_pruned=0;
    U equal_prunes=0,point_offers=0,coincident=0;
};
struct GP{P p;Rank rank;};
struct GBox{P lo,hi;Rank low;};
struct GNode{GBox b;std::uint8_t children;};
struct GLeaf{int count,from,next,tile_start,tile_count;};
static_assert(sizeof(GP)==16&&GNODES==37449&&GRID_LEAVES==32768);
constexpr void gbox_add(GBox& b,P lo,P hi,Rank rank){
    if(b.low==RMAX){b={lo,hi,rank};return;}
    for(int j=0;j<3;++j){
        b.lo[j]=std::min(b.lo[j],lo[j]);b.hi[j]=std::max(b.hi[j],hi[j]);
    }
    b.low=std::min(b.low,rank);
}
struct CountedGrid{
    using Bound=std::pair<I,Rank>;
    struct Best{I error=INF;Rank rank=RMAX;P point{};Bound tuple()const{return {error,rank};}};
    const std::vector<P>& raw;
    Watch& watch;
    GridStats& s;
    std::unique_ptr<GP[]> points;
    std::unique_ptr<GNode[]> index;
    std::unique_ptr<GLeaf[]> leaf;
    std::vector<GBox> tiles;
    P base{},shift{};
    std::size_t mesh=0;

    // The common charge remains a logical watchdog tick, not a wall-time claim.
    // Each counted phase also has its own work counters.
    void step(const char* phase){
        if((++watch.charge&255)==0)watch.poll(phase);
    }
    int cell(const P& p)const{
        std::array<int,3> a{};
        for(int j=0;j<3;++j){
            const int d=p[j]-base[j];
            need(d>=0,"grid-axis");
            a[j]=d>>shift[j];
            need(a[j]<32,"grid-range");
        }
        return Morton5[a[0]]|(Morton5[a[1]]<<1)|(Morton5[a[2]]<<2);
    }
    GNode& at(int lev,int k){return index[GOFF[lev]+k];}
    const GNode& at(int lev,int k)const{return index[GOFF[lev]+k];}

    CountedGrid(const std::vector<P>& c,Watch& w,GridStats& stats):raw(c),watch(w),s(stats){
        watch.poll("deadline-grid-init");
        const int K=c.size();need(1<=K&&K<=20,"grid-K");
        mesh=q16medium48::points(K);
        P hi=c[0];base=c[0];
        for(const P& a:c)for(int j=0;j<3;++j){
            need(0<=a[j]&&a[j]<=100000,"grid-tube-range");
            base[j]=std::min(base[j],a[j]);hi[j]=std::max(hi[j],a[j]);
        }
        for(int j=0;j<3;++j){
            shift[j]=std::max(0,static_cast<int>(std::bit_width(unsigned((hi[j]-base[j])*Q)))-GRID_BITS);
            base[j]*=Q;
        }
        // Trivial arrays are deliberately uninitialized. Large zero-fill is not a single poll gap.
        index=std::make_unique_for_overwrite<GNode[]>(GNODES);
        leaf=std::make_unique_for_overwrite<GLeaf[]>(GRID_LEAVES);
        auto tmp=std::make_unique_for_overwrite<GP[]>(mesh);
        auto ids=std::make_unique_for_overwrite<std::uint16_t[]>(mesh);
        watch.poll("deadline-grid-init");
        for(int i=0;i<GNODES;++i){
            index[i].b.low=RMAX;index[i].children=0;++s.initialized;step("deadline-grid-init");
        }
        for(int i=0;i<GRID_LEAVES;++i){
            leaf[i]={0,0,0,0,0};++s.initialized;step("deadline-grid-init");
        }
        std::size_t n=0;
        auto add=[&](std::initializer_list<std::pair<int,int>> w0){
            const Recipe r=make_recipe(c,w0);
            const Rank key=pack_rank(r);const int q=cell(r.p);
            need(n<mesh,"grid-mesh-add");
            tmp[n]={r.p,key};ids[n++]=q;++leaf[q].count;
            gbox_add(at(GRID_BITS,q).b,r.p,r.p,key);
            ++s.recipes;step("deadline-grid-count");
        };
        for(int i=0;i<K;++i)add({{i,Q}});
        for(int i=0;i<K;++i)for(int j=i+1;j<K;++j)for(int a=1;a<Q;++a)
            add({{i,a},{j,Q-a}});
        for(int i=0;i<K;++i)for(int j=i+1;j<K;++j)for(int k=j+1;k<K;++k)
            for(int a=1;a+1<Q;++a)for(int b=1;a+b<Q;++b)
                add({{i,a},{j,b},{k,Q-a-b}});
        need(n==mesh,"grid-mesh");
        int start=0;
        for(int i=0;i<GRID_LEAVES;++i){
            auto& x=leaf[i];x.from=x.next=start;start+=x.count;
            s.occupied+=x.count>0;s.max_leaf=std::max(s.max_leaf,U(x.count));
            ++s.prefix;step("deadline-grid-prefix");
        }
        need(start==int(mesh),"grid-prefix");
        points=std::make_unique_for_overwrite<GP[]>(mesh);
        watch.poll("deadline-grid-scatter");
        for(std::size_t i=0;i<mesh;++i){
            auto& x=leaf[ids[i]];
            need(x.next<x.from+x.count,"grid-scatter-index");
            points[x.next++]=tmp[i];++s.scatter;step("deadline-grid-scatter");
        }
        tmp.reset();ids.reset();
        // Fixed small boxes inside a dense leaf; no sorting, resplitting, or approximate budget.
        tiles.reserve(mesh/16+1);
        for(int i=0;i<GRID_LEAVES;++i){
            step("deadline-grid-tile-build");
            auto& x=leaf[i];const auto& b=at(GRID_BITS,i).b;
            need(x.next==x.from+x.count,"grid-scatter-complete");
            if(x.count<=BLOCK_POINTS||b.lo==b.hi)continue;
            x.tile_start=tiles.size();
            const int end=x.from+x.count;
            for(int k=x.from;k<end;k+=BLOCK_POINTS){
                GBox z{{},{},RMAX};
                const int after=std::min(k+BLOCK_POINTS,end);
                for(int j=k;j<after;++j){
                    const auto& p=points[j];gbox_add(z,p.p,p.p,p.rank);
                    ++s.tile_build_points;step("deadline-grid-tile-build");
                }
                tiles.push_back(z);++x.tile_count;++s.tiles;
            }
        }
        for(int lev=GRID_BITS-1;lev>=0;--lev)
            for(int i=0,nchild=1<<(3*(lev+1));i<nchild;++i){
                step("deadline-grid-parent");
                const auto& c0=at(lev+1,i);
                if(c0.b.low==RMAX)continue;
                auto& p=at(lev,i>>3);p.children|=std::uint8_t(1U<<(i&7));
                gbox_add(p.b,c0.b.lo,c0.b.hi,c0.b.low);
                ++s.merges;
            }
        need(at(0,0).b.low!=RMAX,"grid-root");
        watch.poll("deadline-grid-after-build");
    }
    Bound bound(const GBox& b,const P& target){
        ++s.box_tests;step("deadline-grid-query");
        P p{};for(int j=0;j<3;++j)p[j]=std::clamp(target[j],b.lo[j],b.hi[j]);
        return {KD::dist(p,target),b.low};
    }
    bool prune(Bound v,const Best& b){
        if(v<b.tuple())return false;
        s.equal_prunes+=v.first==b.error;return true;
    }
    void offer(P p,Rank k,const P& q,Best& best){
        ++s.point_offers;step("deadline-grid-query");
        const I d=KD::dist(p,q);
        if(Bound{d,k}<best.tuple())best={d,k,p};
    }
    void iterate(int from,int end,const P& t,Best& a){
        for(int j=from;j<end;++j)offer(points[j].p,points[j].rank,t,a);
    }
    void visit(int lev,int i,Bound lo,const P& q,Best& b){
#ifdef AHC048_Q16_MORTON_QA
        if(watch.qa_phase==std::string_view("qa-grid-descend"))watch.poll("qa-grid-descend");
#endif
        ++s.tree_visits;step("deadline-grid-query");
        if(prune(lo,b))return;
        const auto& z=at(lev,i);
        if(z.b.lo==z.b.hi){
            ++s.coincident;offer(z.b.lo,z.b.low,q,b);return;
        }
        if(lev==GRID_BITS){
            ++s.leaves;
            const auto& x=leaf[i];const int end=x.from+x.count;
            if(x.tile_count==0){iterate(x.from,end,q,b);return;}
            for(int j=0;j<x.tile_count;++j){
                ++s.tiles_tested;
                const auto& y=tiles[x.tile_start+j];
                const auto z0=bound(y,q);
                if(prune(z0,b)){++s.tiles_pruned;continue;}
                if(y.lo==y.hi){++s.coincident;offer(y.lo,y.low,q,b);}
                else{
                    const int n=x.from+BLOCK_POINTS*j;
                    iterate(n,std::min(n+BLOCK_POINTS,end),q,b);
                }
            }
            return;
        }
        std::array<std::pair<Bound,int>,8> near{};
        int used=0;
        for(unsigned m=z.children;m;m&=m-1){
            const int j=(i<<3)|std::countr_zero(m);
            const auto v=bound(at(lev+1,j).b,q);
            if(prune(v,b))continue;
            int p=used++;
            while(p>0&&v<near[p-1].first){near[p]=near[p-1];--p;}
            near[p]={v,j};
        }
        for(int k=0;k<used;++k){
            // Remaining boxes are no better in the full lower-bound key order.
            if(prune(near[k].first,b))break;
            visit(lev+1,near[k].second,near[k].first,q,b);
        }
    }
    Recipe closest(P q){
        for(int& x:q)x*=Q;
        Best b;
        for(int c=0;c<int(raw.size());++c){
            P p=raw[c];for(int& x:p)x*=Q;
            const Rank k=(1U<<30)|(Rank(c)<<25)|(Rank(Q)<<20);
            offer(p,k,q,b);
        }
        visit(0,0,bound(at(0,0).b,q),q,b);
        need(b.rank!=RMAX,"grid-query-empty");
        return recover(b.point,b.rank);
    }
    Recipe scan(P q)const{
        for(int& x:q)x*=Q;
        Best b;
        for(std::size_t i=0;i<mesh;++i){
            const auto& p=points[i];const I d=KD::dist(p.p,q);
            if(Bound{d,p.rank}<b.tuple())b={d,p.rank,p.p};
        }
        need(b.rank!=RMAX,"grid-scan-empty");return recover(b.point,b.rank);
    }
};

using Cell=std::uint16_t;
constexpr Cell id(int r,int c){return r*N+c;}
constexpr int r_of(Cell x){return x/N;}
constexpr int c_of(Cell x){return x%N;}
constexpr bool adjacent(Cell a,Cell b) {
    return (r_of(a)==r_of(b)&&(a+1==b||b+1==a))||(c_of(a)==c_of(b)&&(a+N==b||b+N==a));
}
struct Geometry{
    std::array<Cell,N> bus{};
    std::array<std::array<Cell,Q>,CAP> rail{};
};
constexpr Geometry make_geometry(){
    Geometry g{};
    for(int r=0;r<N;++r)g.bus[r]=id(r,3);
    for(int band=0;band<3;++band)for(int j=0;j<Q;++j){
        const int a=j/3,b=j%3;
        g.rail[band][j]=id(6*band+a,a%2?b:2-b);
    }
    for(int r=0;r<N;++r)for(int j=0;j<Q;++j)g.rail[3+r][j]=id(r,4+j);
    return g;
}
constexpr auto G=make_geometry();
constexpr bool verify_geo(){
    std::array<bool,N*N> seen{};int used=0;
    for(Cell a:G.bus){if(seen[a])return false;seen[a]=true;++used;}
    for(int i=1;i<N;++i)if(!adjacent(G.bus[i-1],G.bus[i]))return false;
    for(auto r:G.rail){
        if(!adjacent(r[0],G.bus[r_of(r[0])]))return false;
        for(int j=0;j<Q;++j){
            if(seen[r[j]]||(j&&!adjacent(r[j-1],r[j])))return false;
            seen[r[j]]=true;++used;
        }
    }
    return used==388;
}
static_assert(verify_geo());

struct Op{std::uint8_t type;Cell a,b;};
struct Board{
    std::array<std::array<std::uint8_t,N-1>,N> v{};
    std::array<std::array<std::uint8_t,N>,N-1> h{};
    std::vector<Op> ops;
    constexpr void fill(){
        for(auto& a:v)a.fill(1);
        for(auto& a:h)a.fill(1);
    }
    constexpr void clear(Cell a,Cell b){
        need(adjacent(a,b),"wall-edge");
        if(r_of(a)==r_of(b))v[r_of(a)][std::min(c_of(a),c_of(b))]=0;
        else h[std::min(r_of(a),r_of(b))][c_of(a)]=0;
    }
    constexpr void add(Cell x,int c){ops.push_back({1,x,Cell(c)});}
    constexpr void serve(){ops.push_back({2,G.bus[0],0});}
    constexpr void flip(Cell a,Cell b){
        need(adjacent(a,b),"operation-edge");ops.push_back({4,a,b});
    }
    constexpr U hash()const{
        U z=HS;
        for(auto& x:v)for(auto b:x)mix(z,b);
        for(auto& x:h)for(auto b:x)mix(z,b);
        for(auto o:ops){mix(z,o.type);mix(z,o.a);mix(z,o.b);}
        return z;
    }
    void print(std::ostream& out)const{
        auto walls=[&](const auto& a){
            for(const auto& r:a)for(std::size_t i=0;i<r.size();++i)
                out<<int(r[i])<<(i+1==r.size()?'\n':' ');
        };
        walls(v);walls(h);
        for(auto [t,a,b]:ops) {
            out<<int(t)<<' '<<r_of(a)<<' '<<c_of(a);
            if(t==1)out<<' '<<b;
            if(t==4)out<<' '<<r_of(b)<<' '<<c_of(b);
            out<<'\n';
        }
    }
};

struct Ledger{
    int P=0,B=0,V=0,Vmix=0,H=0,T=0,K=0,R=0,C=0,F=0,O=0,left=0,pure=0;
};
constexpr inline Ledger accounts(int K,int T,const std::vector<Recipe>& tape,Watch& watch){
    Ledger z{};z.H=tape.size();z.T=T;z.K=K;
    std::array<int,20> rem{};
    int live=0;
    for(const auto& a:tape){
        watch.tick("deadline-accounts");
        if(a.n==1){++z.pure;continue;}
        need(a.n==2||a.n==3,"support");
        int pending=0,total=0;
        for(int j=0;j<a.n;++j) {
            const int k=a.col(j),w=a.w(j);
            need(k<K&&0<w&&w<Q&&(j==0||a.col(j-1)<k),"mixed-term");
            total+=w;
            pending+=w>rem[k];
        }
        need(total==Q,"mixed-volume");
        z.P=std::max(z.P,live+pending);
        z.Vmix+=pending;
        for(int j=0;j<a.n;++j) {
            const int k=a.col(j),w=a.w(j),s=rem[k];
            z.C+=1+int(0<s&&s<w);
            z.F+=0<s&&s<=w;
            rem[k]=(s+Q-w)%Q;
            live+=int(rem[k]>0)-int(s>0);
        }
    }
    for(int r:rem)z.left+=r;
    z.V=z.Vmix+z.pure;
    need(z.left==Q*(z.V-z.H)&&z.Vmix==z.F+live,"material-account");
    need(0<=z.P&&z.P<=std::min(CAP,K+3),"peak");
    const int base=z.H+z.V+2*z.C-z.F;
    need(T>=base,"base-T-unavailable");
    z.B=std::max(z.P,z.Vmix-(T-base));
    need(z.B<=CAP,"body-capacity-unavailable");
    z.R=std::max(0,z.Vmix-z.B);z.O=base+z.R;
    need(z.O<=T&&(z.H!=HK||z.O<=10038),"operation-bound");
    if(z.H==HK&&T>=LOW)need(z.B==z.P,"large-T-expected-min-body");
    return z;
}

constexpr inline Board emit(const std::vector<Recipe>& tape,const Ledger& z,Watch& watch){
    Board b;b.fill();b.ops.reserve(z.O);
    for(int j=1;j<N;++j)b.clear(G.bus[j-1],G.bus[j]);
    for(int l=0;l<z.B;++l)for(int j=1;j<Q;++j)b.clear(G.rail[l][j-1],G.rail[l][j]);
    std::array<int,20> color_rail{};color_rail.fill(-1);
    std::array<int,CAP> offset{};
    std::uint32_t free=(1u<<z.B)-1,virgin=free;
    constexpr Cell bus=G.bus[0];
    int peak=0,pours=0,ret=0,chunks=0,wallcuts=0,full=0,step=0;
    for(const auto& a:tape){
        if((step++&15)==0)watch.poll("deadline-render");
        if(a.n==1){
            need(a.col(0)<z.K&&a.w(0)==Q,"pure-dose");
            b.add(bus,a.col(0));++pours;b.serve();continue;
        }
        std::array<int,3> pending{-1,-1,-1};
        for(int j=0;j<a.n;++j){
            const int k=a.col(j),old=color_rail[k],want=a.w(j);
            const int ready=old<0?0:Q-offset[old];
            if(want<=ready)continue;
            need(free!=0,"render-capacity");
            const auto newborn=free&virgin;
            const int l=std::countr_zero(newborn?newborn:free);
            const auto bit=std::uint32_t(1)<<l;
            free^=bit;pending[j]=l;
            const Cell x=G.rail[l][0];
            if(newborn)virgin^=bit;
            else{
                need(offset[l]==Q,"refill-is-not-dry");
                b.flip(G.bus[r_of(x)],x);++ret;
            }
            offset[l]=0;b.add(x,k);++pours;
        }
        peak=std::max(peak,z.B-std::popcount(free));
        std::uint32_t release=0;
        for(int j=0;j<a.n;++j){
            const int k=a.col(j);
            int want=a.w(j);
            while(want){
                if(color_rail[k]<0){
                    need(pending[j]>=0,"missing-pending-dose");
                    color_rail[k]=std::exchange(pending[j],-1);
                }
                const int l=color_rail[k],s=offset[l],use=std::min(Q-s,want),e=s+use;
                need(use>0&&e<=Q,"dose-position");
                const auto& r=G.rail[l];
                if(e<Q){b.flip(r[e-1],r[e]);++wallcuts;}
                b.flip(s?r[s-1]:G.bus[r_of(r[0])],r[s]);++chunks;
                offset[l]=e;want-=use;
                if(e==Q){
                    color_rail[k]=-1;const auto bit=1u<<l;
                    need(!(release&bit)&&!(free&bit),"double-release");
                    release|=bit;++full;
                }
            }
            need(pending[j]<0,"unused-pending-dose");
        }
        b.serve();
        free|=release; // Do not reuse any cross-color second lane before this serve.
    }
    int left=0;for(int c:color_rail)if(c>=0)left+=Q-offset[c];
    need(left==z.left&&peak==z.P&&pours==z.V&&ret==z.R&&chunks==z.C&&
         wallcuts==z.C-z.F&&full==z.F&&int(b.ops.size())==z.O,"physical-account");
    watch.poll("deadline-after-render");return b;
}

struct Round {
    static constexpr U S=100000000ULL,DEN=10ULL*Q*S;
    U low=0,high=0;
    constexpr void add(I squared){
        need(squared>=0,"negative-square");
        const X a=X(squared)*S*S;
        U k=0;
        if consteval {
            for(int i=63;i>=0;--i){
                const U v=k|(U(1)<<i);
                if(X(v)*v<=a)k=v;
            }
        } else {
            k=static_cast<U>(std::sqrt(static_cast<long double>(a)));
        }
        while(X(k)*k>a)--k;
        while(X(k+1)*(k+1)<=a)++k;
        low+=k;high+=k+(X(k)*k!=a);
    }
    // If one root is not an exact integer at this scale, the sum is strictly below high.
    constexpr std::pair<I,I> bounds()const{
        return {static_cast<I>((2*low+DEN)/(2*DEN)),
                static_cast<I>((2*high+DEN-(low<high))/(2*DEN))};
    }
};
static_assert(2ULL*HK*(3ULL*Q*100000*Round::S)+Round::DEN < std::numeric_limits<U>::max());
struct Pick{
    bool ready=false;
    int done=0;
    I cost=INF,lo=INF,hi=INF;
    U mesh=0,unique=0,charge=0,polls=0,rhash=HS,bhash=0;
    const char* stop="before-plan";
    GridStats grid{};
    Ledger stock{};
    Board board{};
};
constexpr inline void check_tape(const std::vector<Recipe>& t,const std::vector<P>& goal,Round& e,U& hash,Watch& w){
    need(t.size()==goal.size()&&t.size()<=HK,"tape-length");
    for(std::size_t i=0;i<t.size();++i){
        if((i&31)==0)w.poll("deadline-round");
        P p=goal[i];for(int& v:p)v*=Q;
        e.add(KD::dist(t[i].p,p));
        const auto& a=t[i];mix(hash,a.n);
        for(int j=0;j<a.n;++j){mix(hash,a.col(j));mix(hash,a.w(j));}
    }
}
constexpr inline void finish(Pick& z,int k,int T,int D,const std::vector<P>& goal,
                   const std::vector<Recipe>& t,Watch& w){
    Round r;
    check_tape(t,goal,r,z.rhash,w);
    z.stock=accounts(k,T,t,w);
    w.poll("deadline-before-render");
    auto b=emit(t,z.stock,w);
    const auto [a,c]=r.bounds();
    const I base=1+I(D)*(z.stock.V-z.stock.H);
    z.lo=base+a;z.hi=base+c;
    need(a==c,"score-rounding-ambiguous");
    z.bhash=b.hash();
    w.poll("deadline-final");
    z.board=std::move(b);z.cost=z.lo;z.ready=true;z.stop="complete";
}
inline Pick solve(int K,int T,int D,const std::vector<P>& tube,const std::vector<P>& goal,
                  Watch& watch,std::vector<Recipe>* save_tape=nullptr,int brute_first=0){
    Pick z;
    try{
        watch.poll("deadline-before-plan");
        need(K==int(tube.size())&&1<=K&&K<=20&&!goal.empty()&&goal.size()<=HK,"case-shape");
        std::vector<Recipe> tape;tape.reserve(goal.size());
        {
            CountedGrid kd(tube,watch,z.grid);z.mesh=kd.mesh;
            for(const auto& goal:goal){
                if((z.done&15)==0)watch.poll("deadline-target");
                const auto x=kd.closest(goal);
                if(z.done<brute_first){
                    const auto y=kd.scan(goal);
                    need(x.p==y.p&&x.term==y.term&&x.n==y.n,"KD-versus-scan");
                }
                tape.push_back(x);++z.done;
            }
        }
        finish(z,K,T,D,goal,tape,watch);
        if(save_tape&&z.ready)*save_tape=std::move(tape);
    }catch(const Stop& e){z.stop=e.why;}
    catch(const std::bad_alloc&){z.stop="allocation";}
    z.charge=watch.charge;z.polls=watch.polls;
    return z;
}
template<class Solver>
Pick bounded(const Solver& s,Clock::time_point cut,bool fixed){
    const auto cv=[](const auto& a){
        P x{};
        for(int j=0;j<3;++j)x[j]=std::llround(a[j]*100000);
        return x;
    };
    Pick empty;
    if(!fixed && Clock::now()+std::chrono::milliseconds(3)>=cut){
        empty.stop="deadline-no-slot";return empty;
    }
    try{
        std::vector<P> tube,target;tube.reserve(s.k);target.reserve(s.h);
        for(const auto& x:s.tube)tube.push_back(cv(x));
        for(const auto& x:s.target)target.push_back(cv(x));
        Watch guard{cut,!fixed};
        return solve(s.k,s.t,s.d,tube,target,guard);
    }catch(const std::bad_alloc&){empty.stop="allocation-input";return empty;}
}
constexpr inline bool choose(const Pick& a,int arm,I old){
    return arm==2&&a.ready&&a.cost<old;
}
inline bool select(const Pick& a,int arm,I old,std::ostream& out,std::ostream& diag){
    const bool take=choose(a,arm,old);
    diag<<"Q16MEDIUM arm "<<arm<<" ready "<<a.ready<<" done "<<a.done
        <<" stop "<<a.stop<<" mesh "<<a.mesh<<" unique "<<a.unique<<" charge "<<a.charge<<" polls "<<a.polls
        <<" P "<<a.stock.P<<" B "<<a.stock.B<<" V "<<a.stock.V<<" O "<<a.stock.O<<" left "<<a.stock.left
        <<" score "<<a.cost<<" lower "<<a.lo<<" upper "<<a.hi<<" recipe "<<a.rhash<<" output "<<a.bhash
        <<" grid_init "<<a.grid.initialized<<" grid_count "<<a.grid.recipes
        <<" grid_prefix "<<a.grid.prefix<<" grid_scatter "<<a.grid.scatter
        <<" grid_merge "<<a.grid.merges<<" grid_tile "<<a.grid.tiles<<" grid_tile_points "<<a.grid.tile_build_points
        <<" grid_occupied "<<a.grid.occupied<<" grid_max_leaf "<<a.grid.max_leaf
        <<" grid_box "<<a.grid.box_tests<<" grid_visit "<<a.grid.tree_visits<<" grid_leaves "<<a.grid.leaves
        <<" grid_tile_test "<<a.grid.tiles_tested<<" grid_tile_pruned "<<a.grid.tiles_pruned
        <<" grid_point "<<a.grid.point_offers<<" grid_equal_pruned "<<a.grid.equal_prunes
        <<" grid_coincident "<<a.grid.coincident
        <<" old "<<old<<" chosen "<<take<<" actual "<<(take?a.cost:old)<<'\n';
    if(take)a.board.print(out);
    return take;
}
} // namespace q16medium48

namespace q20pool {
using I64=std::int64_t;
using U64=std::uint64_t;
using I128=__int128_t;
constexpr int N=20, Q=20, q=10, bus=6, MaxLanes=27;
constexpr int Hedges=N*(N-1), Edges=2*Hedges;
enum Phase { Setup, Mix, Draw };
struct Unavailable { std::string reason; };
void need(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
enum class QPhase { Setup, Three, Four, Accounts, Render, OldCert, NewCert, Output };
using QClock=std::chrono::steady_clock;
struct StopClock { QPhase phase; };
inline const char* phase_name(QPhase p){
    switch(p){
        case QPhase::Setup:return "setup";
        case QPhase::Three:return "search3";
        case QPhase::Four:return "search4";
        case QPhase::Accounts:return "accounts";
        case QPhase::Render:return "physical-render";
        case QPhase::OldCert:return "old-score-proof";
        case QPhase::NewCert:return "new-score-proof";
        case QPhase::Output:return "output-commit";
    }
    return "invalid";
}
struct TimeGate {
    QClock::time_point stop;
    bool live=true;
    QPhase phase=QPhase::Setup;
    std::optional<QPhase> synthetic;
    int synthetic_after=0;
    U64 polls=0,hits=0;
    std::array<U64,8> by_phase={};
    bool due() noexcept {
        ++polls;
        ++by_phase[static_cast<unsigned>(phase)];
        if(synthetic && *synthetic==phase && ++hits>=static_cast<U64>(std::max(1,synthetic_after)))
            return true;
        return live&&QClock::now()>=stop;
    }
    void poll(){if(due())throw StopClock{phase};}
    void enter(QPhase p){phase=p;poll();}
};

struct Budget {
    std::array<U64,3> ticks={};
    struct CapEvidence {
        int opcode=-1,wall=-1,cell=-1,ops=-1;
        int served=0,poured=0,left=0,split=0,release=0,reset=0,pad=0;
        int reserved_wraps=0,reserved_visits=0;
    } cap;
    // Pure fixed-work accounting. No time source and no timed cutoff.
    TimeGate* gate=nullptr;
    void work(Phase p,bool eager=false){
        ++ticks[p];
        if(gate&&(eager||!(ticks[p]&63)))gate->poll();
    }
};
struct Counts {
    U64 pair_cache=0, tri_cache=0, query=0, tri=0, cap_reject=0,
        bound_reject=0, bound_value=0, tail_reject=0, lines=0, candidates=0;
};
struct V {
    I64 x=0,y=0,z=0;
    V operator-(V w) const{return{x-w.x,y-w.y,z-w.z};}
    V operator+(V w) const{return{x+w.x,y+w.y,z+w.z};}
    V operator*(I64 a) const{return{x*a,y*a,z*a};}
};
I64 dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
I128 floordiv(I128 a,I128 positive){
    need(positive>0,"division denominator");
    I128 t=a/positive;
    if(a%positive<0)--t;
    return t;
}
int clamp128(I128 a,int lo,int hi){
    if(a<lo)return lo;
    if(a>hi)return hi;
    return int(a);
}
V read_v(){
    V a;
    need(bool(std::cin>>a.x>>a.y>>a.z),"coordinate record");
    need(0<=a.x&&a.x<=100000&&0<=a.y&&a.y<=100000&&0<=a.z&&a.z<=100000,"coordinate domain");
    return a;
}

struct Recipe {
    int n=0;
    std::array<int,4> k={-1,-1,-1,-1}, w={-1,-1,-1,-1};
};
Recipe normalized(std::array<int,3> k,std::array<int,3> w,int n){
    for(int i=0;i<n;++i)for(int j=i+1;j<n;++j) if(k[i]>k[j]){
        std::swap(k[i],k[j]);std::swap(w[i],w[j]);
    }
    return {n,{k[0],k[1],k[2],-1},{w[0],w[1],w[2],-1}};
}
bool before(const Recipe& a,const Recipe& b){
    const auto ord=std::lexicographical_compare_three_way(
        a.k.begin(),a.k.begin()+a.n,b.k.begin(),b.k.begin()+b.n);
    if(ord!=0)return ord<0;
    return std::lexicographical_compare(a.w.begin(),a.w.begin()+a.n,b.w.begin(),b.w.begin()+b.n);
}
struct Pick{I64 d=std::numeric_limits<I64>::max();Recipe rec;};
void valid(const Recipe& r,int K,int grid){
    need(1<=r.n&&r.n<=4,"support arity");
    int sum=0;
    for(int i=0;i<r.n;++i){
        need(0<=r.k[i]&&r.k[i]<K&&1<=r.w[i]&&r.w[i]<=grid&&
             (!i||r.k[i-1]<r.k[i]),"weight/tube domain");
        sum+=r.w[i];
    }
    need(sum==grid,"non-unit recipe");
}
Recipe pure(int k,int grid){return{1,{k,-1,-1},{grid,-1,-1}};}

struct LineHits { int a=0,b=0,n=0; };
LineHits line(V w,V u,I64 uu,int lo,int hi){
    if(lo>hi)return{};
    if(!uu)return {lo,hi,1+(lo!=hi)};
    const I128 a=floordiv(-I128(dot(w,u)),uu);
    const int x=clamp128(a,lo,hi),y=clamp128(a+1,lo,hi);
    return {x,y,1+(x!=y)};
}
struct Interval{int lo=0,hi=-1;};
I128 quadratic(I128 a,I128 b,I128 c,int z){return (a*z+2*b)*z+c;}
Interval interval(I128 a,I128 b,I128 c,int lo,int hi,I128 cut,Counts& cnt,Budget& lim){
    if(lo>hi)return {};
    const auto ok=[&](int n){
        lim.work(Mix);
        ++cnt.bound_value;
        return quadratic(a,b,c,n)<=cut;
    };
    if(a==0){
        need(b==0,"nonconstant projection of parallel vector");
        return ok(lo)?Interval{lo,hi}:Interval{};
    }
    need(a>0,"negative Gram determinant");
    const I128 x=floordiv(-b,a);
    const int s=clamp128(x,lo,hi),t=clamp128(x+1,lo,hi);
    const int m=quadratic(a,b,c,s)<=quadratic(a,b,c,t)?s:t;
    if(!ok(m))return{};
    int left=lo,right=hi;
    if(!ok(lo)){
        int l=lo,r=m;
        while(r-l>1){
            const int h=(l+r)/2;
            if(ok(h))r=h;else l=h;
        }
        left=r;
    }
    if(!ok(hi)){
        int l=m,r=hi;
        while(r-l>1){
            const int h=(l+r)/2;
            if(ok(h))l=h;else r=h;
        }
        right=l;
    }
    return {left,right};
}
struct PairGeo { int i,j;V u;I64 uu; };
struct Side {
    int i=0,j=0,k=0;
    V v{},u{};
    I64 vv=0,vu=0,uu=0;
};
struct TriGeo{std::array<int,3> ids;std::array<Side,3> sides;};
struct Search {
    const std::vector<V>& p;
    int K,grid;
    std::vector<PairGeo> pairs;
    std::vector<TriGeo> tris;
    Search(const std::vector<V>& p_,int grid_,Budget& lim,Counts& cnt):
        p(p_),K(int(p.size())),grid(grid_) {
        lim.work(Setup,true);
        need(1<=K&&K<=20&&2<=grid&&grid<=Q,"search domain");
        pairs.reserve(K*(K-1)/2);
        tris.reserve(K*(K-1)*(K-2)/6);
        for(int i=0;i<K;++i)for(int j=i+1;j<K;++j){
            lim.work(Setup);
            const V u=p[i]-p[j];
            pairs.push_back({i,j,u,dot(u,u)});
            ++cnt.pair_cache;
            for(int k=j+1;k<K;++k){
                lim.work(Setup);
                TriGeo s{{i,j,k},{}};
                for(int a=0;a<3;++a){
                    const int ii=s.ids[a],jj=s.ids[a==0?1:0],kk=s.ids[a==2?1:2];
                    const V v=p[ii]-p[kk],w=p[jj]-p[kk];
                    s.sides[a]={ii,jj,kk,v,w,dot(v,v),dot(v,w),dot(w,w)};
                }
                tris.push_back(s);
                ++cnt.tri_cache;
            }
        }
    }

    Pick one(V y,const std::array<int,20>& cap,Budget& lim,Counts& cnt) const {
        lim.work(Mix,true);
        ++cnt.query;
        Pick best;
        const auto consider=[&](const Recipe& r,V z){
            lim.work(Mix);
            ++cnt.candidates;
            const I64 d=dot(z,z);
            if(d<best.d || (d==best.d && before(r,best.rec)))best={d,r};
        };
        for(int i=0;i<K;++i){
            need(0<=cap[i]&&cap[i]<=grid,"query cap");
            consider(pure(i,grid),(p[i]-y)*grid);
        }
        for(const auto& e:pairs){
            lim.work(Mix);
            const auto [i,j,u,uu]=e;
            const int lo=std::max(1,grid-cap[j]),hi=std::min(cap[i],grid-1);
            if(lo>hi)continue;
            const V w=(p[j]-y)*grid;
            const auto h=line(w,u,uu,lo,hi);
            const auto eval=[&](int a){consider({2,{i,j,-1},{a,grid-a,-1}},w+u*a);};
            if(h.n)eval(h.a);
            if(h.n==2)eval(h.b);
        }
        for(const auto& t:tris){
            lim.work(Mix);
            ++cnt.tri;
            int idx=0;
            for(int j=1;j<3;++j)if(cap[t.ids[j]]<cap[t.ids[idx]])idx=j;
            const auto [i,j,k,v,u,vv,vu,uu]=t.sides[idx];
            const int lo=std::max(1,grid-cap[j]-cap[k]),hi=std::min(cap[i],grid-2);
            if(lo>hi || !cap[j] || !cap[k]){++cnt.cap_reject;continue;}
            const V w=(p[k]-y)*grid;
            const I64 wv=dot(w,v),wu=dot(w,u),ww=dot(w,w);
            const I128 a=uu?I128(vv)*uu-I128(vu)*vu:vv;
            const I128 b=uu?I128(wv)*uu-I128(wu)*vu:wv;
            const I128 c=uu?I128(ww)*uu-I128(wu)*wu:ww;
            const I128 den=uu?uu:1;
            const auto r=interval(a,b,c,lo,hi,I128(best.d)*den,cnt,lim);
            if(r.lo>r.hi){++cnt.bound_reject;continue;}
            for(int n=r.lo;n<=r.hi;++n){
                lim.work(Mix);
                if(quadratic(a,b,c,n)>I128(best.d)*den){++cnt.tail_reject;continue;}
                const int s0=std::max(1,grid-n-cap[k]),s1=std::min(cap[j],grid-n-1);
                if(s0>s1)continue;
                ++cnt.lines;
                const V z=w+v*n;
                const auto h=line(z,u,uu,s0,s1);
                const auto eval=[&](int m){
                    consider(normalized({i,j,k},{n,m,grid-n-m},3),z+u*m);
                };
                if(h.n)eval(h.a);
                if(h.n==2)eval(h.b);
            }
        }
        valid(best.rec,K,grid);
        return best;
    }
};

int xy(int r,int c){return r*N+c;}
struct Edge {int u=0,v=0;};
Edge make_edge(int u,int v){
    if(u>v)std::swap(u,v);
    need(0<=u&&v<N*N&& (v-u==N||(v-u==1&&u/N==v/N)),"edge adjacency");
    return {u,v};
}
int edge_index(Edge e){
    const int r=e.u/N,c=e.u%N;
    return e.v-e.u==N?Hedges+r*N+c:r*(N-1)+c;
}

struct Shape {
    std::array<std::array<int,12>,MaxLanes> path={};
    std::array<Edge,MaxLanes> gateL={},gateR={};
    std::bitset<Edges> initial;
    explicit Shape(Budget& count){
        count.work(Draw);
        for(int r=0;r+1<N;++r)for(int c:{6,13})
            initial.set(edge_index(make_edge(xy(r,c),xy(r+1,c))));
        for(int c=6;c<13;++c)initial.set(edge_index(make_edge(xy(0,c),xy(0,c+1))));
        for(int i=0;i<MaxLanes;++i){
            count.work(Draw);
            const int r=1+2*(i/3),z=i%3;
            const int c0=z==0?5:z==1?7:14,c=z==2?13:6,sign=z==0?-1:1;
            for(int k=0;k<6;++k){
                path[i][k]=xy(r,c0+sign*k);
                path[i][6+k]=xy(r+1,c0+sign*(5-k));
            }
            gateL[i]=make_edge(xy(r,c),path[i][0]);
            gateR[i]=make_edge(xy(r+1,c),path[i][11]);
            for(int j=0;j<11;++j)if(j!=q-1)initial.set(edge_index(e(i,j)));
            initial.set(edge_index(gateR[i]));
        }
        need(initial.count()==342,"initial wall shape");
    }
    Edge e(int i,int j) const{
        need(0<=i&&i<MaxLanes&&0<=j&&j<11,"inner U path edge");
        return make_edge(path[i][j],path[i][j+1]);
    }
};
struct Lane {
    int a=0,b=-1,lot=0,color=-1;
    bool h=false;
    int full() const{return std::max(0,b-a+1);}
    int stock() const{return 2*full()+int(h);}
};
struct Action {int op,a,b=-1;};
struct Load {int offset,tag,color,slot;};
struct Dose {int tag,color,slot,units;};
struct Keep {int color,tag,slot,units;};
struct Cup {
    int begin=0,attach=-1,serve=0;
    Recipe recipe;
    std::vector<Dose> draws;
    std::vector<int> retired;
    std::vector<Keep> left;
};
struct Motion {
    int mixed=0,direct=0,w=0,retired=0,first=0,reload=0,peak=0,max_wrap=0,four=0,support=0;
    int left=0,split=0,release=0,reset=0,pad=0,visits=0,mixed_pours=0;
    int half_made=0,half_used=0;
};
struct Finished {
    std::string bytes;
    int H=0,V=0,O=0,ending_units=0,conservative_O=0;
    Motion m;
    std::vector<Load> loads;
    std::vector<Cup> trace;
};
enum Wall { Left,Split,Release,Reset,Padding };

class Pool {
  public:
    Pool(int K_,int H_,int T_,int n_,Budget& work,int pad):
      count(work),shape(count),open(shape.initial),K(K_),H(H_),T(T_),S(n_) {
        need(1<=K&&K<=20&&1<=H&&H<=1000&&2*H<=T&&T<=64000&&
             1<=S&&S<=MaxLanes&&0<=pad&&pad<=T+1,"fixed domain");
        active.fill(-1);
        ops.reserve(std::min(T,2*H+22*H+3*K+pad));
        trace.reserve(H);
        loads.reserve(H+K);
        // Two mutually isolated dry cells outside every productive component.
        // Synthetic-only padding exercises exact output cap, never a solver move.
        const auto sp=make_edge(xy(19,0),xy(19,1));
        for(int i=0;i<pad;++i)flip(sp,!opened(sp),Padding);
    }

    void one(const Recipe& r){
        count.work(Draw);
        valid(r,K,Q);
        need(int(trace.size())<H,"too many deliveries");
        Cup cup;
        cup.begin=int(ops.size());
        cup.recipe=r;
        for(int i=0;i<r.n;++i)delivered[r.k[i]]+=r.w[i];
        if(r.n==1){
            pour(bus,r.k[0]);
            ++m.direct;
        }else{
            ++m.mixed;m.four+=(r.n==4);m.support+=r.n;
            int nwrap=0;
            for(int i=0;i<r.n;++i) {
                const int c=r.k[i],d=r.w[i],old=active[c];
                if(old<0){
                    const int new_id=load(c);
                    active[c]=new_id;
                    cup.draws.push_back({s[new_id].lot,c,new_id,d});
                }else if(d<=s[old].stock()){
                    cup.draws.push_back({s[old].lot,c,old,d});
                }else{
                    const int r0=s[old].stock();
                    need(r0>0,"assigned slot empty");
                    cup.draws.push_back({s[old].lot,c,old,r0});
                    // Cannot reuse the old slot during this cup. The old stock
                    // will enter the collector only after all preparation.
                    const int new_id=load(c);
                    active[c]=new_id;
                    cup.draws.push_back({s[new_id].lot,c,new_id,d-r0});
                    ++nwrap;
                }
            }
            m.w+=nwrap;
            m.max_wrap=std::max(m.max_wrap,nwrap);
            m.visits+=int(cup.draws.size());
            int peak=0;
            for(int i=0;i<S;++i)peak+=(s[i].lot!=0);
            need(peak<=K+r.n&&peak<=S,"pre-cup slot bound");
            m.peak=std::max(m.peak,peak);
            std::array<Attach,16> pending={};
            int n=0;
            for(const auto& x:cup.draws)prepare(x.slot,x.units,pending,n);
            need(n<=14,"proved pending-attachment bound");
            cup.attach=int(ops.size());
            for(int i=0;i<n;++i)flip(pending[i].e,true,pending[i].type);
        }
        cup.serve=int(ops.size());
        append({2,bus});
        for(int i=0;i<S;++i){
            if(s[i].lot && !s[i].stock()) {
                cup.retired.push_back(s[i].lot);
                if(active[s[i].color]==i)active[s[i].color]=-1;
                s[i].color=-1;
                s[i].lot=0;
            }
        }
        m.retired+=int(cup.retired.size());
        int leftovers=0;
        for(int i=0;i<S;++i)leftovers+=(s[i].lot!=0);
        for(int k=0;k<K;++k)if(active[k]>=0){
            const int i=active[k];
            need(s[i].color==k&&s[i].lot!=0&&s[i].stock()>0&&s[i].stock()<Q,
                 "ending color slot/stock");
            cup.left.push_back({k,s[i].lot,i,s[i].stock()});
        }
        need(leftovers==int(cup.left.size()),"multiple live lots after a cup");
        trace.push_back(std::move(cup));
    }

    Finished finish(){
        count.work(Draw);
        need(int(trace.size())==H,"incomplete candidate cannot be serialized");
        int stock=0,bits=0,remain=0;
        std::array<int,20> tail={};
        for(int c=0;c<K;++c)if(active[c]>=0){
            const auto& l=s[active[c]];
            stock+=l.stock();bits+=int(l.h);++remain;
            tail[c]=l.stock();
        }
        for(int c=0;c<K;++c)
            need(Q*poured[c]==delivered[c]+tail[c],"per-color supply/demand conservation");
        need((V-H)*Q==stock && 0<=V-H&&V-H<K && m.mixed_pours==m.retired+remain,
             "material/leftover ledger");
        need(m.w<=m.retired&&m.retired<=m.mixed,"whole trajectory batch count");
        need(m.half_made-m.half_used==bits&&bits<=K&&m.half_made+m.half_used<=2*m.mixed+2*m.four+2*m.w,
             "whole trajectory half count");
        need(m.support<=3*m.mixed+m.four&&m.visits==m.support+m.w&&m.left<=2*m.visits-m.retired&&
             m.split<=5*m.half_made&&m.release==m.half_used&&m.reset<=3*m.reload&&m.reload<=m.mixed,
             "per-kind wall count");
        const int bound=2*H+15*m.mixed+8*m.four+3*K+7*m.w;
        need(int(ops.size())==H+V+m.left+m.split+m.release+m.reset+m.pad&&
             int(ops.size())<=bound+m.pad && int(ops.size())<=T,"operation bound");
        // Budget failure always occurs against the real operation stream
        // before a candidate is materialized. There is no partial stdout.
        std::ostringstream out;
        for(int r=0;r<N;++r){
            count.work(Draw);
            for(int c=0;c+1<N;++c)
                out<<int(!shape.initial.test(edge_index(make_edge(xy(r,c),xy(r,c+1)))))<<(c+2==N?'\n':' ');
        }
        for(int r=0;r+1<N;++r){
            count.work(Draw);
            for(int c=0;c<N;++c)
                out<<int(!shape.initial.test(edge_index(make_edge(xy(r,c),xy(r+1,c)))))<<(c+1==N?'\n':' ');
        }
        for(auto a:ops){
            count.work(Draw);
            out<<a.op<<' '<<a.a/N<<' '<<a.a%N;
            if(a.op==1)out<<' '<<a.b;
            if(a.op==4)out<<' '<<a.b/N<<' '<<a.b%N;
            out<<'\n';
        }
        return {out.str(),H,V,int(ops.size()),stock,bound,m,std::move(loads),std::move(trace)};
    }

  private:
    struct Attach {Edge e;Wall type;};
    Budget& count;
    Shape shape;
    std::bitset<Edges> open;
    std::array<Lane,MaxLanes> s={};
    std::bitset<MaxLanes> used;
    std::array<int,20> active={},poured={},delivered={};
    std::vector<Action> ops;
    std::vector<Load> loads;
    std::vector<Cup> trace;
    int K,H,T,S,V=0,tag=1;
    Motion m;

    bool opened(Edge e) const{return open.test(edge_index(e));}
    void append(Action a,int wall=-1) {
        count.work(Draw);
        if(int(ops.size())>=T){
            count.cap={a.op,wall,a.a,int(ops.size()),int(trace.size()),V,
                       m.left,m.split,m.release,m.reset,m.pad,m.w,m.visits};
            throw Unavailable{"operation_cap"};
        }
        ops.push_back(a);
    }
    void flip(Edge e,bool to,Wall why){
        need(opened(e)!=to,"redundant wall");
        append({4,e.u,e.v},int(why));open.set(edge_index(e),to);
        if(why==Left)++m.left;
        else if(why==Split)++m.split;
        else if(why==Release)++m.release;
        else if(why==Reset)++m.reset;
        else ++m.pad;
    }
    void pour(int i,int c){
        need(0<=c&&c<K,"pour color");
        append({1,i,c});
        ++V;++poured[c];
    }
    int load(int c){
        count.work(Draw);
        int i=0;
        while(i<S && s[i].lot)++i;
        if(i==S)throw Unavailable{"insufficient_slots"};
        need(!s[i].stock(),"unused slot still has material");
        const int was=m.reset;
        const auto g=shape.gateL[i],edge_q=shape.e(i,q-1);
        if(opened(g))flip(g,false,Reset);
        if(opened(edge_q))flip(edge_q,false,Reset);
        for(int j=0;j<11;++j)if(j!=q-1&&!opened(shape.e(i,j)))flip(shape.e(i,j),true,Reset);
        need(m.reset-was<=(used.test(i)?3:0),"slot reset wall count");
        if(used.test(i))++m.reload;else ++m.first;
        used.set(i);
        s[i]={0,q-1,tag++,c,false};
        loads.push_back({int(ops.size()),s[i].lot,c,i});
        pour(shape.path[i][0],c);
        ++m.mixed_pours;
        return i;
    }
    void prepare(int i,int d,std::array<Attach,16>& wait,int& n){
        count.work(Draw);
        auto& u=s[i];
        need(0<d&&d<=u.stock(),"draw crosses an unpartitioned lot");
        const auto attach=[&](Edge e,Wall kind){
            need(n<int(wait.size()),"too many pending doses");
            wait[n++]={e,kind};
        };
        if(d%2) {
            if(u.h){
                attach(shape.e(i,u.b+1),Release);
                u.h=false;
                ++m.half_used;
            }else{
                const int b=u.b;
                need(u.a<=b&&b+2<12,"dry tail invariant");
                flip(shape.e(i,b+1),false,Split);
                if(u.a<b)flip(shape.e(i,b-1),false,Split);
                flip(shape.e(i,b),true,Split);
                flip(shape.e(i,b),false,Split);
                attach(shape.e(i,b+1),Split);
                --u.b;u.h=true;
                ++m.half_made;
            }
        }
        const int part=d/2;
        need(part<=u.full(),"insufficient coarse cells");
        if(part){
            const int end=u.a+part-1;
            if(end<u.b)flip(shape.e(i,end),false,Left);
            attach(u.a?shape.e(i,u.a-1):shape.gateL[i],Left);
            u.a+=part;
        }
    }
};

Finished render(const std::vector<Recipe>& tape,int K,int T,int slots,Budget& work,int pad=0){
    Pool p(K,int(tape.size()),T,slots,work,pad);
    for(const auto& r:tape)p.one(r);
    return p.finish();
}
std::vector<Recipe> direct_tape(const std::vector<V>& colors,const std::vector<V>& y){
    std::vector<Recipe> out;
    for(V t:y){
        int k=0;
        auto d=std::numeric_limits<I64>::max();
        for(int i=0;i<int(colors.size());++i){
            const V z=colors[i]-t;
            const I64 e=dot(z,z);
            if(e<d){d=e;k=i;}
        }
        out.push_back(pure(k,Q));
    }
    return out;
}
std::vector<Recipe> nearest_tape(const std::vector<V>& colors,const std::vector<V>& y,
                                int grid,Budget& b,Counts& p){
    need(grid==10||grid==20,"comparison grid");
    const Search index(colors,grid,b,p);
    std::array<int,20> caps={};caps.fill(grid);
    std::vector<Recipe> out;out.reserve(y.size());
    for(V v:y){
        auto rec=index.one(v,caps,b,p).rec;
        for(int i=0;i<rec.n;++i)rec.w[i]*=Q/grid;
        out.push_back(rec);
    }
    return out;
}
struct Outcome {
    std::optional<Finished> raw;
    std::string status="unknown";
    Budget b;
    Counts s;
};
Outcome study(const std::vector<V>& colors,const std::vector<V>& y,int T,int grid,int pad){
    Outcome out;
    try{
        const auto tape=nearest_tape(colors,y,grid,out.b,out.s);
        out.raw=render(tape,int(colors.size()),T,MaxLanes,out.b,pad);
        out.status="complete";
    }catch(const Unavailable& e){out.status=e.reason;}
    catch(const std::runtime_error&){out.raw.reset();out.status="candidate_invalid";}
    return out;
}
// Only use the candidate if complete and in-cap. No score-based adoption in
// this artificial study. Caller-provided completed old output is immutable.
const Finished& chosen(const Outcome& fresh,const Finished& old){
    return fresh.raw?*fresh.raw:old;
}

Recipe read_recipe(int K){
    Recipe x;
    need(bool(std::cin>>x.n)&&1<=x.n&&x.n<=3,"invalid recipe");
    for(int j=0;j<x.n;++j)need(bool(std::cin>>x.k[j]>>x.w[j]),"recipe field");
    valid(x,K,Q);
    return x;
}
bool good_name(const std::string& v){
    return !v.empty()&&v.size()<=64&&std::all_of(v.begin(),v.end(),[](unsigned char a){
        return std::isalnum(a)||a=='_'||a=='-';
    });
}
void trace_stats(const std::string& name,const std::string& status,const Budget& b,const Counts& p){
    std::cerr<<"Q20_U "<<name<<" status="<<status<<" setup="<<b.ticks[Setup]
             <<" mix="<<b.ticks[Mix]<<" draw="<<b.ticks[Draw]
             <<" queries="<<p.query<<" candidates="<<p.candidates<<" tri="<<p.tri
             <<" bound_values="<<p.bound_value<<" cap_reject="<<p.cap_reject
             <<" pair_cache="<<p.pair_cache<<" tri_cache="<<p.tri_cache<<'\n';
}
void report(const std::string& name,const std::string& status,const Finished& x){
    const auto& m=x.m;
    std::cout<<"BEGIN "<<name<<' '<<status<<' '<<x.H<<' '<<x.V<<' '<<x.O<<' '
             <<39+x.O<<' '<<x.loads.size()<<' '<<x.trace.size()<<' '<<x.ending_units
             <<' '<<x.conservative_O<<' '<<m.pad<<'\n'<<x.bytes<<"END "<<name<<'\n';
    for(const auto& a:x.loads)std::cout<<"LOAD "<<name<<' '<<a.offset<<' '<<a.tag<<' '<<a.color<<' '<<a.slot<<'\n';
    for(int i=0;i<int(x.trace.size());++i){
        const auto& t=x.trace[i];
        std::cout<<"CUP "<<name<<' '<<i<<' '<<t.begin<<' '<<t.attach<<' '<<t.serve<<' '
                 <<t.recipe.n<<' '<<t.draws.size()<<' '<<t.retired.size()<<' '<<t.left.size();
        for(int j=0;j<t.recipe.n;++j)std::cout<<' '<<t.recipe.k[j]<<' '<<t.recipe.w[j];
        for(const auto& d:t.draws)std::cout<<' '<<d.tag<<' '<<d.color<<' '<<d.slot<<' '<<d.units;
        for(int k:t.retired)std::cout<<' '<<k;
        for(const auto& k:t.left)std::cout<<' '<<k.color<<' '<<k.tag<<' '<<k.slot<<' '<<k.units;
        std::cout<<'\n';
    }
    std::cout<<"MOTION "<<name<<' '<<m.mixed<<' '<<m.direct<<' '<<m.w<<' '<<m.retired<<' '
             <<m.first<<' '<<m.reload<<' '<<m.peak<<' '<<m.max_wrap<<' '
             <<m.left<<' '<<m.split<<' '<<m.release<<' '<<m.reset<<' '<<m.visits<<' '
             <<m.mixed_pours<<' '<<m.half_made<<' '<<m.half_used<<'\n';
}

int streams(){
    std::string tag;
    int C=0;
    need(bool(std::cin>>tag>>C)&&1<=C&&C<=256,"artificial header");
    need(tag=="Q20_WRAP_TAPE_V1"||tag=="Q20_WRAP_STUDY_V1","artificial stream tag");
    std::set<std::string> used;
    for(int z=0;z<C;++z){
        std::string name;int K=0,H=0,T=0;
        need(bool(std::cin>>name>>K>>H>>T)&&good_name(name)&&used.insert(name).second&&
             1<=K&&K<=20&&1<=H&&H<=1000&&2*H<=T&&T<=64000,"artificial case header");
        if(tag=="Q20_WRAP_TAPE_V1"){
            int slots=0,pad=0;
            need(bool(std::cin>>slots>>pad)&&1<=slots&&slots<=MaxLanes&&0<=pad&&pad<=T+1,
                 "synthetic slots/padding");
            std::vector<Recipe> tape;
            for(int i=0;i<H;++i)tape.push_back(read_recipe(K));
            Budget b;
            try {
                const auto x=render(tape,K,T,slots,b,pad);
                report(name,"fixed",x);
                trace_stats(name,"fixed",b,Counts{});
            }catch(const Unavailable& e){
                std::cout<<"REJECT "<<name<<' '<<e.reason<<'\n';
                trace_stats(name,e.reason,b,Counts{});
            }
        }else{
            int grid=0,pad=0,oldmode=0;
            need(bool(std::cin>>grid>>pad>>oldmode)&&(grid==10||grid==20)&&
                 0<=pad&&pad<=T+1&&(oldmode==0||oldmode==1),"artificial study header");
            std::vector<V> colors(K),y(H);
            for(auto& v:colors)v=read_v();
            for(auto& v:y)v=read_v();
            std::vector<Recipe> seed;
            if(oldmode)for(int i=0;i<H;++i)seed.push_back(read_recipe(K));
            else seed=direct_tape(colors,y);
            Budget safe;
            const Finished old=render(seed,K,T,MaxLanes,safe,0);
            const auto out=study(colors,y,T,grid,pad);
            report(name,out.status,chosen(out,old));
            trace_stats(name,out.status,out.b,out.s);
        }
    }
    std::string trailing;
    need(!(std::cin>>trailing),"trailing tokens");
    return 0;
}
// Insert inside q20pool after read_recipe/good_name. Artificial-only.
using U128=__uint128_t;
using Quad=std::array<int,4>;
struct FourCounts {
    U64 quads=0,abands=0,a_reject=0,as=0,b_reject=0,lines=0,points=0;
};
V cross4(V a,V b){
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
I128 len4(V a){return I128(a.x)*a.x+I128(a.y)*a.y+I128(a.z)*a.z;}
Interval proj4(V w,V v,V u,int lo,int hi,I64 cut,Counts& c,Budget& b){
    const I64 uu=dot(u,u),vv=dot(v,v),wv=dot(w,v),ww=dot(w,w);
    const I64 vu=dot(v,u),wu=dot(w,u);
    if(!uu)return interval(vv,wv,ww,lo,hi,cut,c,b);
    return interval(I128(vv)*uu-I128(vu)*vu,I128(wv)*uu-I128(vu)*wu,
                    I128(ww)*uu-I128(wu)*wu,lo,hi,I128(cut)*uu,c,b);
}

std::vector<Quad> full4(int K){
    std::vector<Quad> qv;
    for(int a=0;a<K;++a)for(int b=a+1;b<K;++b)
        for(int c=b+1;c<K;++c)for(int d=c+1;d<K;++d)qv.push_back({a,b,c,d});
    return qv;
}
std::vector<Quad> local4(const std::vector<V>& p,V y,const Recipe& seed){
    const int K=int(p.size());
    if(K<4)return {};
    std::vector<int> ids(K);
    std::iota(ids.begin(),ids.end(),0);
    std::sort(ids.begin(),ids.end(),[&](int i,int j){
        return std::pair{dot(p[i]-y,p[i]-y),i}<std::pair{dot(p[j]-y,p[j]-y),j};
    });
    std::array<int,3> anchor={-1,-1,-1};
    int n=seed.n;
    need(1<=n&&n<=3,"old recipe arity");
    std::copy_n(seed.k.begin(),n,anchor.begin());
    for(int i:ids){
        if(n==3)break;
        if(std::find(anchor.begin(),anchor.end(),i)==anchor.end())anchor[n++]=i;
    }
    std::vector<Quad> out;
    for(int i=0;i<K;++i)if(std::find(anchor.begin(),anchor.end(),i)==anchor.end()){
        Quad z={anchor[0],anchor[1],anchor[2],i};
        std::sort(z.begin(),z.end());out.push_back(z);
    }
    const int m=std::min(K,6);
    for(int a=0;a<m;++a)for(int b=a+1;b<m;++b)
        for(int c=b+1;c<m;++c)for(int d=c+1;d<m;++d){
            Quad z={ids[a],ids[b],ids[c],ids[d]};
            std::sort(z.begin(),z.end());out.push_back(z);
        }
    std::sort(out.begin(),out.end());
    out.erase(std::unique(out.begin(),out.end()),out.end());
    need(out.size()<=32,"fixed local catalogue");
    return out;
}

Pick nearest4(const std::vector<V>& p,V y,Pick best,const std::vector<Quad>& supports,
              Budget& lim,Counts& work,FourCounts& c){
    // Equal-distance four never replaces the complete three-colour reference.
    // Inside the strict-improvement four class use the old index/weight tie key.
    if(!best.d)return best;
    for(const auto& ids:supports){
        ++c.quads;lim.work(Mix);
        const auto [i,j,k,l]=ids;
        const V base=(p[l]-y)*Q,A=p[i]-p[l],B=p[j]-p[l],C=p[k]-p[l];
        const V normal=cross4(B,C);
        const I128 norm=len4(normal);
        Interval ar;
        if(norm){
            const I128 u=dot(normal,A),w=dot(normal,base);
            ar=interval(u*u,u*w,w*w,1,Q-3,I128(best.d)*norm,work,lim);
        }else{
            const V span=dot(B,B)?B:C;
            ar=proj4(base,A,span,1,Q-3,best.d,work,lim);
        }
        ++c.abands;
        if(ar.lo>ar.hi){++c.a_reject;continue;}
        const auto cc=dot(C,C);
        for(int a=ar.lo;a<=ar.hi;++a){
            const V wa=base+A*a;
            ++c.as;
            const auto br=proj4(wa,B,C,1,Q-a-2,best.d,work,lim);
            if(br.lo>br.hi){++c.b_reject;continue;}
            for(int b=br.lo;b<=br.hi;++b){
                ++c.lines;lim.work(Mix);
                const V wab=wa+B*b;
                const auto nearest=line(wab,C,cc,1,Q-a-b-1);
                const auto try_c=[&](int z){
                    ++c.points;lim.work(Mix);
                    const V t=wab+C*z;
                    const auto square=dot(t,t);
                    const Recipe cand={4,ids,{a,b,z,Q-a-b-z}};
                    if(square<best.d||(square==best.d&&best.rec.n==4&&before(cand,best.rec))){
                        best={square,cand};
                    }
                };
                if(nearest.n)try_c(nearest.a);
                if(nearest.n==2)try_c(nearest.b);
            }
        }
    }
    valid(best.rec,int(p.size()),Q);
    return best;
}

} // namespace q20pool

namespace q20fourfixed {
using namespace q20pool;

struct Foot {
    int H=0,V=0,M=0,F=0,B=0,E=0,peak=0,pending=0,reuse=0;
    int left=0,split=0,release=0,low=0,high=0;
};

Foot full_foot(const std::vector<Recipe>& tape,int K,TimeGate* watch=nullptr){
    Foot f;
    f.H=int(tape.size());
    std::array<int,MaxLanes> volume={};
    std::array<int,20> active={},poured={},supplied={};
    std::bitset<MaxLanes> used;
    active.fill(-1);int poll_at=0;
    for(const auto& rec:tape){
        if(watch&&!(poll_at++&15))watch->poll();
        valid(rec,K,Q);
        for(int i=0;i<rec.n;++i)supplied[rec.k[i]]+=rec.w[i];
        if(rec.n==1){++f.V;++poured[rec.k[0]];continue;}
        ++f.M;f.F+=(rec.n==4);
        std::array<int,8> slot={},pigment={},amount={};
        int n=0;
        const auto store_draw=[&](int c,int j,int u){
            need(0<=n&&n<8&&0<u&&u<=volume[j],"dry dose capacity");
            pigment[n]=c;slot[n]=j;amount[n++]=u;
        };
        for(int i=0;i<rec.n;++i){
            const int c=rec.k[i];
            int u=rec.w[i],old=active[c];
            if(old>=0){
                need(0<volume[old]&&volume[old]<Q,"dry old lot");
                if(u<=volume[old]){store_draw(c,old,u);continue;}
                store_draw(c,old,volume[old]);u-=volume[old];++f.B;
            }
            int j=0;
            while(j<MaxLanes&&volume[j])++j;
            need(j<MaxLanes,"dry no spare slot");
            f.reuse+=used.test(j);
            used.set(j);volume[j]=Q;active[c]=j;
            ++f.V;++poured[c];
            store_draw(c,j,u);
        }
        const int peak=int(std::count_if(volume.begin(),volume.end(),[](int x){return x>0;}));
        need(peak<=K+rec.n,"dry peak legality");
        f.peak=std::max(f.peak,peak);
        int pending=0;
        for(int d=0;d<n;++d){
            const int j=slot[d],c=pigment[d],u=amount[d],r=volume[j];
            int coarse=r/2;
            if(u%2){
                ++pending;
                if(r%2)++f.release;
                else {f.split+=4+(coarse>1);--coarse;}
            }
            const int part=u/2;
            need(0<u&&u<=r&&part<=coarse,"dry component amount");
            if(part){++pending;f.left+=1+(part<coarse);}
            volume[j]-=u;
            if(!volume[j]){
                ++f.E;
                if(active[c]==j)active[c]=-1;
            }
        }
        need(pending<=14,"dry pending upper");
        f.pending=std::max(f.pending,pending);
    }
    for(int c=0;c<K;++c){
        const int remain=active[c]>=0?volume[active[c]]:0;
        need(Q*poured[c]==supplied[c]+remain&&0<=remain&&remain<Q,"dry per-color supply");
    }
    f.low=f.H+f.V+f.left+f.split+f.release;
    f.high=f.low+3*f.reuse;
    need(f.H<=f.V&&f.V-f.H<K&&f.B<=f.E&&f.E<=f.M&&f.reuse<=f.E,"dry whole tape");
    return f;
}

int pending_high(const Finished& f){
    int z=0;
    for(const auto& t:f.trace)if(t.attach>=0)z=std::max(z,t.serve-t.attach);
    return z;
}
void check_exact(const Foot& f,const Finished& x,int T){
    const auto& m=x.m;
    need(x.H==f.H&&x.V==f.V&&m.mixed==f.M&&m.four==f.F&&m.w==f.B&&m.retired==f.E&&
         m.peak==f.peak&&m.reload==f.reuse&&m.left==f.left&&m.split==f.split&&m.release==f.release&&
         pending_high(x)==f.pending&&m.reset>=0&&x.O==f.low+m.reset&&
         x.O<=f.high&&x.O<=T&&x.O<=x.conservative_O&&m.pad==0,"dry prediction vs exact walls");
}
I64 squared_four(const std::vector<V>& p,V y,const Recipe& r){
    V z=y*(-Q);
    for(int i=0;i<r.n;++i)z=z+p[r.k[i]]*r.w[i];
    return dot(z,z);
}
constexpr I64 RootScale=1000000000000LL;
struct Roots {I128 low=0,hi=0;};
Roots roots_of(I64 squared){
    const U128 test=U128(squared)*RootScale*RootScale;
    U64 lo=0,hi=U64(1)<<63;
    need(U128(hi)*hi>test,"sqrt domain");
    while(hi-lo>1){
        const U64 m=lo+(hi-lo)/2;
        if(U128(m)*m<=test)lo=m;else hi=m;
    }
    return {I128(lo),I128(lo)+(U128(lo)*lo!=test)};
}
std::pair<I64,I64> full_cost(Roots r,int H,int V0,int D){
    constexpr I64 d=200*RootScale;
    const I64 mat=1+I64(D)*(V0-H);
    return {mat+I64((r.low+d/2)/d),mat+I64((r.hi+d/2-(r.low!=r.hi))/d)};
}
U64 fnv_board(const std::string& s) {
    U64 f=14695981039346656037ULL;
    for(unsigned char ch:s){f^=ch;f*=1099511628211ULL;}
    return f;
}

} // namespace q20fourfixed

// A conservative enclosure of the official floating-point replay operations.
// May refuse when a denominator or half-integer cannot be certified.
namespace q20cert {
using namespace q20pool;
struct R {double l=0,h=0;};
using RGB=std::array<R,3>;
struct Proof {I64 lo=-1,hi=-1;int O=0,V=0;};
inline bool zero(R x){return x.l==0&&x.h==0;}
inline R pt(double x){return {x,x};}
inline R outer(double a,double b){
    need(std::isfinite(a)&&std::isfinite(b)&&a<=b,"score interval finite");
    using L=std::numeric_limits<double>;
    return {std::nextafter(a,-L::infinity()),std::nextafter(b,L::infinity())};
}
inline R plus(R a,R b){
    if(zero(a))return b;
    if(zero(b))return a;
    return outer(a.l+b.l,a.h+b.h);
}
inline R minus(R a,R b){
    if(zero(b))return a;
    if(a.l==a.h&&b.l==b.h&&a.l==b.l)return {};
    return outer(a.l-b.h,a.h-b.l);
}
inline R mul(R a,R b){
    if(zero(a)||zero(b))return {};
    if(a.l==1&&a.h==1)return b;
    if(b.l==1&&b.h==1)return a;
    const std::array<double,4> x={a.l*b.l,a.l*b.h,a.h*b.l,a.h*b.h};
    return outer(*std::min_element(x.begin(),x.end()),*std::max_element(x.begin(),x.end()));
}
inline R div(R a,R b){
    need(b.l>0,"score division not certified");
    if(zero(a))return {};
    if(b.l==1&&b.h==1)return a;
    const std::array<double,4> x={a.l/b.l,a.l/b.h,a.h/b.l,a.h/b.h};
    return outer(*std::min_element(x.begin(),x.end()),*std::max_element(x.begin(),x.end()));
}
inline R unite(R a,R b){return {std::min(a.l,b.l),std::max(a.h,b.h)};}
inline R floor_zero(R a){return {std::max(0.,a.l),std::max(0.,a.h)};}
inline R sq(R a){
    if(zero(a))return {};
    const double l=a.l<=0&&a.h>=0?0:std::min(a.l*a.l,a.h*a.h);
    return floor_zero(outer(l,std::max(a.l*a.l,a.h*a.h)));
}
inline R sqrt_r(R a){
    if(zero(a))return {};
    a=floor_zero(a);
    return floor_zero(outer(std::sqrt(a.l),std::sqrt(a.h)));
}
inline R pigment(I64 x){
    need(0<=x&&x<=100000,"official pigment domain");
    return x==0?pt(0):x==100000?pt(1):outer(double(x)/100000.,double(x)/100000.);
}
inline RGB color(V x){return {pigment(x.x),pigment(x.y),pigment(x.z)};}
inline RGB blend(R a,const RGB& x,R b,const RGB& y){
    const auto v=plus(a,b);
    if(v.h<=0)return {};
    need(v.l>0,"score tiny-volume mix undecided");
    RGB z;
    for(int k=0;k<3;++k)z[k]=div(plus(mul(a,x[k]),mul(b,y[k])),v);
    return z;
}
struct Well {int cap=0;R vol;RGB raw={};};
class Board {
    static constexpr int NN=N*N;
    std::array<Well,NN> pool={};
    std::array<int,NN> tag={};
    std::array<std::array<int,4>,NN> to={},edge0={};
    std::bitset<Edges> open;
    TimeGate& watch;

    std::vector<int> group(int cell){
        std::vector<int> fifo={cell};
        std::bitset<NN> seen;seen.set(cell);
        for(std::size_t i=0;i<fifo.size();++i){
            if(i&&!(i&63))watch.poll();
            const int u=fifo[i];
            for(int j=0;j<4;++j){
                const int v=to[u][j];
                if(v>=0&&open.test(edge0[u][j])&&!seen.test(v)){
                    seen.set(v);fifo.push_back(v);
                }
            }
        }
        return fifo;
    }
    static int pos(int i,int j){
        need(0<=i&&i<N&&0<=j&&j<N,"score cell bounds");
        return i*N+j;
    }
    static int input(std::istream& in){int x=0;need(bool(in>>x),"score malformed board");return x;}

  public:
    Board(std::istream& in,TimeGate& w):watch(w){
        for(int i=0;i<N;++i)for(int j=0;j<N-1;++j){
            const int v=input(in);need(v==0||v==1,"score wall bit");
            if(!v)open.set(edge_index(make_edge(pos(i,j),pos(i,j+1))));
        }
        for(int i=0;i<N-1;++i)for(int j=0;j<N;++j){
            const int v=input(in);need(v==0||v==1,"score wall bit");
            if(!v)open.set(edge_index(make_edge(pos(i,j),pos(i+1,j))));
        }
        tag.fill(-1);
        for(int u=0;u<NN;++u){
            const int i=u/N,j=u%N;
            to[u]={i?u-N:-1,i+1<N?u+N:-1,j?u-1:-1,j+1<N?u+1:-1};
            for(int k=0;k<4;++k)if(to[u][k]>=0)edge0[u][k]=edge_index(make_edge(u,to[u][k]));
        }
        for(int u=0;u<NN;++u)if(tag[u]<0){
            const auto z=group(u);
            pool[u].cap=int(z.size());
            for(int x:z)tag[x]=u;
        }
    }
    void toggle(int u,int v){
        const int w=edge_index(make_edge(u,v));
        const int a=tag[u],b=tag[v];
        if(!open.test(w)){
            open.set(w);
            if(a==b)return;
            auto& x=pool[a];auto& y=pool[b];
            x.raw=blend(x.vol,x.raw,y.vol,y.raw);
            x.vol=plus(x.vol,y.vol);x.cap+=y.cap;
            y={};
            for(int& i:tag)if(i==b)i=a;
            return;
        }
        need(a==b,"open edge must share component");
        open.reset(w);
        const auto z=group(u);
        auto& x=pool[a];
        if(int(z.size())==x.cap)return;
        int fresh=0;
        while(fresh<NN&&pool[fresh].cap)++fresh;
        need(fresh<NN&&!z.empty()&&int(z.size())<x.cap,"score split allocation");
        auto& y=pool[fresh];
        y=x;y.cap=int(z.size());x.cap-=y.cap;
        for(int j:z)tag[j]=fresh;
        const auto vtotal=pt(x.cap+y.cap);
        x.vol=div(mul(x.vol,pt(x.cap)),vtotal);
        y.vol=div(mul(y.vol,pt(y.cap)),vtotal);
    }

    Proof score(std::istream& in,const std::vector<V>& own,const std::vector<V>& target,int T,int D){
        Proof proof;R total;
        std::vector<RGB> tubes,goals;
        for(V v:own)tubes.push_back(color(v));
        for(V v:target)goals.push_back(color(v));
        int op,served=0;
        while(in>>op){
            if(!(proof.O&15))watch.poll();
            const int i=input(in),j=input(in);
            const int u=pos(i,j);
            auto& w=pool[tag[u]];
            need(++proof.O<=T,"score O legality");
            if(op==1){
                const int k=input(in);need(0<=k&&k<int(tubes.size()),"score tube index");
                ++proof.V;
                const auto cap=pt(w.cap),room=minus(cap,w.vol);
                const auto gain=room.h<=1?room:room.l>1?pt(1):R{room.l,1};
                w.raw=blend(w.vol,w.raw,gain,tubes[k]);
                w.vol=room.h<=1?cap:room.l>1?plus(w.vol,pt(1)):unite(cap,plus(w.vol,pt(1)));
            }else if(op==2||op==3){
                if(op==2){
                    need(served<int(goals.size())&&w.vol.l>=1.-1e-6,"score serve volume or count");
                    R e;
                    for(int k=0;k<3;++k)e=plus(e,sq(minus(w.raw[k],goals[served][k])));
                    total=plus(total,sqrt_r(e));
                    ++served;
                }
                w.vol=floor_zero(minus(w.vol,pt(1)));
                // The referee keeps density/colour unchanged when drawing/discarding.
            }else if(op==4){
                const int x=input(in),y=input(in);
                toggle(u,pos(x,y));
            }else need(false,"score opcode");
        }
        need(in.eof()&&served==int(target.size())&&proof.V>=served,"score completed exact H");
        const auto scaled=floor_zero(mul(total,pt(10000)));
        need(0<=scaled.l&&scaled.h<1e15,"score rounding interval range");
        const I64 mat=1+I64(D)*(proof.V-served);
        proof.lo=mat+std::llround(scaled.l);
        proof.hi=mat+std::llround(scaled.h);
        watch.poll();
        return proof;
    }
};

inline Proof certify(const std::string& raw,const std::vector<V>& p,const std::vector<V>& y,
                     int T,int D,TimeGate& gate){
    std::istringstream in(raw);
    Board b(in,gate);
    return b.score(in,p,y,T,D);
}
} // namespace q20cert

// AHC048 fixed exact Q20 <=3-colour recipe search; synthetic study adapter.
namespace q20morton {
using q20pool::V;
using q20pool::Recipe;
using q20pool::Pick;
using q20pool::I64;
using q20pool::U64;
using q20pool::need;
using Index=ahc::MortonNearest3D<5,32,ahc::Morton3DChecked64>;
using Status=ahc::Morton3DStatus;
using Phase=ahc::Morton3DPhase;
using Word=std::uint32_t;
constexpr int Q=20;
constexpr std::size_t max_points=198570;
constexpr std::size_t count(int K) noexcept {
    return std::size_t(K)+std::size_t(K*(K-1)/2)*19+
           std::size_t(K*(K-1)*(K-2)/6)*171;
}
static_assert(count(1)==1 && count(2)==21 && count(3)==231 && count(20)==max_points);

Word pack(const Recipe& r) noexcept {  // Canonical, validated active fields only.
    Word x=Word(r.n)<<30;
    for (int j=0;j<r.n;++j) {
        x|=Word(r.k[j])<<(5*j);
        x|=Word(r.w[j])<<(15+5*j);
    }
    return x;
}
Recipe unpack(Word x) noexcept {
    Recipe r;
    r.n=int(x>>30);
    for (int j=0;j<r.n;++j) {
        r.k[j]=int((x>>(5*j))&31U);
        r.w[j]=int((x>>(15+5*j))&31U);
    }
    return r;  // Inactive fields retain the old Recipe default -1.
}
bool fits(V a) noexcept {
    return 0<=a.x&&a.x<=100000&&0<=a.y&&a.y<=100000&&0<=a.z&&a.z<=100000;
}
bool equal(V a,V b) noexcept {return a.x==b.x&&a.y==b.y&&a.z==b.z;}
Index::Point as_point(V x) noexcept {
    return {std::int32_t(x.x),std::int32_t(x.y),std::int32_t(x.z)};
}
bool same(const Pick& a,const Pick& b) noexcept {return a.d==b.d && pack(a.rec)==pack(b.rec);}

enum class Edge { none, enumerate, index_start, index_scatter, index_publish,
                  query_node, query_done, draw, publish };
struct Stop {
    Edge edge=Edge::none;
    U64 after=0;
    int at=-1;  // Query or cup number; -1 for any.
    bool tripped=false;
    bool here(Edge e,U64 work,int index=-1) noexcept {
        if (e==Edge::none||edge!=e||work<after||(at>=0&&at!=index)) return false;
        tripped=true;
        return true;
    }
};
struct Work {
    U64 generated=0,build_units=0,query_units=0,started=0,complete=0;
};
struct OrderedHit {
    Pick pick;
    Index::Point p;
    Word rank, ordinal;
};
struct Answer {
    Status status;
    std::optional<OrderedHit> hit;
};

// Leave coordinate duplicates in the input. In an is_point subtree/tile the
// existing index chooses min (rank,ordinal) among these exact duplicates.
// If duplicate entries are visited separately, the same key is still used.
class Exact3 {
    Index bank_;
    std::vector<Word> by_rank_;
  public:
    std::size_t size() const noexcept {return by_rank_.size();}
    int color_count=0;

    template<class Poll>
    Status rebuild(const std::vector<V>& p,Work& work,Poll& stop,
                   bool reverse_scatter=false,bool verify_rank=false) {
        const int K=int(p.size());
        need(1<=K&&K<=20,"Q20 Morton colour count");
        if (!std::all_of(p.begin(),p.end(),fits)) return Status::coordinate_out_of_range;
        if (stop.here(Edge::enumerate,0)) return Status::stopped;
        try {
            std::array<std::array<V,Q+1>,20> w{};
            for (int k=0;k<K;++k) for (int a=1;a<=Q;++a) w[k][a]=p[k]*a;
            std::vector<Index::Entry> entries;
            std::vector<Word> payload;
            entries.reserve(count(K));
            payload.reserve(count(K));
            // Colours are enumerated in lexicographical prefix order, then
            // each fixed colour sequence's positive weights lexicographically.
            const auto emit=[&](const Recipe& r,V x) {
                const Word rank=Word(payload.size()),code=pack(r);
                if (verify_rank) {
                    q20pool::valid(r,K,Q);
                    need(pack(unpack(code))==code,"Q20 recipe token");
                    if (rank) need(q20pool::before(unpack(payload.back()),r),"Q20 canonical rank");
                }
                payload.push_back(code);
                entries.push_back({as_point(x),rank});
                ++work.generated;
                return ((rank+1)&255U)==0 && stop.here(Edge::enumerate,rank+1);
            };
            for (int i=0;i<K;++i) {
                if (emit(q20pool::pure(i,Q),w[i][Q])) return Status::stopped;
                for (int j=i+1;j<K;++j) {
                    for (int a=1;a<Q;++a)
                        if (emit({2,{i,j,-1,-1},{a,Q-a,-1,-1}},w[i][a]+w[j][Q-a]))
                            return Status::stopped;
                    for (int k=j+1;k<K;++k) for (int a=1;a<Q-1;++a)
                        for (int b=1;b<Q-a;++b)
                            if (emit({3,{i,j,k,-1},{a,b,Q-a-b,-1}},w[i][a]+w[j][b]+w[k][Q-a-b]))
                                return Status::stopped;
                }
            }
            need(payload.size()==count(K),"Q20 bank count");
            if (stop.here(Edge::enumerate,payload.size())) return Status::stopped;
            // Reverse is test-only: storage ordinal must not be used as rank.
            if (reverse_scatter) std::reverse(entries.begin(),entries.end());
            U64 units=0;
            Index next;
            const Status s=next.rebuild(entries,{},[&](ahc::Morton3DProgress v) noexcept {
                units=v.work;
                Edge e=Edge::none;
                if (v.phase==Phase::build_start) e=Edge::index_start;
                if (v.phase==Phase::scatter) e=Edge::index_scatter;
                if (v.phase==Phase::publish) e=Edge::index_publish;
                return stop.here(e,v.work);
            });
            work.build_units+=units;
            if (s!=Status::ok) return s;
            bank_=std::move(next);
            by_rank_.swap(payload);  // No-throw commit; payload and index in sync.
            color_count=K;
            return Status::ok;
        } catch (const std::bad_alloc&) {
            return Status::allocation_failure;
        }
    }

    template<class Poll>
    Answer one(V y,Work& work,Poll& stop,int number) const {
        if (!fits(y)) return {Status::coordinate_out_of_range,std::nullopt};
        U64 units=0;
        ++work.started;
        const auto hit=bank_.nearest(as_point(y*Q),[&](ahc::Morton3DProgress v) noexcept {
            units=v.work;
            Edge e=Edge::none;
            if (v.phase==Phase::query_node) e=Edge::query_node;
            if (v.phase==Phase::query_done) e=Edge::query_done;
            return stop.here(e,v.work,number);
        });
        work.query_units+=units;
        if (hit.status!=Status::ok) return {hit.status,std::nullopt};
        need(bool(hit.hit),"Q20 absent hit");
        const auto& h=*hit.hit;
        need(h.rank<by_rank_.size() && h.d2<=12000000000000ULL,"Q20 hit domain");
        ++work.complete;
        return {Status::ok,OrderedHit{{I64(h.d2),unpack(by_rank_[h.rank])},h.p,h.rank,h.ordinal}};
    }
};

// Diagnostic identity only. Not used by either arm of the Morton comparison.
std::optional<Pick> pure0_identity(const std::vector<V>& p,V y) {
    need(!p.empty()&&fits(y)&&std::all_of(p.begin(),p.end(),fits),"Q20 identity domain");
    const V a=p[0];
    if (!equal(a,y)&&!std::all_of(p.begin(),p.end(),[&](V c){return equal(a,c);}))
        return std::nullopt;
    const V d=(a-y)*Q;
    return Pick{q20pool::dot(d,d),q20pool::pure(0,Q)};
}
}  // namespace q20morton


// Opt-in same-clock Q20 branch, separate from the protected 105 source.
namespace q20live {
using namespace q20pool;
using q20fourfixed::Foot;
using q20fourfixed::Roots;
using q20fourfixed::check_exact;
using q20fourfixed::fnv_board;
using q20fourfixed::full_cost;
using q20fourfixed::full_foot;
using q20fourfixed::roots_of;
using q20fourfixed::pending_high;
constexpr bool eligible(int n,int k,int h,int t){return n==20&&h==1000&&15<=k&&k<=20&&t>=24000;}
constexpr int OldEnd=1870,QSlice=480,QEnd=2350,Whole=2400;
static_assert(OldEnd+QSlice==QEnd&&QEnd+50==Whole);
static_assert(!eligible(20,14,1000,24000)&&eligible(20,15,1000,24000)&&
              eligible(20,20,1000,24000)&&!eligible(20,20,1000,23999)&&!eligible(20,21,1000,24000)&&
              !eligible(19,15,1000,24000)&&!eligible(20,15,999,24000));
constexpr bool strict(int arm,bool complete,I64 new_hi,I64 old_lo) {
    return arm==2&&complete&&new_hi<old_lo;
}
static_assert(!strict(1,true,1,2)&&!strict(2,false,1,2)&&!strict(2,true,2,2)&&strict(2,true,1,2));
inline I64 micros(QClock::time_point a,QClock::time_point b){
    return std::chrono::duration_cast<std::chrono::microseconds>(b-a).count();
}
struct OldTiming {
    I64 input=-1,dose=-1,initial=-1,palette=-1,refit=-1,terminal=-1,tail=-1,buffer=-1;
};
struct Decision {
    std::string reason="not-started",matrix_error;
    std::optional<Finished> result;
    q20cert::Proof before,after;
    I64 best_math=-1,q3_math=-1;
    int nearest3=0,nearest4=0,positive=0,proposed=0,prefix=0,rounds=0,cap_reject=0;
    int max_O=0,peak=0,pending=0,old_ready=0,base_O=-1;
    q20morton::Work morton;
    U64 three_trace=0x74c6f4a4ab38e7eaULL;
    std::array<U64,1001> three_prefix={};
    Budget::CapEvidence last_cap;
    FourCounts scan;
    U64 nodes3=0,work_mix=0,work_draw=0,polys=0,old_hash=0,new_hash=0;
    bool full=false,promotion=false,selected=false;
};
inline Finished exact_finish(const std::vector<Recipe>& tape,int K,int T,
                             TimeGate& watch,const Foot& f,Budget& b){
    watch.enter(QPhase::Render);
    b.gate=&watch;
    auto z=render(tape,K,T,MaxLanes,b,0);
    check_exact(f,z,T);
    watch.poll();
    return z;
}

struct MatrixPoll {
    TimeGate& clock;
    bool here(q20morton::Edge,U64,int=-1) noexcept {return clock.due();}
};
template<bool UseMorton=false,bool Guard=true>
Decision compute(int arm,const std::vector<V>& p,const std::vector<V>& y,int T,int D,
                 const std::string& old,I64 expected,int warm,TimeGate& watch){
    Decision a; a.old_hash=fnv_board(old);a.old_ready=warm;
    const int K=int(p.size()),H=int(y.size());
    Budget work;work.gate=&watch;
    Counts c3,c4;
    const auto capture_draw=[&](const std::vector<Recipe>& x,const Foot& f,Budget& b){
        try{
            auto z=exact_finish(x,K,T,watch,f,b);a.work_draw+=b.ticks[Draw];return z;
        }catch(...){a.work_draw+=b.ticks[Draw];throw;}
    };
    try{
        if constexpr(Guard)if(warm<18){a.reason="old-warm-incomplete";return a;}
        watch.enter(QPhase::Setup);
        MatrixPoll bridge{watch};
        const auto three=[&](){
            if constexpr(UseMorton){
                q20morton::Exact3 b;
                const auto state=b.rebuild(p,a.morton,bridge);
                if(state==q20morton::Status::stopped)throw StopClock{watch.phase};
                if(state==q20morton::Status::allocation_failure)throw std::bad_alloc{};
                need(state==q20morton::Status::ok,"Morton Q20 build domain");
                return b;
            }else return Search(p,Q,work,c3);
        }();
        std::vector<Recipe> tape;
        tape.reserve(y.size());
        std::vector<I64> d3(y.size());
        std::vector<Roots> sqrt3(y.size());
        std::array<int,20> caps={};caps.fill(Q);
        Roots cost0;
        watch.enter(QPhase::Three);
        for(int j=0;j<H;++j){
            if((j&7)==0)watch.poll();
            const auto z=[&](){
                if constexpr(UseMorton){
                    const auto a3=three.one(y[j],a.morton,bridge,j);
                    if(a3.status==q20morton::Status::stopped)throw StopClock{watch.phase};
                    need(a3.status==q20morton::Status::ok&&bool(a3.hit),"Morton Q20 exact query");
                    return a3.hit->pick;
                }else return three.one(y[j],caps,work,c3);
            }();
            tape.push_back(z.rec);d3[j]=z.d;sqrt3[j]=roots_of(z.d);
            cost0.low+=sqrt3[j].low;cost0.hi+=sqrt3[j].hi;
            trace_add(a.three_trace,U64(z.d));
            trace_add(a.three_trace,q20morton::pack(z.rec));
            a.three_prefix[++a.nearest3]=a.three_trace;
        }
        a.nodes3=c3.candidates;
        watch.enter(QPhase::Accounts);
        const auto b0=full_foot(tape,K,&watch);
        Budget buf;
        std::optional<Finished> base_q20;
        try{base_q20=capture_draw(tape,b0,buf);}
        catch(const Unavailable&){a.last_cap=buf.cap;throw;}
        a.base_O=a.max_O=base_q20->O;
        const auto c0=full_cost(cost0,H,b0.V,D);
        need(c0.first==c0.second,"q20 base rounding ambiguous");
        a.q3_math=a.best_math=c0.first;
        std::optional<Finished> best;
        best=std::move(base_q20);

        // All positive old-error cups: same order/catalogue/tie as frozen wide.
        std::vector<int> order(H);
        std::iota(order.begin(),order.end(),0);
        std::sort(order.begin(),order.end(),[&](int i,int j){return std::pair{-d3[i],i}<std::pair{-d3[j],j};});
        while(!order.empty()&&d3[order.back()]==0)order.pop_back();
        a.positive=int(order.size());
        std::vector<Pick> after;after.reserve(order.size());
        watch.enter(QPhase::Four);
        for(int i:order){
            watch.poll();
            const auto cat=local4(p,y[i],tape[i]);
            const auto z=nearest4(p,y[i],{d3[i],tape[i]},cat,work,c4,a.scan);
            need(z.d<=d3[i]&&(z.d==d3[i]||z.rec.n==4),"exact four association");
            after.push_back(z);
            ++a.nearest4;a.proposed+=(z.d<d3[i]);
        }
        std::vector<int> ladder;
        for(int j=1;j<int(order.size());j*=2)ladder.push_back(j);
        if(!order.empty())ladder.push_back(int(order.size()));
        int prev=0,change_n=0,last_change=0;
        for(int j:ladder){
            watch.enter(QPhase::Accounts);
            while(prev<j){
                const int r=order[prev];
                const auto& z=after[prev++];
                if(z.d==d3[r])continue;
                tape[r]=z.rec;const auto q0=roots_of(z.d);
                cost0.low+=q0.low-sqrt3[r].low;cost0.hi+=q0.hi-sqrt3[r].hi;
                ++change_n;
            }
            ++a.rounds;
            if(last_change==change_n)continue;
            last_change=change_n;
            const auto f=full_foot(tape,K,&watch);
            const auto c=full_cost(cost0,H,f.V,D);
            if(f.low>T||c.first!=c.second||c.first>=a.q3_math)continue;
            Budget steps;
            try{
                auto out=capture_draw(tape,f,steps);
                a.max_O=std::max(a.max_O,out.O);
                if(c.first<a.best_math){
                    a.best_math=c.first;a.prefix=j;
                    best.emplace(std::move(out));
                }
            }catch(const Unavailable& e){
                need(e.reason=="operation_cap"&&steps.cap.ops==T&&f.high>T,"inconsistent live cap");
                ++a.cap_reject;a.last_cap=steps.cap;
            }
        }

        // Ready means whole fixed algorithm finished. Candidate selection
        // optionally needs two independent, clocked score-enclosure proofs.
        need(a.nearest4==a.positive&&a.rounds==int(ladder.size()),"wide completion");
        a.full=true;
        need(bool(best)&&best->H==H&&best->O<=T,"only a complete Q20 output");
        a.new_hash=fnv_board(best->bytes);a.peak=best->m.peak;a.pending=pending_high(*best);
        if(a.best_math>=expected){
            a.reason="not-strict";
        }else{
            watch.enter(QPhase::OldCert);
            a.before=q20cert::certify(old,p,y,T,D,watch);
            watch.enter(QPhase::NewCert);
            a.after=q20cert::certify(best->bytes,p,y,T,D,watch);
            need(a.after.V==best->V&&a.after.O==best->O,"score certificate physical counters");
            a.promotion=a.before.lo==a.before.hi&&a.before.lo==expected&&
                        a.after.lo==a.after.hi&&a.after.lo==a.best_math&&a.after.hi<a.before.lo;
            a.reason=a.promotion?"certified":"no-strict-certificate";
        }
        // No operation bytes are written before this final boundary.
        watch.enter(QPhase::Output);
        watch.poll();
        a.selected=strict(arm,a.full&&a.promotion,a.after.hi,a.before.lo);
        a.result=std::move(best); // Keep the same complete buffer in B and C.
    }catch(const StopClock& stop){
        a.reason=std::string("cut-")+phase_name(stop.phase);
        a.selected=false;a.result.reset();
    }catch(const Unavailable& failure){
        a.reason="q20-base-"+failure.reason;
        a.selected=false;a.result.reset();
    }catch(const std::bad_alloc&){
        a.reason="q20-allocation";a.selected=false;a.result.reset();
    }catch(const std::runtime_error& failure){
        a.reason="uncertified";a.selected=false;a.result.reset();
        a.matrix_error=failure.what();
    }
    a.nodes3=c3.candidates;a.work_mix=work.ticks[Mix];a.polys=c4.bound_value;
    return a;
}
inline const std::string& chosen(const Decision& a,const std::string& old){
    if(a.selected&&a.result)return a.result->bytes;
    return old;
}
inline std::string plain(int n,int h){
    std::ostringstream s;
    for(int i=0;i<n;++i)for(int j=0;j+1<n;++j)s<<1<<(j+2==n?'\n':' ');
    for(int i=0;i+1<n;++i)for(int j=0;j<n;++j)s<<1<<(j+1==n?'\n':' ');
    for(int j=0;j<h;++j)s<<"1 0 0 0\n2 0 0\n";
    return s.str();
}
inline void write_fraction(std::ostream& out,const dose48::Plate& p){
    for(const auto& row:p.horiz)for(int j=0;j<int(row.size());++j)
        out<<row[j]<<(j+1==int(row.size())?'\n':' ');
    for(const auto& row:p.vert)for(int j=0;j<int(row.size());++j)
        out<<row[j]<<(j+1==int(row.size())?'\n':' ');
    for(auto [op,r,c,k,d]:p.ops){
        out<<op<<' '<<r<<' '<<c;
        if(op==1)out<<' '<<k;
        if(op==4)out<<' '<<k<<' '<<d;
        out<<'\n';
    }
}
inline V int_color(const std::array<double,3>& x){
    return {std::llround(x[0]*100000.),std::llround(x[1]*100000.),std::llround(x[2]*100000.)};
}
template<class S>
void publish(int arm,const S& s,const std::string& old,I64 score,int warm,const char* family,
             QClock::time_point origin,OldTiming stamps){
    need(arm==1&&eligible(s.n,s.k,s.h,s.t)&&!old.empty(),"artificial v1 capture handoff");
    const auto begin=QClock::now();
    std::cout<<old;
    std::cerr<<"Q20MATRIX_CAPTURE"
             <<" K="<<s.k<<" H="<<s.h<<" T="<<s.t<<" D="<<s.d
             <<" old_score="<<score<<" warm_observed="<<warm<<" old_path="<<family
             <<" old_fnv="<<q20fourfixed::fnv_board(old)
             <<" old_buffer_us="<<stamps.buffer<<" prior_q_begin_us="<<micros(origin,begin)<<'\n';
}

#ifdef AHC048_Q20_QA
int unit(){
    const std::vector<V> p={{0,0,0},{20000,0,0},{0,20000,0},{0,0,20000}};
    const std::vector<V> y={{5000,5000,5000}};
    const Recipe legacy={3,{1,2,3,-1},{6,7,7,-1}};
    const Recipe four={4,{0,1,2,3},{5,5,5,5}};
    Budget a0,a1;
    const auto old=render(std::vector<Recipe>{legacy},4,24000,27,a0);
    const auto fresh=render(std::vector<Recipe>{four},4,24000,27,a1);
    need(old.O<fresh.O&&fresh.H==1,"artificial genuine upper resource pressure");
    const auto gate=[](std::optional<QPhase> f=std::nullopt,int n=0){
        return TimeGate{QClock::time_point::max(),false,QPhase::Setup,f,n,0,0};
    };
    for(QPhase cut:{QPhase::Setup,QPhase::Three,QPhase::Four,QPhase::Render,QPhase::Output}){
        auto b=gate(cut,2);
        auto x=compute(2,p,y,24000,10,old.bytes,321,18,b);
        need(x.reason==std::string("cut-")+phase_name(cut)&&!x.selected&&chosen(x,old.bytes)==old.bytes,
             "synthetic cutoff did not keep old complete bytes");
        std::cout<<"CUT "<<phase_name(cut)<<" old_bytes="<<old.bytes.size()<<" polls="<<b.polls<<'\n';
    }
    TimeGate expired{QClock::time_point::min(),true,QPhase::Setup,std::nullopt,0,0,0};
    auto x0=compute(2,p,y,24000,10,old.bytes,321,18,expired);
    need(x0.reason=="cut-setup"&&chosen(x0,old.bytes)==old.bytes,"expired absolute clock preserved old");
    auto b=gate(),c=gate(),d=gate(),e=gate(),f=gate();
    auto shadow=compute(1,p,y,24000,10,old.bytes,321,18,b);
    auto take=compute(2,p,y,24000,10,old.bytes,321,18,c);
    auto tie=compute(2,p,y,24000,300,old.bytes,901,18,d);
    auto limit=compute(2,p,y,fresh.O,10,old.bytes,321,18,e);
    auto too_much=compute(2,p,y,fresh.O-1,10,old.bytes,321,18,f);
    need(!shadow.selected&&shadow.promotion&&take.selected&&shadow.new_hash==take.new_hash&&
         chosen(shadow,old.bytes)==old.bytes&&chosen(take,old.bytes)==fresh.bytes,
         "clock shadow or mathematical strict adoption");
    need(!tie.selected&&chosen(tie,old.bytes)==old.bytes&&limit.selected&&limit.result->O==fresh.O&&
         !too_much.selected&&chosen(too_much,old.bytes)==old.bytes,"tie or actual O safety");
    Budget pad;
    const auto exact=render(std::vector<Recipe>{four},4,24000,27,pad,24000-fresh.O);
    need(exact.O==24000,"synthetic neutral padding boundary only");
    bool capped=false;
    try{
        Budget stop;
        (void)render(std::vector<Recipe>{four},4,24000,27,stop,24001-fresh.O);
    }catch(const Unavailable& ex){capped=ex.reason=="operation_cap";}
    need(capped,"T+1 must not form a completed output");
    auto extra=gate();
    extra.enter(QPhase::OldCert);
    const auto half=q20cert::certify(plain(20,1),std::vector<V>{{0,0,0}},std::vector<V>{{5,0,0}},2,10,extra);
    need(half.lo==1&&half.hi==2,"exact half round must not be certified as singleton");
    std::cout<<"SYNTHETIC_ONLY old="<<old.O<<" four="<<fresh.O<<" padded="<<exact.O
             <<" strict=1 shadow_kept=1 tie_kept=1 cap_kept=1 ambiguous_kept=1\n";
    return 0;
}
#endif
} // namespace q20live

static void print_fraction(std::ostream& out,const dose48::Plate& p){
    auto* dst=std::cout.rdbuf(out.rdbuf());p.print();std::cout.rdbuf(dst);
}
static int q20_matrix_capture_v1(int argc,char**argv) {
    using namespace split_reserve;
    assert(argc>=1&&argc<=4);
#ifdef AHC048_Q20_QA
    if(argc==2&&std::string_view(argv[1])=="q20-live-unit")return q20live::unit();
#endif
    const int work=argc>=3?atoi(argv[2]):0;
    assert(work>=0);
    const auto prefix=argc==4?std::string(argv[3]):std::string{};
    const std::string user_mode=argc==1?"q16-portfolio":argv[1];
    const int q20mode=user_mode=="q20-shadow"?1:user_mode=="q20-portfolio"?2:0;
    if(q20mode&&!prefix.empty())return 1;
#ifndef AHC048_Q20_QA
    if(q20mode&&work)return 1;
#endif
    const std::string requested=q20mode?"q16-portfolio":user_mode;
    const int q16arm=requested=="q16-shadow"?1:requested=="q16-portfolio"?2:0;
    const int k6arm=requested=="k6-shadow"?1:(requested=="k6-portfolio"||q16arm)?2:0;
    const int k5arm=requested=="k5-shadow"?1:requested=="k5-q19"?2:(requested=="k5-portfolio"||k6arm)?3:0;
    const std::string choice=k5arm?"dual-portfolio":requested;
    const int dual=choice=="dual-shadow"?1:choice=="dual19"?2:choice=="dual-portfolio"?3:choice=="dual-probe19"?4:choice=="dual-probe38"?5:0;
    const std::string mode=dual?"render":choice;
    assert(mode=="old"||mode=="shadow"||mode=="render");
    const auto start=Clock::now();
    const auto timed_end=work?Clock::time_point::max():start+std::chrono::milliseconds(2400);
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    Solver s;
    if(!(std::cin>>s.n>>s.k>>s.h>>s.t>>s.d))return 1;
    s.tube.resize(s.k);s.target.resize(s.h);
    for(auto& c:s.tube)for(auto& u:c)std::cin>>u;
    for(auto& c:s.target)for(auto& u:c)std::cin>>u;
    const bool q20_active=q20mode&&q20live::eligible(s.n,s.k,s.h,s.t);
    if(q20_active&&work)return 1;
    q20live::OldTiming q20ticks;
    const auto elapsed=[&](){return q20live::micros(start,Clock::now());};
    std::string q20fallback;
    if(q20_active){q20ticks.input=elapsed();q20fallback=q20live::plain(s.n,s.h);}
    try{
    std::optional<k4dual48::Build> cross4;
    if(dual){
        cross4=k4dual48::construct(s,start,bool(work));
        if(dual>=4){
            const auto& q=dual==4?cross4->q19:cross4->q38;
            assert(q.score<LLONG_MAX);
            q.p.print(std::cout);std::cerr<<"K4DUALPROBE "<<q.score<<'\n';return 0;
        }
    }
    std::optional<k5pilot48::Both> k5candidate;
    if(k5arm&&s.k==5&&s.t>=k5pilot48::LIMIT)
        k5candidate.emplace(k5pilot48::build(s,start,bool(work)));
    std::optional<k6pilot48::Pick> k6candidate;
    if(k6arm&&k6pilot48::eligible(s.n,s.k,s.h,s.t))
        k6candidate.emplace(k6pilot48::build(s,start+std::chrono::milliseconds(160),bool(work),!prefix.empty()));
    long long dose_score=LLONG_MAX,proposed=LLONG_MAX;
    dose48::Plate dose;
    int legacy_us=0,draw_us=0;
    if(s.k>=8&&s.t>=16000){
        const auto before=Clock::now();
        dose48::Plate request;
        request.N=s.n;request.K=s.k;request.H=s.h;request.T=s.t;request.D=s.d;
        request.tube=s.tube;request.target=s.target;
        auto got=dose48::plan(std::move(request),work?Clock::time_point::max():start+std::chrono::milliseconds(255));
        dose_score=got.first;
        if(dose_score<LLONG_MAX)dose=std::move(got.second);
        legacy_us=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-before).count();
    }
    const bool prepared=dose_score<LLONG_MAX;
    const long long dose_before=dose_score;
    std::optional<dose48::Plate> repaired;
    int saved=0;
    if(prepared&&mode!="old"){
        const auto before=Clock::now();
        auto q=dose;
        const auto b=strip48::size_of(q,true,true);
        assert(b.ops<=int(q.ops.size())&&b.pours<=q.pours);
        saved=q.pours-b.pours;
        proposed=dose_score-1LL*s.d*saved;
        strip48::emit_moving(q,b,true);
        repaired=std::move(q);
        draw_us=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-before).count();
    }
    const int trials=repaired?1:0,spent_us=draw_us;
    const auto deadline=q20_active?start+std::chrono::milliseconds(q20live::OldEnd):timed_end;
    if(q20_active)q20ticks.dose=elapsed();
    auto old=s.run(false);
    auto relax=s.run(true);
    if(relax.score<old.score)old=std::move(relax);
    auto reservoir=s.run_reservoir();
    if(reservoir.score<old.score)old=std::move(reservoir);
    auto base=old.score;
    Plan best;
    best.absolute=old.score;best.cells=old.capacity;best.stage=0;
    for(auto [op,w,k]:old.ops) {
        best.events.push_back({op,(w/(s.n/old.capacity))*s.n+(w%(s.n/old.capacity))*old.capacity,-1,k});
        best.pours+=op==1;
    }
    best.sum_error=double(old.score-1-1LL*s.d*(best.pours-s.h))/1e4;
    if(q20_active){
        std::ostringstream seal0;
        const auto c0=std::min(dose_score,best.absolute);
        if(repaired&&proposed<c0)q20live::write_fraction(seal0,*repaired);
        else if(dose_score<best.absolute)q20live::write_fraction(seal0,dose);
        else print_integer(seal0,s.n,best);
        q20fallback=seal0.str();q20ticks.initial=elapsed();
    }
    int done=0,mixed=0,called=0,new_mixed=0,warm_count=0;
    uint64_t candidate_trace=0x516562175a620ULL;
    const char* stop="finite-policy-limit";
    TailStats tail;
    long long before_finisher=best.absolute;
    long long warm=base;
    constexpr int arm=AHC048_ARM;
    terminal48::Stats terminal;refit48::Stat refit;remove48::Stat removal;
    constexpr int reserve=arm==6||arm==10?30:arm>6?AHC048_POST:0;
    const auto schedule_end=deadline-std::chrono::milliseconds(reserve);
    std::optional<q16medium48::Pick> q16candidate;
    // All three original greedy candidates above have already produced a legal fallback.
    if(q16arm&&q16medium48::eligible(s.n,s.k,s.h,s.t)){
        const auto cut=work?Clock::time_point::max():q16medium48::stop_at(deadline,Clock::now());
        q16candidate.emplace(q16medium48::bounded(s,cut,bool(work)));
    }
    if(arm) {
        const Engine palette(s.n,s.h,s.t,s.d,s.tube,s.target);
        auto measure=[&](Policy p,int mode,int tier,bool compare) {
            if(Clock::now()>=schedule_end){stop="deadline-before-policy";return false;}
            trace_add(candidate_trace,unsigned(p.cap));
            trace_add(candidate_trace,std::bit_cast<uint64_t>(p.credit));
            trace_add(candidate_trace,std::bit_cast<uint64_t>(p.speed));
            trace_add(candidate_trace,unsigned(mode));
            auto attempt=palette.run(p,mode,schedule_end);
            ++called;
            if(!attempt){trace_add(candidate_trace,0);stop="deadline-interrupted-policy";return false;}
            trace_add(candidate_trace,work?trace_plan(*attempt):uint64_t(attempt->absolute));
            ++done;if(mode)++mixed;
            if(!compare||attempt->absolute<best.absolute){
                if(mode&&attempt->absolute<best.absolute)++new_mixed;
                best=std::move(*attempt);
                best.stage=tier;
            }
            return true;
        };
        if(arm<=3) {
            measure({3,.65,6.},arm-1,arm,false);
        } else {
            // A good complete common palette is always protected before using
            // equal residual wall time for extra capacities and cost policies.
            for(int cap:{3,4,5,6,7,2}) {
                for(double lambda:{.65,.95,.35}) {
                    if(!measure({cap,lambda,6.},0,10,true))break;
                }
            }
            warm=best.absolute;warm_count=done;
            constexpr std::array<int,6> caps{4,6,3,5,7,2};
            for(int p=0;p<(work?work:(arm>=7?780:300));++p) {
                const int k=p/6;
                const int code=(37*k+11)%101;
                const Policy policy{caps[p%6],.20+.011*code,double(3+(k%6)*2)};
                if(!measure(policy,arm==5?2:0,arm==5?20:11,true))break;
            }
        }
    }
    if(q20_active)q20ticks.palette=elapsed();
    before_finisher=best.absolute;
    if constexpr(arm>=16){
        constexpr int recipe=arm==16?2:arm==18?1:2;
        const auto now=Clock::now();
        const auto cap=deadline-std::chrono::milliseconds(arm==16?20:55);
        if(!q20_active||now<cap)
            best=refit48::improve(best,s.n,s.h,s.d,s.tube,s.target,recipe,cap,refit);
        before_finisher=best.absolute;
    }
    if(q20_active)q20ticks.refit=elapsed();
    if constexpr(arm>=19){
        const auto stop=deadline-std::chrono::milliseconds(arm==19?21:55);
        best=remove48::prune(best,s.n,s.h,s.d,s.tube,s.target,stop,removal);
        before_finisher=best.absolute;
    }
    if constexpr(arm>=7&&arm!=10&&arm!=16&&arm!=19){
        constexpr int win=arm==7||arm==11?0:arm==12?2:arm==13?3:arm==14||arm==15?4:1;
        constexpr int tailmode=arm==8||arm==14?0:arm==11?1:2;
        constexpr int merges=arm==11?0:21;
        const auto terminal_cut=deadline-std::chrono::milliseconds(merges);
        if(!q20_active||Clock::now()<terminal_cut)
            best=terminal48::finish(best,s.n,s.h,s.d,s.tube,s.target,win,tailmode,
                           terminal_cut,terminal);
        before_finisher=best.absolute;
    }
    if(q20_active)q20ticks.terminal=elapsed();
    if(arm>=6 && arm!=11 && Clock::now()<deadline)
        best=finish_sealed_tails(best,s.n,s.h,s.t,s.d,s.tube,s.target,deadline,&tail);
    if(q20_active)q20ticks.tail=elapsed();
#ifdef AHC048_TERMINAL_STATS
    std::cerr<<"TERMINAL "<<terminal.windows<<' '<<terminal.improved<<' '<<terminal.window_rows<<' '
         <<terminal.window_changes<<' '<<terminal.tail_rows<<' '<<terminal.tail_cols<<' '<<terminal.tail_changes<<' '
         <<terminal.drop_attempts<<' '<<terminal.drop_accepted<<' '<<terminal.pours_removed<<' '
         <<terminal.gain_windows<<' '<<terminal.gain_tail<<' '<<terminal.window_us<<' '<<terminal.tail_us<<'\n';
#endif
#ifdef AHC048_TERMINAL_STATS
    std::cerr<<"DROP "<<removal.tested<<' '<<removal.drops<<' '<<removal.W<<' '<<removal.gain<<' '<<removal.us<<'\n';
    std::cerr<<"REFIT "<<refit.pours<<' '<<refit.parts<<' '<<refit.trials<<' '<<refit.changed<<' '
             <<refit.pairs<<' '<<refit.links<<' '<<refit.gain<<' '<<refit.us<<'\n';
#endif
    const long long common=std::min(dose_score,best.absolute);
    const int common_pours=dose_score<best.absolute?dose.pours:best.pours;
    const bool selected=mode=="render"&&repaired&&proposed<common;
    std::cerr<<"TRACE048 fixed "<<work<<" warmed "<<warm_count<<" called "<<called<<" completed "<<done
        <<" candidate_hash "<<candidate_trace<<" integer_hash "<<trace_plan(best)
        <<" incumbent "<<best.absolute<<" finalist_events "<<best.events.size()
        <<" form "<<best.stage<<" stop "<<stop<<" dose_ready "<<(dose_before<LLONG_MAX)
        <<" suffix "<<tail.links<<" reassign "<<terminal.window_changes<<" refit "<<refit.changed<<'\n';
    std::cerr<<"RENDER048 legacy "<<prepared<<" moving "<<bool(repaired)
        <<" legacy_ops "<<(prepared?int(dose.ops.size()):-1)
        <<" moving_ops "<<(repaired?int(repaired->ops.size()):-1)
        <<" legacy_pours "<<(prepared?dose.pours:-1)<<" moving_pours "<<(repaired?repaired->pours:-1)
        <<" legacy_us "<<legacy_us<<" draw_us "<<draw_us
        <<" final_q "<<(selected?repaired->q:dose_score<best.absolute?dose.q:0)<<'\n';
    if(!prefix.empty()){
        if(prepared){std::ofstream a(prefix+".legacy.out");assert(a);print_fraction(a,dose);}
        if(repaired){std::ofstream a(prefix+".moving.out");assert(a);print_fraction(a,*repaired);}
        std::ofstream i(prefix+".integer.out");assert(i);print_integer(i,s.n,best);
        std::ofstream j(prefix+".common.out");assert(j);
        if(dose_score<best.absolute)print_fraction(j,dose);
        else print_integer(j,s.n,best);
    }
    if(selected){dose_score=proposed;dose=std::move(*repaired);}
    std::cerr<<"RUN048 dose "<<dose_before<<" integer "<<best.absolute<<" proposed "<<proposed
        <<" pairs "<<trials<<" saved "<<saved<<" selected "<<selected<<" common "<<common<<" common_pours "<<common_pours
        <<" spent_us "<<spent_us<<" actual "
        <<std::min(dose_score,best.absolute)<<" use_fraction "<<(dose_score<best.absolute)<<'\n';
    if(cross4){
        const auto& b=*cross4;
        const auto& c=(dual==3&&b.q38.score<b.q19.score)?b.q38:b.q19;
        const auto base=std::min(dose_score,best.absolute);
        const bool select=dual>=2&&c.score<base;
        std::cerr<<"K4DUAL arm "<<dual<<" old "<<base<<" applicable "<<b.eligible
          <<" q19 "<<b.q19.score<<" q38 "<<b.q38.score<<" q19_done "<<b.q19.done<<" q38_done "<<b.q38.done
          <<" q19_us "<<b.q19.us<<" q38_us "<<b.q38.us<<" prep_us "<<b.prep_us<<" build_us "<<b.total_us
          <<" chosen "<<(select?c.p.q:0)<<" selected_walls "<<(select?c.walls:0)
          <<" selected_wraps "<<(select?c.wraps:0)<<" selected_pours "<<(select?c.p.pours:0)
          <<" total_wall_us "<<k4dual48::usec(start,Clock::now())<<'\n';
        if(select){c.p.print(std::cout);return 0;}
    }
    if(k5candidate&&k5pilot48::select(*k5candidate,k5arm,std::min(dose_score,best.absolute)))return 0;
    if(k6candidate&&k6pilot48::select(*k6candidate,k6arm,std::min(dose_score,best.absolute),prefix))return 0;
    if(q16candidate&&q16medium48::select(*q16candidate,q16arm,std::min(dose_score,best.absolute),std::cout,std::cerr))return 0;
    if(q20_active){
        std::ostringstream sealed;
        const bool fractional=dose_score<best.absolute;
        if(fractional)q20live::write_fraction(sealed,dose);
        else print_integer(sealed,s.n,best);
        std::string original=sealed.str();
        if(original.empty()){std::cout<<q20fallback;return 0;}
        q20fallback=std::move(original);q20ticks.buffer=elapsed();
        q20live::publish(q20mode,s,q20fallback,std::min(dose_score,best.absolute),warm_count,
                         fractional?(selected?"dose-moving":"dose"):"integer",start,q20ticks);
        return 0;
    }
    if(dose_score<best.absolute){
        dose.print();
#ifdef AHC048_DIAGNOSTIC
        std::cerr<<"FRACTION "<<dose.q<<' '<<dose.used<<' '<<dose.pours<<' '<<dose_score<<' '<<best.absolute<<'\n';
#endif
        return 0;
    }
    print_integer(std::cout,s.n,best);
#ifdef AHC048_DIAGNOSTIC
    std::cerr<<"PAINT "<<best.absolute<<' '<<base<<' '<<warm<<' '<<done<<' '<<mixed<<' '
             <<called<<' '<<new_mixed<<' '<<best.stage<<' '<<best.cells<<' '
             <<best.pours<<' '<<best.pairs<<' '<<best.fractional<<' '<<best.fract_fusions<<' '
             <<tail.links<<' '<<before_finisher<<' '<<tail.candidates<<' '<<tail.positions<<'\n';
#endif
    }catch(const std::bad_alloc&){
        if(!q20_active||q20fallback.empty())throw;
        std::cout<<q20fallback;std::cerr<<"Q20LIVE old-checkpoint-allocation\n";return 0;
    }
}
#endif

// Artificial four-arm timing driver; all inputs are generated inside this TU.
namespace q20matrix {
using q20pool::I64;
using q20pool::U64;
using q20pool::V;
using q20pool::QClock;
using q20pool::TimeGate;
using q20pool::QPhase;
using q20pool::need;
using q20live::Decision;
using q20fourfixed::fnv_board;

struct CaseSpec {const char* id;int K,kind;U64 key;};
inline constexpr CaseSpec fixtures[]={
    {"mono15",15,0,0xcf521d213793394dULL},
    {"space15",15,1,0x4b37e23af68e7c41ULL},
    {"cluster15",15,2,0x2abd5caf0f084ccdULL},
    {"mono20",20,0,0xc8d9acd6c53ea6b7ULL},
    {"space20",20,1,0x76ef8efa81126be5ULL},
    {"cluster20",20,2,0x9ba79c142914da2fULL},
};
constexpr int H=1000,T=24000,D=120;
struct Frame {
    const CaseSpec& f;
    std::vector<V> p,y;
};
const CaseSpec& get(std::string_view id){
    const auto it=std::find_if(std::begin(fixtures),std::end(fixtures),
                               [&](const auto& z){return z.id==id;});
    need(it!=std::end(fixtures),"matrix fixture id");
    return *it;
}
U64 random_word(U64& state) {
    U64 z=(state+=0x9E3779B97F4A7C15ULL);
    z=(z^(z>>30))*0xBF58476D1CE4E5B9ULL;
    z=(z^(z>>27))*0x94D049BB133111EBULL;
    return z^(z>>31);
}
Frame frame(const CaseSpec& f){
    U64 state=f.key;
    const auto perturb=[&](I64 radius){
        return I64(random_word(state)%U64(2*radius+1))-radius;
    };
    const auto total=[&](I64 n){return I64(random_word(state)%U64(n));};
    const V midpoint{47000,52000,43000},flat{31837,58211,40623};
    Frame a{f,{},{}};
    a.p.reserve(f.K);a.y.reserve(H);
    for(int k=0;k<f.K;++k){
        if(f.kind==0)a.p.push_back(flat);
        if(f.kind==1){
            if(k<4){
                const V corners[]={{1000,1000,1000},{99000,1000,1000},
                                   {1000,99000,1000},{1000,1000,99000}};
                a.p.push_back(corners[k]);
            }else a.p.push_back({8000+total(84001),8000+total(84001),8000+total(84001)});
        }
        if(f.kind==2){
            if(k&&k%4==3)a.p.push_back(a.p[k-2]);
            else a.p.push_back(midpoint+V{perturb(450),perturb(450),perturb(450)});
        }
    }
    for(int i=0;i<H;++i){
        if(f.kind==0)a.y.push_back(flat);
        if(f.kind==1){
            if(i%5==0){
                const V w=a.p[i%f.K]*7+a.p[(3*i+1)%f.K]*8+a.p[(7*i+2)%f.K]*5;
                a.y.push_back({w.x/20,w.y/20,w.z/20});
            }else a.y.push_back({total(100001),total(100001),total(100001)});
        }
        if(f.kind==2)a.y.push_back(midpoint+V{perturb(650),perturb(650),perturb(650)});
    }
    return a;
}
std::string wire(const Frame& a){
    std::ostringstream s;
    s<<20<<' '<<a.f.K<<' '<<H<<' '<<T<<' '<<D<<'\n';
    const auto run=[&](const auto& rows){
        for(V c:rows)
            s<<c.x/100000<<'.'<<std::setw(5)<<std::setfill('0')<<c.x%100000<<' '
             <<c.y/100000<<'.'<<std::setw(5)<<std::setfill('0')<<c.y%100000<<' '
             <<c.z/100000<<'.'<<std::setw(5)<<std::setfill('0')<<c.z%100000<<'\n';
    };
    run(a.p);run(a.y);
    return s.str();
}
int old_only(const Frame& a){
    // No real input can reach the protected engine. Transport the built-in
    // artificial input into the original v1 main and stop at its handoff.
    std::istringstream input(wire(a));
    auto* original=std::cin.rdbuf(input.rdbuf());
    char command[]="matrix-capture",shadow[]="q20-shadow";
    char* av[]={command,shadow,nullptr};
    try {
        const int result=q20_matrix_capture_v1(2,av);
        std::cin.rdbuf(original);
        return result;
    } catch(...) {
        std::cin.rdbuf(original);
        throw;
    }
}
struct Sealed {
    std::string raw;
    I64 expected=-1;
    U64 fnv=0,input_fnv=0;
    int warm=-1,O=-1,V=0;
};
Sealed sealed(const Frame& a){
    std::string tag,id;
    Sealed b;
    need(bool(std::cin>>tag>>id>>b.expected>>b.warm>>b.O>>b.V>>b.fnv>>b.input_fnv)&&
         tag=="Q20_MATRIX_OLD1"&&id==a.f.id&&b.expected>=1&&0<=b.warm&&b.warm<=18&&
         H<=b.O&&b.O<=T&&H<=b.V&&b.V<=b.O,"sealed synthetic old header");
    need(std::cin.get()=='\n',"sealed synthetic charset");
    b.raw.assign(std::istreambuf_iterator<char>(std::cin),std::istreambuf_iterator<char>());
    need(!b.raw.empty()&&b.raw.back()=='\n'&&fnv_board(b.raw)==b.fnv&&
         b.input_fnv==fnv_board(wire(a)),"sealed synthetic old or input digest");
    return b;
}

Decision run(std::string_view arm,const Frame& a,const Sealed& s,int warm,TimeGate& g){
    // All four are conditioned on the same completed/unchosen old bytes and
    // apply the same strict certificate rule. These are not official A/B/C.
    if(arm=="LG")return q20live::compute<false,true>(2,a.p,a.y,T,D,s.raw,s.expected,warm,g);
    if(arm=="LU")return q20live::compute<false,false>(2,a.p,a.y,T,D,s.raw,s.expected,warm,g);
    if(arm=="MG")return q20live::compute<true,true>(2,a.p,a.y,T,D,s.raw,s.expected,warm,g);
    q20pool::need(arm=="MU","unknown matrix arm");
    return q20live::compute<true,false>(2,a.p,a.y,T,D,s.raw,s.expected,warm,g);
}
void fresh_file(const std::filesystem::path& p){
    need(!std::filesystem::exists(p),"matrix sidecar must not exist");
}
int probe(const Frame& a,std::string_view arm,std::string_view context,
          const std::filesystem::path& candidate,const std::filesystem::path& prefix){
    need(arm=="LG"||arm=="LU"||arm=="MG"||arm=="MU","invalid matrix arm");
    need(candidate!=prefix,"different sidecars");
    const auto old=sealed(a);
    int warm=old.warm;
    if(context!="observed"){
        need((std::string_view(a.f.id)=="mono15"||std::string_view(a.f.id)=="cluster20")&&
             (context=="w17"||context=="w18"),"preselected guard boundary fixtures");
        warm=context=="w17"?17:18;
    }
    fresh_file(candidate);fresh_file(prefix);
    // Exactly one 480ms slice, reanchored at handoff rather than allowing a
    // jittered old run to consume it. Start after parsing the sealed capsule.
    const auto begin=QClock::now();
    const auto cut=begin+std::chrono::milliseconds(q20live::QSlice);
    TimeGate g{cut,true,QPhase::Setup,std::nullopt,0,0,0};
    Decision z;
    try {z=run(arm,a,old,warm,g);}
    catch(const std::bad_alloc&){z.reason="driver-allocation";}
    const auto verified=QClock::now();
    const bool late=verified>=cut;
    if(late){
        if(z.selected)z.reason="cut-final-check";
        z.selected=false;z.result.reset();
    }
    const bool complete=z.full&&bool(z.result)&&!late;
    need(!z.selected||(complete&&z.promotion&&z.after.hi<z.before.lo),"bootstrapped final proof");
    const auto& chosen=q20live::chosen(z,old.raw);
    std::cout<<chosen;
    const auto written=QClock::now();
    if(complete){
        std::ofstream stream(candidate,std::ios::binary);
        stream<<z.result->bytes;
        stream.close();
        need(bool(stream),"matrix complete candidate sidecar");
    }
    std::ofstream trace(prefix);
    for(int i=1;i<=z.nearest3;++i)trace<<i<<' '<<z.three_prefix[i]<<'\n';
    trace.close();
    need(bool(trace),"matrix prefix sidecar");
    const auto duration=q20live::micros(begin,verified);
    const auto& m=z.morton;
    std::cerr<<"Q20MATRIX_PROBE"
             <<" id="<<a.f.id<<" arm="<<arm<<" context="<<context
             <<" K="<<a.f.K<<" H="<<H<<" T="<<T<<" D="<<D<<" case_fnv="<<old.input_fnv
             <<" warm_observed="<<old.warm<<" warm_used="<<warm
             <<" old_at="<<old.expected<<" old_O="<<old.O<<" old_V="<<old.V<<" old_fnv="<<old.fnv
             <<" reason="<<z.reason<<" phase="<<q20pool::phase_name(g.phase)
             <<" q3="<<z.nearest3<<" q4_seen="<<z.nearest4<<" q4_positive="<<z.positive
             <<" q4_proposed="<<z.proposed<<" q3_cost="<<z.q3_math<<" qbest="<<z.best_math
             <<" search_algo_done="<<int(z.full)<<" whole_complete="<<int(complete)
             <<" proof_promote="<<int(z.promotion)<<" selected="<<int(z.selected)
             <<" q_old_lo="<<z.before.lo<<" q_old_hi="<<z.before.hi
             <<" q_new_lo="<<z.after.lo<<" q_new_hi="<<z.after.hi
             <<" q3_base_O="<<z.base_O<<" q_max_O="<<z.max_O
             <<" candidate_O="<<(complete?z.result->O:-1)
             <<" candidate_V="<<(complete?z.result->V:-1)
             <<" candidate_fnv="<<(complete?z.new_hash:0)
             <<" chosen_fnv="<<fnv_board(chosen)
             <<" realised_O="<<(z.selected?z.result->O:old.O)
             <<" realised_V="<<(z.selected?z.result->V:old.V)
             <<" realised_claim="<<(z.selected?z.after.hi:old.expected)
             <<" cap_reject="<<z.cap_reject<<" cap_stop_O="<<z.last_cap.ops
             <<" q3_line_points="<<z.nodes3<<" q4_lines="<<z.scan.lines
             <<" m_emit="<<m.generated<<" m_index="<<m.build_units
             <<" m_query="<<m.query_units<<" m_started="<<m.started<<" m_complete="<<m.complete
             <<" late="<<int(late)<<" poll_total="<<g.polls<<" slice_us=480000"
             <<" verify_us="<<duration<<" buffered_write_us="<<q20live::micros(begin,written);
    for(unsigned i=0;i<g.by_phase.size();++i)
        std::cerr<<" poll_"<<q20pool::phase_name(static_cast<QPhase>(i))<<'='<<g.by_phase[i];
    std::cerr<<'\n';
    if(!z.matrix_error.empty())std::cerr<<"Q20MATRIX_UNCERTIFIED "<<z.matrix_error<<'\n';
    return 0;
}
}  // namespace q20matrix

int main(int argc,char** argv) try {
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    q20pool::need(argc>=3,"matrix usage: fixture|capture ID or probe ID ARM CONTEXT CANDIDATE PREFIX");
    const auto a=q20matrix::frame(q20matrix::get(argv[2]));
    const std::string_view op=argv[1];
    if(op=="fixture"&&argc==3){std::cout<<q20matrix::wire(a);return 0;}
    if(op=="capture"&&argc==3)return q20matrix::old_only(a);
    if(op=="probe"&&argc==7)return q20matrix::probe(a,argv[3],argv[4],argv[5],argv[6]);
    q20pool::need(false,"matrix mode or arg count");
    return 2;
} catch(const std::exception& e){
    std::cerr<<"Q20MATRIX_BAD "<<e.what()<<'\n';
    return 2;
}
