#pragma once
// Source: https://github.com/tokotoko7777/ahc-workspace
// Exact weighted monotone matching. Plant window lower bounds P are
// represented by slots[P]; a job at S can use one compatible P<=S.
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#if defined(__SSE2__) && !defined(AHC23_FORCE_SCALAR_STOCK)
#include <emmintrin.h>
#endif
namespace monotone_stock {
template<int Q> struct Scan {
    std::array<std::int16_t,Q> prefix{};
    int full=0;
    bool small=true;
    // stock[1..d-1] are nonnegative. Weighted total <= INT_MAX.
    void load(int d,const int* stock) {
        assert(1<=d&&d<Q);
        int seen=0;
        full=0;
        for(int p=1;p<d;++p){
            const int n=stock[p]; assert(n>=0);
            seen+=n;
            full+=n*(d-p+1);
            prefix[p]=static_cast<std::int16_t>(std::min(32767,seen));
        }
        small=seen<=32767;
    }
    // capacity_bound is any verified upper bound on sum(slots[1..d-1]).
    // For calendar rows it is the total number of plantable fields.
    int value(int d,const int* stock,const std::uint16_t* slots,int capacity_bound)const {
        assert(1<=d&&d<Q&&capacity_bound>=0);
#if defined(__SSE2__) && !defined(AHC23_FORCE_SCALAR_STOCK)
        if(small&&capacity_bound<=32767&&d>8){
            const __m128i ones=_mm_set1_epi16(1);
            __m128i parts=_mm_setzero_si128();
            int carry=0,largest=0,i=1;
            for(;i+7<d;i+=8){
                __m128i b=_mm_loadu_si128(reinterpret_cast<const __m128i*>(slots+i));
                b=_mm_add_epi16(b,_mm_slli_si128(b,2));
                b=_mm_add_epi16(b,_mm_slli_si128(b,4));
                b=_mm_add_epi16(b,_mm_slli_si128(b,8));
                b=_mm_add_epi16(b,_mm_set1_epi16(static_cast<std::int16_t>(carry)));
                carry=_mm_extract_epi16(b,7);
                const __m128i a=_mm_loadu_si128(reinterpret_cast<const __m128i*>(prefix.data()+i));
                __m128i u=_mm_max_epi16(_mm_set1_epi16(static_cast<std::int16_t>(largest)),_mm_sub_epi16(a,b));
                u=_mm_max_epi16(u,_mm_slli_si128(u,2));
                u=_mm_max_epi16(u,_mm_slli_si128(u,4));
                u=_mm_max_epi16(u,_mm_slli_si128(u,8));
                largest=_mm_extract_epi16(u,7);
                parts=_mm_add_epi32(parts,_mm_madd_epi16(u,ones));
            }
            parts=_mm_add_epi32(parts,_mm_srli_si128(parts,8));
            parts=_mm_add_epi32(parts,_mm_srli_si128(parts,4));
            int lost=_mm_cvtsi128_si32(parts);
            for(;i<d;++i){
                carry+=slots[i]; largest=std::max(largest,prefix[i]-carry); lost+=largest;
            }
            return full-lost-largest;
        }
#endif
        int avail=0,ans=0;
        for(int p=1;p<d;++p){
            avail+=slots[p];
            int used=std::min(avail,stock[p]);
            avail-=used; ans+=used*(d-p+1);
        }
        return ans;
    }
};
} // namespace monotone_stock
