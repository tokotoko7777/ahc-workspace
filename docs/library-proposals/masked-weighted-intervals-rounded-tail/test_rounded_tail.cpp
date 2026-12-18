#include "masked-weighted-intervals.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <random>
int main(){
    const double last = std::nextafter(1.0, 0.0);
    const double before_last = std::nextafter(last, 0.0);
    for(int hi : {4,4094,4095}){
        ahc_masked_weighted_intervals::Scratch mask(8);
        weighted_axis_intervals::Scratch sort(8);
        mask.reset(0,hi);
        auto add=[&](int a,int b){mask.add(a,b);sort.add(a,b);};
        for(int i=0;i<98;++i)add(0,3);
        add(1,1);add(2,3);add(1,3);
        mask.prepare(); sort.prepare(0,hi);
        for(double u : {before_last,last}){
            assert(mask.sample(u)==3);
            assert(sort.sample(u)==3);
        }
        ahc_masked_weighted_intervals::Scratch flat(0);
        weighted_axis_intervals::Scratch flat_sorted(0);
        flat.reset(0,hi);
        flat.add(0,3);
        flat_sorted.add(0,3);
        flat.prepare(); flat_sorted.prepare(0,hi);
        for(double u : {before_last,last}){
            assert(flat.sample(u)==hi);
            assert(flat_sorted.sample(u)==hi);
        }
    }
    // Random supports, widths crossing the optimized/fallback boundary,
    // ordinary and extreme temperatures, and adjacent upper-tail doubles.
    std::mt19937 rng(43);
    unsigned checked=0;
    for(int trial=0;trial<1200;++trial){
        const int hi = trial % 3 ? 4 + int(rng()%200) : 4092+int(rng()%7);
        const double beta = double(rng()%1400);
        ahc_masked_weighted_intervals::Scratch mask(beta);
        weighted_axis_intervals::Scratch sort(beta);
        mask.reset(0,hi);
        const int count=int(rng()%350);
        for (int j=0;j<count;++j){
            int l=int(rng()%unsigned(hi+1)), r=int(rng()%unsigned(hi+1));
            if(l>r)std::swap(l,r);
            mask.add(l,r); sort.add(l,r);
        }
        mask.prepare(); sort.prepare(0,hi);
        int best=0;
        for(const auto &s:sort.spans)best=std::max(best,s.satisfaction);
        double u=1.0;
        for(int j=0;j<40;++j){
            u=std::nextafter(u,0.0);
            const int a=sort.sample(u), b=mask.sample(u);
            assert(a==b);
            bool positive=false;
            for(const auto &s:sort.spans){
                if(s.lo<=a && a-s.lo<s.length){
                    positive=sort.powers.at(best-s.satisfaction)>0.0;
                    break;
                }
            }
            assert(positive);
            ++checked;
        }
    }
    std::cout<<"rounded-tail fixture and "<<checked<<" upper-tail support checks passed\n";
}
