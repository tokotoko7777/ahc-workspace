// AHC048 research diagnostic only. Mathematical CMY distances on a custom
// integer synthetic stream, not a solver, renderer, or official scorer.
#pragma GCC optimize("O3")
#include <bits/stdc++.h>

namespace {
using i64 = std::int64_t;
using u64 = std::uint64_t;
using i128 = __int128_t;
using u128 = __uint128_t;
constexpr i64 kCoordinateMax = 100'000;
constexpr u64 kRootScaleMax = 1'000'000'000'000ULL;

struct V {
    i64 x{}, y{}, z{};
    V operator-(V b) const { return {x-b.x, y-b.y, z-b.z}; }
    V operator-() const { return {-x,-y,-z}; }
    bool empty() const { return (x==0 && y==0 && z==0); }
};
// Position/position cross components are <=2e10. The only larger cross in
// this program is (position difference) x (ambient plane normal), <=4e15.
V cross(V a, V b) {
    return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
}
i128 dot(V a, V b) {
    return i128(a.x)*b.x+i128(a.y)*b.y+i128(a.z)*b.z;
}
u128 sq(i128 x) {
    if (x<0) x=-x;
    return u128(x)*u128(x);
}
struct W256 {
    u128 hi,lo;
    auto operator<=>(const W256&) const=default;
};
W256 mul128(u128 a,u128 b) {
    const u64 al=u64(a), ah=u64(a>>64);
    const u64 bl=u64(b), bh=u64(b>>64);
    const u128 p00=u128(al)*bl, p01=u128(al)*bh;
    const u128 p10=u128(ah)*bl, p11=u128(ah)*bh;
    const u128 mid=(p00>>64)+u64(p01)+u64(p10);
    return {p11+(p01>>64)+(p10>>64)+(mid>>64), (mid<<64)|u64(p00)};
}
u128 divide128(W256 x,u128 den) {
    if (!den || x.hi>=den) throw std::logic_error("wide division domain");
    if (x.hi==0) return x.lo/den;
    u128 rem=x.hi,q=0;
    for (int i=127;i>=0;--i) {
        // rem<den before each step. If 2*rem+b has a 129th bit, the
        // subtraction is required, and unsigned wrap is exact afterwards:
        // 0 <= 2*rem+b-den < den < 2^128.
        const bool carry=(rem>>127)!=0;
        rem=(rem<<1)|((x.lo>>i)&1);
        if (carry || rem>=den) {
            rem-=den;
            q|=(u128(1)<<i);
        }
    }
    return q;
}
std::string dec(u128 x) {
    if (x==0) return "0";
    std::string s;
    while (x) {
        s.push_back(char('0'+unsigned(x%10)));
        x/=10;
    }
    std::reverse(s.begin(),s.end());
    return s;
}

struct Rat {
    u128 n=0,d=1;
};
bool less(Rat a,Rat b) {
    if (a.d==b.d || a.n==0 || b.n==0) return a.n<b.n;
    // On this coordinate domain a plane numerator can require ~106 bits
    // and its denominator ~71. Native 128-bit cross-products can overflow.
    return mul128(a.n,b.d)<mul128(b.n,a.d);
}
u128 gcd128(u128 a,u128 b) {
    while (b) { const u128 c=a%b; a=b; b=c; }
    return a;
}
std::pair<u128,u128> norm(Rat x) {
    const u128 g=gcd128(x.n,x.d);
    return {x.n/g,x.d/g};
}
void lower(Rat& a,Rat b) {
    if (less(b,a)) a=b;
}

V read_v() {
    V p;
    if (!(std::cin>>p.x>>p.y>>p.z)) throw std::runtime_error("point record");
    for (i64 x : {p.x,p.y,p.z}) {
        if (x<0 || x>kCoordinateMax) throw std::runtime_error("coordinate domain");
    }
    return p;
}
V primitive(V p) {
    const i64 g=std::gcd(std::gcd(std::abs(p.x),std::abs(p.y)),std::abs(p.z));
    if (g<=0) throw std::logic_error("zero supporting normal");
    return {p.x/g,p.y/g,p.z/g};
}
struct Edge {
    V a,u;
    i128 g;
};
struct Tri {
    V a,u,v,n;
    i128 guu,guv,gvv,det;
};
struct Cut {
    V n;
    i128 offset;
};

struct Palette {
    const std::vector<V> p;
    std::vector<Edge> edges;
    std::vector<Tri> tris;
    std::vector<Cut> cuts;
    int dim=0;
    V line{},plane{};
    i128 line_lo=0,line_hi=0;

