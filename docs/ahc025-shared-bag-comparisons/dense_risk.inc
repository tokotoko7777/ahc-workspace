#ifndef H25_DENSE
#define H25_DENSE 0
#endif

namespace dense25{
using namespace std;
using cert::Set;
struct RankNode {Set p;int64_t risk,near; auto operator<=>(const RankNode&)const=default;};
template<bool Incremental>
vector<RankNode> generate(const vector<int>& ids,const Balancer& b,const Moments& m){
    const int n=ids.size();assert(n<=15);
    array<int64_t,15> mu{},v{};
    array<array<int64_t,15>,15> C{};
    int64_t sum0=0,variance0=0;
    for(int i=0;i<n;++i){
        mu[i]=llround(b.w[ids[i]]*1.e6);sum0-=mu[i];
        for(int j=0;j<n;++j){
            C[i][j]=llround((m.C[ids[i]][ids[j]]+m.C[ids[j]][ids[i]])*.5e9);
            v[i]-=C[i][j];
        }
        variance0-=v[i];
    }
    int64_t sum=sum0,vr=variance0;
    unsigned last=0;
    vector<RankNode> out;out.reserve(1u<<(n-1));
    Set a;
    for(unsigned k=1;k<(1u<<(n-1));++k){
        const unsigned mask=k^(k>>1),dif=mask^last;last=mask;const int bit=countr_zero(dif);
        const int z=(mask>>bit&1)?2:-2;
        sum+=z*mu[bit];
        if(z>0)a.add(ids[bit]);else a=a.cut(Set::one(ids[bit]));
        if constexpr(Incremental){
            vr+=2*z*v[bit]+z*z*C[bit][bit];
            for(int j=0;j<n;++j)v[j]+=z*C[j][bit];
        }else{
            vr=0;
            for(int i=0;i<n;++i)for(int j=0;j<n;++j)
                vr+=((mask>>i&1)==(mask>>j&1)?1:-1)*C[i][j];
        }
        const int64_t near=abs(sum),risk=sum*sum/1000+max<int64_t>(0,vr);
        out.push_back({a,risk,near});
    }
    return out;
}
} // namespace dense25
