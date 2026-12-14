#define AHC027_UNIT
#include "splice.cpp"
using namespace sweep;

std::optional<I> linear_sum(const std::vector<int>& r,const std::vector<int>& d){
    CyclicVisitEnergy ref(d.size());
    auto total=ref.numerator(std::span(r).first(r.size()-1),d);
    if(!total)return std::nullopt;
    return *total;
}

std::optional<I> direct(const std::vector<int>& r,const std::vector<int>& d){
    const int l=r.size()-1,m=d.size();
    std::vector<I> age(m);
    std::vector<bool> seen(m);
    I n=0;
    for(int i=0;i<2*l;++i){
        const int v=r[i%l];seen[v]=true;
        for(int z=0;z<m;++z){
            if(z==v)age[z]=0;
            else age[z]+=d[z];
            if(i>=l)n+=age[z];
        }
    }
    if(find(seen.begin(),seen.end(),false)!=seen.end())return nullopt;
    return n;
}

int main(){
    std::mt19937 rng(2703412);
    int edit_tests=0,removed=0,added=0,changed=0,loss=0,wide=0,tails=0,kept=0;
    for(int k=0;k<900;++k){
        const int m=2+rng()%25;
        std::vector<int> d(m),r;
        for(int& x:d)x=1+rng()%1000;
        for(int v=1;v<m;++v)r.push_back(v);
        for(int j=0,n=rng()%180;j<n;++j)r.push_back(rng()%m);
        std::shuffle(r.begin(),r.end(),rng);
        r.insert(r.begin(),0);r.push_back(0);
        Seam s(d);
        I old=s.refresh(r);
        assert(direct(r,d)==old);
        Edit e;
        for(int q=0;q<240;++q) {
            const int l=r.size()-1;
            const int a=e.a=1+rng()%l;
            const int b=e.b=a+rng()%(l-a+1),nr=rng()%49;
            e.mid.clear();
            if(q%9==0){
                e.mid.assign(r.begin()+a,r.begin()+b);
                std::reverse(e.mid.begin(),e.mid.end());
            }else if(q%9!=1){
                for(int j=0;j<nr;++j)e.mid.push_back(rng()%m);
            }
            std::vector<int> alt=r;
            e.apply(alt);
            const auto got=s.trial(old,a,b,e.mid);
            const auto want=linear_sum(alt,d);
            if(q%37==0)assert(want==direct(alt,d));
            assert(got==want);
            ++edit_tests;removed+=e.diff()<0;added+=e.diff()>0;changed+=e.diff()==0;
            loss+=!got;wide+=nr+b-a>160;tails+=b==l;
            if(got&&q%4==0){
                r.swap(alt);old=s.refresh(r);
                assert(old==*got);
                ++kept;
            }
        }
    }
    // Every visit to cell 1 lies inside the removed section. If also inserted,
    // the new cyclic component is legal and must use its new cycle length.
    std::vector<int> d={1,230,6}, r={0,1,1,2,0};
    Seam seam(d);
    const auto old=seam.refresh(r);
    std::vector<int> missing,replace={1}, alt={0,1,2,0};
    assert(!seam.trial(old,1,3,missing));
    assert(seam.trial(old,1,3,replace)==direct(alt,d));
    // Integer comparison of actual ratio deliberately contradicts numerator only.
    assert(better(999,10,800,8));
    std::cout<<"MATCH "<<edit_tests<<" shrink="<<removed<<" grow="<<added<<" same="<<changed
             <<" lost_visit="<<loss<<" wide_workload="<<wide<<" edits_until_cycle_end="<<tails
             <<" successive_mutations="<<kept<<"\n";
}