    explicit Palette(std::vector<V> p_) : p(std::move(p_)) {
        const int n=int(p.size());
        for (V q:p) {
            if (!(q-p[0]).empty()) { line=q-p[0]; dim=1; break; }
        }
        if (dim==1) {
            for (V q:p) {
                if (!(plane=cross(line,q-p[0])).empty()) { dim=2; break; }
            }
        }
        if (dim==2) {
            for (V q:p) if (dot(plane,q-p[0])!=0) { dim=3; break; }
        }
        if (dim==1) {
            for (V q:p) {
                const i128 x=dot(line,q-p[0]);
                line_lo=std::min(line_lo,x);
                line_hi=std::max(line_hi,x);
            }
        }

        std::set<std::tuple<i64,i64,i64,i128>> seen;
        // Orient so that the hull lies in n*x <= offset. A supporting
        // triangle of a full-dimensional hull, or an edge of a planar hull.
        auto add_cut=[&](V a,V raw) {
            V nrm=primitive(raw);
            i128 offset=dot(nrm,a);
            bool pos=false,neg=false;
            for(V q:p) {
                const i128 v=dot(nrm,q)-offset;
                pos|=v>0; neg|=v<0;
                if(pos && neg) return;
            }
            if (!pos && !neg) throw std::logic_error("rank/support mismatch");
            if (pos) { nrm=-nrm; offset=-offset; }
            if (seen.emplace(nrm.x,nrm.y,nrm.z,offset).second)
                cuts.push_back({nrm,offset});
        };
        for (int i=0;i<n;++i) for (int j=i+1;j<n;++j) {
            const V a=p[i],u=p[j]-a;
            if (!u.empty()) {
                edges.push_back({a,u,dot(u,u)});
                if (dim==2) add_cut(a,cross(u,plane));
            }
            for (int k=j+1;k<n;++k) {
                const V v=p[k]-a, normal=cross(u,v);
                if (normal.empty()) continue;
                const i128 guu=dot(u,u),guv=dot(u,v),gvv=dot(v,v);
                const i128 det=guu*gvv-guv*guv;
                if (det<=0 || det!=dot(normal,normal))
                    throw std::logic_error("Gram determinant");
                tris.push_back({a,u,v,normal,guu,guv,gvv,det});
                if (dim==3) add_cut(a,normal);
            }
        }
        if ((dim==2 && cuts.size()<3) || (dim==3 && cuts.size()<4))
            throw std::logic_error("not enough hull supporting cuts");
    }

    // I/B/O are relative interior, relative boundary, and exterior.
    // The carrier and dimension are explicit: relative interior in rank 0
    // or 1/2 does NOT mean interior in ambient 3-space.
    char classify(V y) const {
        const V z=y-p[0];
        if (dim==0) return z.empty()?'I':'O';
        if (dim==1) {
            if(!cross(z,line).empty()) return 'O';
            const i128 b=dot(line,z);
            if (b<line_lo || b>line_hi) return 'O';
            return b==line_lo || b==line_hi ? 'B' : 'I';
        }
        if (dim==2 && dot(plane,z)!=0) return 'O';
        bool boundary=false;
        for (const Cut& c:cuts) {
            const i128 d=dot(c.n,y)-c.offset;
            if (d>0) return 'O';
            boundary|=(d==0);
        }
        return boundary?'B':'I';
    }

