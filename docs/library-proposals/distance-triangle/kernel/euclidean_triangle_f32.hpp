#pragma once
#include <array>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <limits>
#include <span>
#include <vector>
#if defined(__SSE2__) && !defined(__FMA__) && !defined(__FAST_MATH__)
#include <emmintrin.h>
#define AHC_TRIANGLE_F32_SSE2 1
#endif
namespace ahc_triangle_f32 {
// Contract: finite float points, finite squared distances and finite existing
// accumulators; no fast-math for strict semantics. row_major may not overlap
// points. Entries (i,j) with i<j receive one positive-length add; diagonal,
// lower triangle, and row padding are never touched. For repeated calls the
// per-cell addition order is exactly the order of the calls.
using Point=std::array<float,2>;
inline bool valid_shape(std::size_t n,std::size_t stride,std::size_t cells) noexcept {
    if(n<=1)return true; // nothing writable
    return stride>=n &&
           stride<=(std::numeric_limits<std::size_t>::max()-n)/(n-1) &&
           (n-1)*stride+n<=cells;
}
inline void add_scalar(std::span<const Point> point,std::size_t stride,std::span<float> row_major) {
    const auto n=point.size();
    assert(valid_shape(n,stride,row_major.size()));
    if(n<=1)return;
    for(std::size_t i=0;i+1<n;++i){
        const auto [x,y]=point[i];
        auto* row=row_major.data()+i*stride;
        for(std::size_t j=i+1;j<n;++j){
            const float dx=x-point[j][0],dy=y-point[j][1];
            row[j]+=std::sqrt(dx*dx+dy*dy);
        }
    }
}
class Workspace {
    std::vector<float> x_,y_;
public:
    explicit Workspace(std::size_t n=0):x_(n),y_(n){}
    template<bool Vector=true>
    void add(std::span<const Point> point,std::size_t stride,std::span<float> row_major) {
        const auto n=point.size();
        assert(valid_shape(n,stride,row_major.size()));
        if(n<=1)return;
        x_.resize(n);y_.resize(n);
        for(std::size_t i=0;i<n;++i){x_[i]=point[i][0];y_[i]=point[i][1];}
        const auto* x=x_.data();const auto* y=y_.data();
        for(std::size_t i=0;i+1<n;++i){
            auto* row=row_major.data()+i*stride;std::size_t j=i+1;
#if AHC_TRIANGLE_F32_SSE2
            if constexpr(Vector){
                const auto xi=_mm_set1_ps(x[i]),yi=_mm_set1_ps(y[i]);
                for(;n-j>=4;j+=4){
                    const auto dx=_mm_sub_ps(xi,_mm_loadu_ps(x+j));
                    const auto dy=_mm_sub_ps(yi,_mm_loadu_ps(y+j));
                    const auto ss=_mm_add_ps(_mm_mul_ps(dx,dx),_mm_mul_ps(dy,dy));
                    const auto d=_mm_sqrt_ps(ss);
                    _mm_storeu_ps(row+j,_mm_add_ps(_mm_loadu_ps(row+j),d));
                }
            }
#endif
            for(;j<n;++j){
                const float dx=x[i]-x[j],dy=y[i]-y[j];
                row[j]+=std::sqrt(dx*dx+dy*dy);
            }
        }
    }
    void add_fast(std::span<const Point> point,std::size_t stride,std::span<float> row_major){
#if AHC_TRIANGLE_F32_SSE2
        if(point.size()>=32){add<true>(point,stride,row_major);return;}
#endif
        add_scalar(point,stride,row_major);
    }
};
}
#undef AHC_TRIANGLE_F32_SSE2
