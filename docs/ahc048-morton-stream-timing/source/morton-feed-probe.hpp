#ifndef AHC_MORTON_FEED_PROBE_HPP
#define AHC_MORTON_FEED_PROBE_HPP

// Source project: https://github.com/tokotoko7777/ahc-workspace
// Static 3-D integer nearest neighbor. The grid groups points; it does not
// approximate coordinates or squared distances. Research port only; not the generic API.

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

namespace ahc_feed_probe {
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
  invalid_warm_ordinal, allocation_failure, empty_stream_not_supported,
  invalid_presented_bounds, outside_presented_bounds, shadow_bounds_mismatch,
  too_many_emitted, too_few_emitted, producer_failure
};
enum class Morton3DPhase : unsigned char {
  build_start, bounds, initialize, count, prefix, scatter, tiles, merge, publish,
  query_start, warm, boxes, query_node, query_tile, points, query_done, generate, shadow
};
struct Morton3DProgress { Morton3DPhase phase; std::uint64_t work; };
struct Morton3DNoStop {
  constexpr bool operator()(Morton3DProgress) const noexcept { return false; }
};
struct Morton3DOptions { Morton3DView<std::uint32_t> warm_ordinals{}; };
enum class MortonFeedMode { materialized_vector_shadow, separate_tmp_shadow, fused_tmp_shadow };
struct MortonFeedBounds { std::array<std::int32_t,3> lo,hi; };
enum class MortonFeedVisit : unsigned char { staged, counted, shadowed, scattered };
struct MortonFeedEvent {
  MortonFeedVisit visit;
  std::uint32_t ordinal;
  std::array<std::int32_t,3> p;
  std::uint32_t rank, bin, output_slot;
  bool operator==(const MortonFeedEvent&) const = default;
};
struct MortonFeedNoAudit {
  constexpr void operator()(MortonFeedEvent) const noexcept {}
};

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
  struct Entry { Point p; std::uint32_t rank; };
  static_assert(std::is_trivially_default_constructible_v<Entry> &&
                std::is_trivially_copyable_v<Entry>, "overwrite source slots before reading");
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
    return charge_bytes(n,sizeof(Entry),bytes) &&
           charge_bytes(n,sizeof(HotPoint),bytes) &&
           charge_bytes(n,sizeof(Id),bytes) &&
           charge_bytes(n,sizeof(std::uint16_t),bytes) &&
           charge_bytes(n,sizeof(Box),bytes) &&  // conservative upper bound: <= n tiles
           charge_bytes(warm_count,sizeof(HotPoint),bytes) &&
           charge_bytes(nodes,sizeof(Node),bytes) &&
           charge_bytes(leaves,sizeof(Leaf),bytes);
  }

  // The synchronous producer calls offer(Entry) in original source order
  // and returns bool for completion. A false offer is sticky. It must not
  // retain the offer or re-enter the same index; caller side effects are
  // outside this transaction. The old index is exchanged only at publish.
  template <MortonFeedMode Mode, class Producer,
            class Stop=Morton3DNoStop, class Audit=MortonFeedNoAudit>
  Morton3DStatus rebuild_generated(std::size_t n, MortonFeedBounds certified,
                                  Producer&& producer, Morton3DOptions options={},
                                  Stop stop={}, Audit audit={}) {
    using Phase=Morton3DPhase;
    using Status=Morton3DStatus;
    using Visit=MortonFeedVisit;
    static_assert(Mode==MortonFeedMode::materialized_vector_shadow ||
                  Mode==MortonFeedMode::separate_tmp_shadow ||
                  Mode==MortonFeedMode::fused_tmp_shadow, "unsupported probe mode");
    static_assert(std::is_nothrow_invocable_r_v<void,Audit&,MortonFeedEvent>,
                  "audit accepts MortonFeedEvent and is noexcept");
    constexpr bool trace=!std::is_same_v<std::remove_cvref_t<Audit>,MortonFeedNoAudit>;
    constexpr bool materialized=Mode==MortonFeedMode::materialized_vector_shadow;
    constexpr bool fused=Mode==MortonFeedMode::fused_tmp_shadow;
    const std::size_t n_warm=options.warm_ordinals.size();
    if (!layout_representable(n,n_warm)) return Status::too_many_points;
    if (!n) return Status::empty_stream_not_supported;
    if constexpr (materialized)
      if (n>std::vector<Entry>{}.max_size()) return Status::too_many_points;
    Meter<Stop> m(stop);
    try {
      m.boundary(Phase::build_start);
      Data next;
      next.size=n;
      next.warm_count=n_warm;
      m.boundary(Phase::bounds);
      const auto lo=certified.lo, hi=certified.hi;
      if (!point_in_range(lo) || !point_in_range(hi)) return Status::invalid_presented_bounds;
      for (unsigned j=0;j<3;++j)
        if (lo[j]>hi[j]) return Status::invalid_presented_bounds;
      for (Id i:options.warm_ordinals) {
        m.charge(Phase::bounds);
        if (i>=n) return Status::invalid_warm_ordinal;
      }
      std::array<unsigned,3> shift{};
      for (unsigned j=0;j<3;++j) {
        const auto width=morton3d_detail::width(static_cast<std::uint64_t>(
            static_cast<std::int64_t>(hi[j])-static_cast<std::int64_t>(lo[j])));
        shift[j]=width>bits ? width-bits : 0;
      }
      // Same order/size for all common arrays. The single source bank is
      // either M's vector or S/F's uninitialized internal Entry[].
      next.points=allocate<HotPoint>(n,m);
      next.ranks=allocate<Id>(n,m);
      next.warm=allocate<HotPoint>(n_warm,m);
      next.hierarchy=allocate<Node>(nodes,m);
      next.leaf=allocate<Leaf>(leaves,m);
      auto bins=allocate<std::uint16_t>(n,m);
      std::vector<Entry> vector_rows;
      std::unique_ptr<Entry[]> tmp_rows;
      if constexpr (materialized) {
        m.boundary(Phase::initialize);
        vector_rows.reserve(n);
        m.boundary(Phase::initialize);
      } else {
        tmp_rows=allocate<Entry>(n,m);
      }
      for (std::size_t i=0;i<nodes;++i) {
        m.charge(Phase::initialize);
        next.hierarchy[i].box.first=none;
        next.hierarchy[i].children=0;
      }
      for (std::size_t i=0;i<leaves;++i) {
        m.charge(Phase::initialize);
        next.leaf[i]={0,0,0,0,0};
      }
      [[maybe_unused]] auto record=[&](Visit visit,Id i,const Entry& e,
                                      Id bin=std::numeric_limits<Id>::max(),
                                      Id output=std::numeric_limits<Id>::max()) noexcept {
        if constexpr (trace) audit(MortonFeedEvent{visit,i,e.p,e.rank,bin,output});
        else { (void)visit; (void)i; (void)e; (void)bin; (void)output; }
      };
      auto count=[&](Id i,const Entry& x) {
        m.charge(Phase::count);
        // Earlier sources only are visible in boxes; this assignment must
        // precede include(), which can compare an equal-rank older source.
        next.ranks[i]=x.rank;
        const auto k=cell(x.p,lo,shift);
        bins[i]=k;
        ++next.leaf[k].count;
        include(at(next,bits,k).box,x.p,x.p,i,next);
        record(Visit::counted,i,x,k);
      };
      Id seen=0;
      Status sticky=Status::ok;
      auto offer=[&](Entry x) -> bool {
        if (sticky!=Status::ok) return false;
        try {
          m.charge(Phase::generate);
          if (seen>=n) {
            sticky=Status::too_many_emitted;
            return false;
          }
          if (!point_in_range(x.p)) {
            sticky=Status::coordinate_out_of_range;
            return false;
          }
          for (unsigned j=0;j<3;++j) {
            if (x.p[j]<lo[j] || x.p[j]>hi[j]) {
              sticky=Status::outside_presented_bounds;
              return false;
            }
          }
          const Id i=seen;
          if constexpr (materialized) vector_rows.push_back(x);
          else tmp_rows[i]=x;
          record(Visit::staged,i,x);
          if constexpr (fused) count(i,x);
          ++seen;
          return true;
        } catch (const morton3d_detail::Cancelled&) {
          sticky=Status::stopped;
          return false;
        } catch (const std::bad_alloc&) {
          sticky=Status::allocation_failure;
          return false;
        }
      };
      static_assert(std::is_invocable_r_v<bool,Producer&,decltype(offer)&>,
                    "producer accepts the synchronous offer and returns bool");
      m.boundary(Phase::generate);
      // A single count-stage boundary is present in S/F/M: before its
      // first possible count. Point-phase interleaving is intentionally different.
      if constexpr (fused) m.boundary(Phase::count);
      bool done=false;
      try {
        done=producer(offer);
      } catch (const std::bad_alloc&) {
        return sticky==Status::ok ? Status::allocation_failure : sticky;
      } catch (...) {
        return sticky==Status::ok ? Status::producer_failure : sticky;
      }
      if (sticky!=Status::ok) return sticky;
      if (!done) return Status::producer_failure;
      if (seen!=n) return Status::too_few_emitted;
      const Entry* rows;
      if constexpr (materialized) rows=vector_rows.data();
      else rows=tmp_rows.get();
      if constexpr (!fused) {
        m.boundary(Phase::count);
        for (Id i=0;i<seen;++i) count(i,rows[i]);
      }
      m.boundary(Phase::shadow);
      Point observed_lo=rows[0].p, observed_hi=rows[0].p;
      for (Id i=0;i<seen;++i) {
        m.charge(Phase::shadow);
        const auto& p=rows[i].p;
        for (unsigned j=0;j<3;++j) {
          observed_lo[j]=std::min(observed_lo[j],p[j]);
          observed_hi[j]=std::max(observed_hi[j],p[j]);
        }
        record(Visit::shadowed,i,rows[i],bins[i]);
      }
      if (observed_lo!=lo || observed_hi!=hi) return Status::shadow_bounds_mismatch;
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
        const Id out=f.next++;
        next.points[out]={rows[i].p,i};
        record(Visit::scattered,i,rows[i],bins[i],out);
      }
      bins.reset();
      for (std::size_t i=0;i<n_warm;++i) {
        m.charge(Morton3DPhase::scatter);
        const Id r=options.warm_ordinals[i];
        next.warm[i]={rows[r].p,r};
      }
      if constexpr (materialized) std::vector<Entry>{}.swap(vector_rows);
      else tmp_rows.reset();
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

}  // namespace ahc_feed_probe
#endif  // AHC_MORTON_FEED_PROBE_HPP