    Rat distance3(V y) const {
        Rat ans{u128(dot(y-p[0],y-p[0])),1};
        for (V a:p) {
            if (!ans.n) break;
            const V z=y-a;
            lower(ans,{u128(dot(z,z)),1});
        }
        for (const Edge& e:edges) {
            if (!ans.n) break;
            const V z=y-e.a;
            const i128 h=dot(z,e.u);
            if (h<=0 || h>=e.g) continue;  // endpoints already visited
            const i128 n=dot(z,z)*e.g-h*h;
            if (n<0) throw std::logic_error("segment projection distance");
            lower(ans,{u128(n),u128(e.g)});
        }
        for (const Tri& t:tris) {
            if (!ans.n) break;
            const V z=y-t.a;
            const Rat plane_bound{sq(dot(t.n,z)),u128(t.det)};
            if (!less(plane_bound,ans)) continue; // for min distance only
            const i128 h0=dot(z,t.u),h1=dot(z,t.v);
            const i128 b=t.gvv*h0-t.guv*h1, c=t.guu*h1-t.guv*h0;
            if (b>=0 && c>=0 && b+c<=t.det) ans=plane_bound;
        }
        return ans;
    }
    struct Result { char where; Rat three,four; };
    Result get(V y) const {
        const char w=classify(y);
        const Rat x=distance3(y);
        if ((w=='B' || (w=='I' && dim<3)) && x.n!=0)
            throw std::logic_error("hull location contradicts 3-support distance");
        if (w=='O' && x.n==0)
            throw std::logic_error("external target has zero distance");
        // The nearest hull point for an exterior target lies on a proper
        // face; that point is representable by at most three input colors.
        const Rat four=(w=='O'?x:Rat{});
        return {w,x,four};
    }
};

u128 isqrt(u128 x) {
    // lo^2 <= x, and hi > sqrt(x); hi may be 2^64 but mid never is.
    u128 lo=0, hi=u128(1)<<64;
    while (hi-lo>1) {
        const u128 mid=lo+((hi-lo)>>1);
        if (mid*mid<=x) lo=mid;
        else hi=mid;
    }
    return lo;
}
struct Band {
    u128 lo=0,hi=0;
    bool hi_open=false;
    struct Root { u128 floor; bool open; };
    static Root enclose(Rat r,u64 L) {
        if (!r.n) return {0,false};
        const W256 scaled=mul128(r.n,u128(L)*L);
        const u128 root=isqrt(divide128(scaled,r.d));
        return {root,mul128(root*root,r.d)!=scaled};
    }
    void add(Root r) {
        lo+=r.floor;
        hi+=r.floor+unsigned(r.open);
        hi_open|=r.open;
    }
    std::pair<u128,u128> rounded(u64 L) const {
        // Physical length has an extra 10^5 from the coordinates;
        // the official math rounds 10^4 * sum of *unscaled* lengths.
        // Sum first. At an exact half, round up. An open upper half
        // cannot attain the next integer. All numerators here are integral.
        const u128 shift=u128(5)*L, scale=u128(10)*L;
        const u128 q0=(lo+shift)/scale;
        const u128 q1=(hi+shift-unsigned(hi_open))/scale;
        if (q0>q1) throw std::logic_error("empty rounding enclosure");
        return {q0,q1};
    }
    void emit(std::ostream& out,u64 scale) const {
        const auto [a,b]=rounded(scale);
        out << ' ' << dec(a) << ' ' << dec(b) << ' ' << dec(lo)
            << ' ' << dec(hi) << ' ' << int(hi_open);
    }
};

void arithmetic_check() {
    const u128 a=(u128(1)<<103)-3, b=(u128(1)<<69)+1;
    if (!less({a,b},{a+1,b}) || less({a+1,b},{a,b}) ||
        !less({a,b+1},{a+1,b}) || less({a+1,b},{a,b+1}) ||
        less({a,b},{2*a,2*b}) || less({2*a,2*b},{a,b}))
        throw std::logic_error("wide rational comparisons");
    const u128 max=~u128(0);
    if (mul128(max,max)!=W256{max-1,1} || mul128(max,2)!=W256{1,max-1} ||
        mul128(u128(1)<<127,2)!=W256{1,0} || divide128({max-1,1},max)!=max ||
        divide128({1,100},7)!=((max/7)+(max%7+101)/7))
        throw std::logic_error("wide integer extremes");
    // A division case with a nonzero remainder and a carry across bit 127.
    // The product fits in 256 bits and +5 cannot overflow its low half here.
    const u128 q=max-37,d=max-13;
    W256 n=mul128(q,d);
    if (n.lo>max-5) throw std::logic_error("bad division fixture");
    n.lo+=5;
    if (divide128(n,d)!=q) throw std::logic_error("wide division remainder");
    if (isqrt(max) != (u128(1)<<64)-1 || isqrt(0)!=0 || isqrt(2)!=1)
        throw std::logic_error("root extremes");
}
u128 read_uint128() {
    std::string s;
    if (!(std::cin>>s) || s.empty() || s.size()>39)
        throw std::runtime_error("u128 fixture token");
    u128 x=0;
    for (char c:s) {
        if (c<'0' || c>'9') throw std::runtime_error("u128 fixture digit");
        const unsigned digit=unsigned(c-'0');
        if (x>((~u128(0))-digit)/10) throw std::runtime_error("u128 fixture overflow");
        x=10*x+digit;
    }
    return x;
}

void arithmetic_stream(int n) {
    if (n<1 || n>8192) throw std::runtime_error("arithmetic fixture length");
    for (int i=0;i<n;++i) {
        char op='?';
        if (!(std::cin>>op)) throw std::runtime_error("arithmetic fixture opcode");
        if (op=='M') {
            const u128 a=read_uint128(),b=read_uint128();
            const auto [hi,lo]=mul128(a,b);
            std::cout << "M " << dec(hi) << ' ' << dec(lo) << '\n';
        } else if (op=='D') {
            const W256 a{read_uint128(),read_uint128()};
            const u128 d=read_uint128();
            try {
                const u128 q=divide128(a,d);
                std::cout << "D " << dec(q) << '\n';
            } catch (const std::logic_error&) {
                std::cout << "D REJECT_DIVISION_DOMAIN\n";
            }
        } else if (op=='C') {
            const Rat a{read_uint128(),read_uint128()},b{read_uint128(),read_uint128()};
            if (!a.d || !b.d) std::cout << "C REJECT_DENOMINATOR\n";
            else std::cout << "C " << (less(a,b)?-1:less(b,a)?1:0) << '\n';
        } else if (op=='R') {
            std::cout << "R " << dec(isqrt(read_uint128())) << '\n';
        } else {
            throw std::runtime_error("unknown arithmetic fixture opcode");
        }
    }
}
} // namespace

