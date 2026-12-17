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

    Status rebuild(const std::vector<V>& p,Work& work,Stop& stop,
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

    Answer one(V y,Work& work,Stop& stop,int number) const {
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
