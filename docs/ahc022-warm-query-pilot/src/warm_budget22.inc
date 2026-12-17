#ifndef AHC022_WARM_BUDGET
#define AHC022_WARM_BUDGET 0
#endif
static_assert(0<=AHC022_WARM_BUDGET && AHC022_WARM_BUDGET<=3);
static_assert(!AHC022_WARM_BUDGET || !AHC022_WARM_DESIGN);
namespace warm_budget22 {
struct Pick {
    std::vector<int> offsets;
    int candidates=1;
    double base=0.,opt=0.;
};
static Pick choose(const std::vector<int>& old,const std::vector<std::pair<int,int>>& off,
                   const std::vector<std::array<uint8_t,32>>& sig,
                   const std::vector<unsigned>& code,
                   const Levels& levels,int delta,int s,bool binary){
    Pick out{old};
    const int d=int(off.size()),k=int(old.size()),n=int(sig.size());
    if(k==0 || k>d || n<=1 || d>=32)return out;
    std::vector<int> prices;
    for(auto [y,x]:off)prices.push_back(10+std::abs(y)+std::abs(x));
    auto sorted=prices;
    std::sort(sorted.begin(),sorted.end());
    int price=0;
    unsigned have=0;
    for(int b:old){price+=prices[b];have|=1u<<b;}
    if(std::popcount(have)!=k || price!=std::accumulate(sorted.begin(),sorted.begin()+k,0))
        return out;
    const int edge=sorted[k-1];
    std::vector<int> common,tied;
    unsigned original=0;
    for(int b=0;b<d;++b){
        if(prices[b]<edge)common.push_back(b);
        if(prices[b]==edge){
            if(have>>b&1u)original|=1u<<tied.size();
            tied.push_back(b);
        }
    }
    const int w=int(tied.size()),remain=k-int(common.size());
    if(w>8 || remain<=0 || remain==w)return out;
    assert(std::popcount(original)==remain);
    const int left=w/2,right=w-left,split=(1<<left)-1;
    std::vector<unsigned> masks;
    for(unsigned m=0;m<(1u<<w);++m)if(std::popcount(m)==remain)masks.push_back(m);
    std::sort(masks.begin(),masks.end(),[](unsigned a,unsigned b){
        const unsigned h=a^b;
        return h && (a&(h&-h));
    });
    out.candidates=int(masks.size());
    const int orig=int(std::find(masks.begin(),masks.end(),original)-masks.begin());
    assert(orig<out.candidates && out.candidates<=70);
    std::array<double,70> score{};
    std::array<std::array<double,Levels::K>,Levels::K> rho{};
    if(!binary){
        for(int a=0;a<levels.k;++a)for(int b=0;b<levels.k;++b)
            rho[a][b]=std::exp(-2.*levels.distance[a][b]);
    }
    double diff_rho=1.;
    if(binary){
        double bc=0.;
        for(int z=0;z<=1000;++z){
            const double a=rounded_clipped_normal_logmass(z,500-delta,s,0,1000);
            const double b=rounded_clipped_normal_logmass(z,500+delta,s,0,1000);
            bc+=std::exp(.5*(a+b));
        }
        bc=std::clamp(bc,0.,1.);
        diff_rho=bc*bc;
    }
    std::array<int,70> lm{},rm{};
    for(int c=0;c<out.candidates;++c){lm[c]=masks[c]&split;rm[c]=masks[c]>>left;}
    for(int i=0;i<n;++i)for(int j=0;j<i;++j){
        const unsigned dif=code[i]^code[j];
        auto r=[&](int b){return binary ? ((dif>>b&1u)?diff_rho:1.) :
                                           rho[sig[i][b]][sig[j][b]];};
        double g=1.;
        for(int b:common)g*=r(b);
        std::array<double,8> v{};
        for(int b=0;b<w;++b)v[b]=r(tied[b]);
        std::array<double,16> lo{},hi{};
        lo[0]=g;hi[0]=1.;
        for(unsigned m=1;m<(1u<<left);++m)lo[m]=lo[m&(m-1)]*v[std::countr_zero(m)];
        for(unsigned m=1;m<(1u<<right);++m)hi[m]=hi[m&(m-1)]*v[left+std::countr_zero(m)];
        for(int c=0;c<out.candidates;++c)score[c]+=lo[lm[c]]*hi[rm[c]];
    }
    out.base=out.opt=score[orig];
    const double eps=1e-12*std::max(1.,out.base);
    const double optimum=*std::min_element(score.begin(),score.begin()+out.candidates);
    if(!(optimum+eps<out.base))return out;
    int best=-1,changes=1000;
    for(int c=0;c<out.candidates;++c)if(score[c]<=optimum+eps){
        const int x=std::popcount(masks[c]^original);
        if(x<changes)changes=x,best=c;
    }
    assert(best>=0 && score[best]<out.base);
    out.opt=score[best];
    out.offsets=common;
    for(int a=0;a<w;++a)if(masks[best]>>a&1u)out.offsets.push_back(tied[a]);
    std::sort(out.offsets.begin(),out.offsets.end());
    assert(int(out.offsets.size())==k);
    assert(std::accumulate(out.offsets.begin(),out.offsets.end(),0,
                          [&](int v,int b){return v+prices[b];})==price);
    return out;
}
} // namespace warm_budget22
