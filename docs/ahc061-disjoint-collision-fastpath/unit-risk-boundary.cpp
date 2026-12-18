#define AHC061_DIFFERENTIAL
#include "sparse-risk.cpp"
#include <bit>
#include <iomanip>
bool distribution_ok(const Problem::Greedy& p){
    if(!p.legal_mask||!p.mask||(p.mask&~p.legal_mask))return false;
    if(!(std::isfinite(p.random)&&std::isfinite(p.chosen)&&p.random>=0.&&p.chosen>=0.))return false;
    const double m=p.random*Problem::pop(p.legal_mask)+p.chosen*Problem::pop(p.mask);
    return p.random+p.chosen<=1.&&std::abs(m-1.)<4e-15;
}
int main(){
    Problem p;
    std::array<Problem::Greedy,8> foe{};
    const auto z=p.bit(0);
    // The actual solver supplies normalized choices; no candidate reads an
    // inactive player's cached scalars. This must hold even if they are junk.
    for(int j=1;j<8;++j){
        foe[j].legal_mask=p.bit(j);
        foe[j].mask=p.bit(j);
        foe[j].random=std::numeric_limits<double>::quiet_NaN();
        foe[j].chosen=std::numeric_limits<double>::infinity();
        assert(!distribution_ok(foe[j]));
    }
    Problem::CollisionField field{};
    for(int j=1;j<8;++j)field.add(z&foe[j].legal_mask,foe[j]);
    const auto none=field.prob(z,0),dense=p.dense_risk(foe,8,z);
    assert(std::bit_cast<uint64_t>(none.first)==std::bit_cast<uint64_t>(dense.first));
    assert(std::bit_cast<uint64_t>(none.second)==std::bit_cast<uint64_t>(dense.second));
    assert(dense.first==1.&&std::bit_cast<uint64_t>(dense.second)==0);
    long long normalized=0,dense_boundary=0,invalid=0;
    for(int legal=1;legal<=100;++legal)for(int wins=1;wins<=legal;++wins)for(int ep=0;ep<=151;++ep){
        double e=ep/151.;
        auto l=(Problem::Mask(1)<<legal)-1;
        auto w=(Problem::Mask(1)<<wins)-1;
        Problem::Greedy g{w,l,e/legal,(1.-e)/wins,0};
        assert(distribution_ok(g));++normalized;
        if(ep==0||ep==151||legal==100){
            for(int j=1;j<8;++j)foe[j]=g;
            auto N=p.dense_risk(foe,8,z);
            Problem::CollisionField Q{};
            for(int j=1;j<8;++j) Q.add(z&foe[j].legal_mask,foe[j]);
            const auto S=Q.prob(z,0);assert(S==N);
            assert(S.first>=0.&&S.second>=0.&&S.first+S.second<=1.+3e-15);
            ++dense_boundary;
        }
        if(ep==31){
            auto a=g;a.random=1.1;assert(!distribution_ok(a));++invalid;
            a=g;a.chosen=-1e-9;assert(!distribution_ok(a));++invalid;
            a=g;a.mask|=p.bit(legal);assert(!distribution_ok(a));++invalid;
        }
    }
    std::cout<<"normalized distributions "<<normalized<<" high-overlap endpoints "<<dense_boundary
             <<" rejected malformed active inputs "<<invalid<<" inactive NaN/inf gives exact (1,+0)\n";
}