int main() try {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    arithmetic_check();
    std::string tag;
    int cases=-1;
    if (!(std::cin>>tag>>cases)) throw std::runtime_error("fixture header");
    if (tag=="SUPPORT34_ARITH_V1") {
        arithmetic_stream(cases);
        std::string extra;
        if (std::cin>>extra) throw std::runtime_error("unexpected trailing data");
        return 0;
    }
    if (tag!="SUPPORT34_SYNTHETIC_V1" || cases<1 || cases>256)
        throw std::runtime_error("fixture header");
    std::set<std::string> names;
    for (int i=0;i<cases;++i) {
        std::string name;
        int k=0,h=0;
        u64 scale=0;
        if (!(std::cin>>name>>k>>h>>scale) ||
             !names.insert(name).second || k<1 || k>20 || h<1 || h>1'000 ||
             scale==0 || scale>kRootScaleMax) throw std::runtime_error("case header");
        std::vector<V> p;
        for (int j=0;j<k;++j) p.push_back(read_v());
        const Palette palette(std::move(p));
        std::array<int,3> n{};
        int need_four=0;
        Band b3,b4;
        for(int j=0;j<h;++j) {
            const auto [w,a,b]=palette.get(read_v());
            ++n[w=='I'?0:w=='B'?1:2];
            if (a.n>0 && b.n==0) ++need_four;
            const auto root=Band::enclose(a,scale);
            b3.add(root);
            // The four-support bound is either the same root or exactly 0.
            if (b.n) b4.add(root);
            const auto [n3,d3]=norm(a);
            const auto [n4,d4]=norm(b);
            std::cout << "R " << name << ' ' << j << ' ' << w << ' '
                      << dec(n3) << ' ' << dec(d3) << ' ' << dec(n4) << ' ' << dec(d4) << '\n';
        }
        std::cout << "C " << name << ' ' << palette.dim << ' ' << h << ' '
                  << n[0] << ' ' << n[1] << ' ' << n[2] << ' ' << need_four;
        b3.emit(std::cout,scale); b4.emit(std::cout,scale);
        std::cout << '\n';
    }
    std::string extra;
    if (std::cin>>extra) throw std::runtime_error("unexpected trailing data");
    return 0;
} catch (const std::exception& ex) {
    std::cerr << "support34: " << ex.what() << '\n';
    return 2;
}
