#ifndef AHC_MASKED_WEIGHTED_INTERVALS_HPP
#define AHC_MASKED_WEIGHTED_INTERVALS_HPP
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <limits>
#include "weighted_axis_intervals.hpp"
// Preserve original sorted-event spans exactly, including boundaries whose
// net increment is zero. A two-level touched bitmask replaces sorting when
// the integer span including sentinel fits 4096 slots. Same float sample
// and fallback when the span is wider.
namespace ahc_masked_weighted_intervals {
class Scratch {
    weighted_axis_intervals::Scratch original;
    std::array<std::uint64_t,64> words;
    std::array<int,4096> delta;
    std::uint64_t active=0;
    int lo=0,hi=-1;
    bool bounded=false;
    inline void point(int x,int d){
        const unsigned k=x-lo,j=k>>6;
        const std::uint64_t bit=UINT64_C(1)<<j;
        const std::uint64_t pos=UINT64_C(1)<<(k&63u);
        if(!(active&bit)){active|=bit;words[j]=0;}
        if(!(words[j]&pos)){words[j]|=pos;delta[k]=d;}
        else delta[k]+=d;
    }
public:
    explicit Scratch(double beta):original(beta){}
    void reset(int a,int b){
        assert(a<=b&&b<std::numeric_limits<int>::max());
        assert(std::int64_t(b)-a+1<=std::numeric_limits<int>::max());
        lo=a;hi=b;
        bounded=std::int64_t(b)-a+2<=4096;
        active=0;
        if(!bounded)original.clear();
    }
    void add(int a,int b){
        assert(lo<=a&&a<=b&&b<=hi);
        if(bounded){point(a,1);point(b+1,-1);}
        else original.add(a,b);
    }
    void prepare(){
        if(!bounded){original.prepare(lo,hi);return;}
        point(lo,0);point(hi+1,0);
        original.spans.clear();
        int old=lo,value=0;
        for(std::uint64_t a=active;a;a&=a-1){
            const unsigned j=std::countr_zero(a);
            for(std::uint64_t bits=words[j];bits;bits&=bits-1){
                const unsigned k=64*j+std::countr_zero(bits);
                const int x=lo+int(k);
                if(x>old)original.spans.push_back({old,x-old,value});
                value+=delta[k];old=x;assert(value>=0);
            }
        }
        assert(value==0&&old==hi+1&&!original.spans.empty());
    }
    int sample(double r){return original.sample(r);}
    const std::vector<weighted_axis_intervals::Span>& spans()const{return original.spans;}
    bool fast()const{return bounded;}
};
}
#endif
