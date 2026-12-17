namespace bench {
using namespace q16medium48;
using Point=C64::Point;
using Id=std::uint32_t;
using Status=ahc::Morton3DStatus;
static_assert(std::is_same_v<P,Point>);
constexpr U missing_d2=std::numeric_limits<U>::max();
constexpr Id missing_ordinal=std::numeric_limits<Id>::max();

void require(bool ok,const char* message) {
    if (!ok) throw std::runtime_error(message);
}
struct Query {
    Point scaled{}, raw{};
};
struct Tape {
    std::vector<P> tube;
    std::vector<C64::Entry> points;
    std::vector<W128::Entry> wide_points;
    std::vector<Id> warm;
    std::vector<Query> queries;
};
struct Wire {
    P p{};
    Rank rank=RMAX;
    Id ordinal=missing_ordinal;
    U d2=missing_d2;
};
struct Reader {
    std::ifstream in;
    explicit Reader(const char* path):in(path,std::ios::binary) {require(bool(in),"open tape");}
    void read(char* b,std::streamsize n) {
        require(bool(in.read(b,n)),"short tape");
    }
    Id u32() {
        std::array<unsigned char,4> b{};
        read(reinterpret_cast<char*>(b.data()),static_cast<std::streamsize>(b.size()));
        return Id(b[0])|(Id(b[1])<<8)|(Id(b[2])<<16)|(Id(b[3])<<24);
    }
    P point(Id bound) {
        P p;
        for (auto& x:p) {
            const Id u=u32();
            require(u<=bound,"out of common coordinate domain");
            x=static_cast<int>(u);
        }
        return p;
    }
};
Tape read_tape(const char* path) {
    Reader r(path);
    std::array<char,8> magic{};
    r.read(magic.data(),magic.size());
    require(std::string_view(magic.data(),magic.size())=="M3DTAPE1","tape magic");
    const Id k=r.u32(), n=r.u32(), w=r.u32(), m=r.u32();
    require(k<=20 && n>0 && n<=200000 && w>0 && w<=n && m>0 && m<=4096,"tape size cap");
    require(k==0 || (n==q16medium48::points(k) && w==k),"invalid q16 record counts");
    Tape t;
    t.tube.resize(k);t.points.resize(n);t.wide_points.resize(n);t.warm.resize(w);t.queries.resize(m);
    for (auto& p:t.tube) p=r.point(100000);
    std::vector<Id> rank_seen;
    rank_seen.reserve(n);
    for (Id j=0;j<n;++j) {
        const P p=r.point(1600000);
        const Rank rank=r.u32();
        require(rank!=RMAX,"rank conflicts with original sentinel");
        t.points[j]={p,rank};
        t.wide_points[j]={p,rank}; // types differ. Equal bytes are not an aliasing licence.
        rank_seen.push_back(rank);
    }
    std::sort(rank_seen.begin(),rank_seen.end());
    require(std::adjacent_find(rank_seen.begin(),rank_seen.end())==rank_seen.end(),"ranks must be unique");
    for (Id i=0;i<w;++i) {
        const Id j=r.u32();
        require(j<n && (k==0 || i==j),"warm ordinal");
        t.warm[i]=j;
    }
    for (Query& q:t.queries) {
        q.scaled=r.point(1600000);
        q.raw=q.scaled;
        for (auto& x:q.raw) {require(x%Q==0,"query scale"); x/=Q;}
    }
    require(r.in.peek()==std::char_traits<char>::eof() && r.in.eof() && !r.in.bad(),"trailing data");
    return t;
}

template<bool Live=false>
std::vector<C64::Entry> native_points(const std::vector<P>& tube,
                                     [[maybe_unused]] Clock::time_point cut={}) {
    if constexpr(Live) require(Clock::now()<cut,"native gather start deadline");
    const int n=static_cast<int>(tube.size());
    require(n>0 && n<=20,"missing native palette");
    std::vector<C64::Entry> f;
    f.reserve(q16medium48::points(n));
    auto add=[&](std::initializer_list<std::pair<int,int>> wh) {
        const auto r=make_recipe(tube,wh);
        f.push_back({r.p,pack_rank(r)});
        if constexpr(Live) {
            if ((f.size()&255U)==0) require(Clock::now()<cut,"native gather deadline");
        }
    };
    for (int i=0;i<n;++i) add({{i,Q}});
    for (int i=0;i<n;++i) for (int j=i+1;j<n;++j) for (int a=1;a<Q;++a)
        add({{i,a},{j,Q-a}});
    for (int i=0;i<n;++i) for (int j=i+1;j<n;++j) for (int k=j+1;k<n;++k)
        for (int a=1;a+1<Q;++a) for (int b=1;a+b<Q;++b)
            add({{i,a},{j,b},{k,Q-a-b}});
    if constexpr(Live) require(Clock::now()<cut,"native gather completed after deadline");
    require(f.size()==q16medium48::points(n),"native gather count");
    return f;
}
P scale(P raw) { for (auto& x:raw) x*=Q;return raw; }

struct LiveStop {
    Clock::time_point cut;
    bool operator()(ahc::Morton3DProgress) const noexcept {
        return Clock::now()>=cut;
    }
};
template<class Index,bool Live,bool Native> struct New {
    Clock::time_point cut;
    Index grid;
    explicit New(const Tape& t,Clock::time_point limit):cut(limit) {build(t);}
    void build(const Tape& t) {
        if constexpr(Native) {
            static_assert(std::is_same_v<C64,Index>);
            auto materialized=native_points<Live>(t.tube,cut);
            build_points(materialized,t);
        } else if constexpr(std::is_same_v<C64,Index>) {
            build_points(t.points,t);
        } else {
            build_points(t.wide_points,t);
        }
    }
    void build_points(ahc::Morton3DView<typename Index::Entry> p,const Tape& t) {
        const ahc::Morton3DOptions opt{t.warm};
        if constexpr(Live) {
            require(grid.rebuild(p,opt,LiveStop{cut})==Status::ok,"new live build status");
        } else {
            require(grid.rebuild(p,opt)==Status::ok,"new untimed policy build status");
        }
    }
    Wire get(const Query& q) const {
        const Point point=Native?scale(q.raw):q.scaled;
        const auto r=[&]() {
            if constexpr(Live) return grid.nearest(point,LiveStop{cut});
            else return grid.nearest(point);
        }();
        require(r.status==Status::ok && r.hit.has_value(),"new query status");
        const auto& h=*r.hit;
        if constexpr(Native) {
            // Match the legacy native color-unit conversion and public recipe return.
            const auto recipe=recover(h.p,h.rank);
            return {recipe.p,pack_rank(recipe),h.ordinal,static_cast<U>(h.d2)};
        }
        return {h.p,h.rank,h.ordinal,static_cast<U>(h.d2)};
    }
};

// Separate audit oracle: not used as the timed flat baseline. Deliberately
// signed wide deltas and full rank+ordinal lexicographic order.
Wire brute(const Tape& t,const Query& q) {
    using S=__int128_t;
    U best=missing_d2;
    Wire z;
    for (Id j=0;j<t.points.size();++j) {
        const auto& x=t.points[j];
        S a=S(q.scaled[0])-S(x.p[0]),b=S(q.scaled[1])-S(x.p[1]),c=S(q.scaled[2])-S(x.p[2]);
        U d=static_cast<U>(a*a+b*b+c*c);
        if (std::tuple{d,x.rank,j}<std::tuple{best,z.rank,z.ordinal}) {
            best=d;z={x.p,x.rank,j,d};
        }
    }
    return z;
}
void equal_hit(const Wire& got,const Wire& exp) {
    require(got.p==exp.p && got.rank==exp.rank,"point/rank mismatch");
    require(got.ordinal==missing_ordinal || got.ordinal==exp.ordinal,"ordinal/payload mismatch");
    require(got.d2==missing_d2 || got.d2==exp.d2,"integer distance mismatch");
}
U digest(U h,const Wire& z) {
    // Equal common result burden. Do not time a rank→ordinal binary search
    // only on the original arm, or do an extra distance calculation on it.
    return (h^U(z.rank))*1099511628211ULL ^ (U(z.p[0])<<23) ^ (U(z.p[1])<<2) ^ U(z.p[2]);
}
template<class Solver>
U one_pass(Solver& s,const Tape& t,bool reverse) {
    U h=HS;
    for (std::size_t i=0,n=t.queries.size();i<n;++i)
        h=digest(h,s.get(t.queries[reverse?n-1-i:i]));
    return h;
}
U oracle_digest(const std::vector<Wire>& a,bool reverse) {
    U h=HS;
    for (std::size_t i=0,n=a.size();i<n;++i) h=digest(h,a[reverse?n-1-i:i]);
    return h;
}
struct Stamp { Clock::time_point wall; U cpu; };
U cpu_ns() {
    timespec s{};
    require(::clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&s)==0,"process clock unavailable");
    return U(s.tv_sec)*1000000000ULL+U(s.tv_nsec);
}
Stamp start_timer() {const U cpu=cpu_ns();return {Clock::now(),cpu};}
Stamp end_timer() {const auto wall=Clock::now();return {wall,cpu_ns()};}
struct Dt {
    U wall=0,cpu=0;
    void add(Stamp a,Stamp b) {
        const auto w=std::chrono::duration_cast<std::chrono::nanoseconds>(b.wall-a.wall).count();
        require(w>=0 && b.cpu>=a.cpu,"nonmonotonic clock");
        wall+=static_cast<U>(w);
        cpu+=b.cpu-a.cpu;
    }
};
Clock::time_point watchdog() {
    // Actual callback overhead, but never an optimization/termination budget.
    return Clock::now()+std::chrono::hours(1);
}
template<class Solver>
void build_samples(const Tape& t,unsigned repeats,U expected) {
    const auto cut=watchdog();
    std::vector<std::array<U,4>> raw;
    raw.reserve(repeats);
    { Solver warm(t,cut); require(digest(HS,warm.get(t.queries.front()))==expected,"warm build digest"); }
    for (unsigned n=0;n<repeats;++n) {
        const auto a=start_timer();
        auto s=std::make_unique<Solver>(t,cut);
        const auto b=end_timer();
        const auto got=digest(HS,s->get(t.queries.front()));
        require(got==expected,"fresh build digest");
        const auto c=start_timer();
        s.reset();
        const auto d=end_timer();
        Dt build,drop;
        build.add(a,b);drop.add(c,d);
        raw.push_back({build.wall,build.cpu,drop.wall,drop.cpu});
    }
    for (std::size_t n=0;n<raw.size();++n) {
        const auto& x=raw[n];
        std::cout<<n<<'\t'<<x[0]<<'\t'<<x[1]<<'\t'<<x[2]<<'\t'<<x[3]<<'\n';
    }
}
template<class Solver>
void query_samples(const Tape& t,unsigned repeats,U expected,bool reverse) {
    Solver s(t,watchdog());
    require(one_pass(s,t,reverse)==expected,"warm query digest");
    bool pass=true;
    const auto a=start_timer();
    for (unsigned i=0;i<repeats;++i) {
        // No short circuit: every pass executes even when a hash does not match.
        // GNU compiler barriers stop pure no-watch arms from hoisting a
        // repeated, identical query pass out of the measured loop.
        asm volatile("" : : "g"(&s), "g"(&t) : "memory");
        const U value=one_pass(s,t,reverse);
        asm volatile("" : : "g"(value) : "memory");
        pass &= value==expected;
    }
    const auto b=end_timer();
    require(pass,"timed query digest");
    Dt d;
    d.add(a,b);
    std::cout<<repeats<<'\t'<<U(repeats)*t.queries.size()<<'\t'<<d.wall<<'\t'<<d.cpu<<'\n';
}
U number(std::string_view s,int base) {
    U u=0;
    const auto ret=std::from_chars(s.data(),s.data()+s.size(),u,base);
    require(ret.ec==std::errc{} && ret.ptr==s.data()+s.size(),"number");
    return u;
}
} // namespace bench
