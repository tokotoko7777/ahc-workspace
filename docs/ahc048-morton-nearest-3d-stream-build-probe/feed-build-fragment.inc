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
