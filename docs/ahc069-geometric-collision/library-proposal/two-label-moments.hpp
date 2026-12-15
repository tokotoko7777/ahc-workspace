#ifndef AHC_TWO_LABEL_MOMENTS_HPP
#define AHC_TWO_LABEL_MOMENTS_HPP
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
namespace ahc {
// For IDs in [0,999] with at most 150 observations, m[k] is the
// sum of x^k for k=0..4. Return -1 for >2 distinct labels, 0..2
// otherwise, and write distinct labels (in increasing order).
inline int two_label_moments(const std::array<std::int64_t,5>& m,std::array<int,2>& result){
   const auto [n,a,b,c,f]=m;
   assert(0<=n&&n<=150);
   if(!n)return 0;
   const auto det=n*b-a*a;
   if(!det){result[0]=a/n;return 1;}
   const auto t=n*c-a*b;
   if(t%det)return -1;
   const auto s=t/det,p0=s*a-b;
   if(p0%n||s<0||s>=2000)return -1;
   const auto p=p0/n,D=s*s-4*p;
   if(p<0||D<=0)return -1;
   const auto r=std::llround(std::sqrt(double(D)));
   if(r*r!=D||((s+r)&1))return -1;
   const int x=(s-r)/2,y=(s+r)/2;
   if(x<0||y>=1000)return -1;
   if(f-2*s*c+(s*s+2*p)*b-2*s*p*a+n*p*p!=0)return -1;
   result={x,y};return 2;
}
}
#endif
