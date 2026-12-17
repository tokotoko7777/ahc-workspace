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
} // namespace pathdose48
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
constexpr int sufficient(int h,int k){
    // U chunks <= (K+1)m; the terminal phase term 2b-g-a <= K.
    return 2*h+2*(k+1)*h+k;
}
} // namespace k4dual48
