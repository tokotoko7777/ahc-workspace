#include "quadrature_two117.hpp"
#include <cassert>
#include <iostream>
#include <random>
#include <iomanip>
#include <vector>
int main(){
    using ahc_workbench::weighted_quadrature2;
    std::mt19937_64 gen(11713764898);
    long double peak=0,ex=0;
    for(int i=0;i<22000;++i){
        std::array<long double,51>a{},w{},live{};
        for(int j=0;j<51;++j){
            a[j]=.1L+.4L*j/50;
            if(i%7==0)a[j]=.1L+1e-9L*j/50;
            const int bias=i%9?i%8:80;
            w[j]=std::exp(bias*(i%2?a[j]:-a[j]))*(.1L+(gen()%1000)/1000.L);
            if(i%11==0&&j%2)w[j]=0;
            if(i%100==0)w[j]=j==9?1:0;
        }
        auto b=weighted_quadrature2(a.data(),w.data(),a.size()); assert(b&&b->size==(i%100==0?1:2));
        for(int d=0;d<4;++d){
            long double sum=0,wt=0,x=0;
            for(int j=0;j<51;++j){sum+=w[j]*std::pow(a[j],d);wt+=w[j];}
            for(int j=0;j<b->size;++j)x+=b->weight[j]*std::pow(b->x[j],d);
            peak=std::max(peak,std::abs(sum/wt-x));
            assert(std::abs(sum/wt-x)<1e-16L);
        }
        long double total=0;
        for(auto x:w)total+=x;
        for(int j=0;j<51;++j)live[j]=w[j]/total;
        auto s=b->weight;
        for(int d=0;d<3;++d){
            long double ma=0,mb=0;
            for(int j=0;j<51;++j)ma+=live[j]*a[j];
            for(int j=0;j<b->size;++j)mb+=s[j]*b->x[j];
            ex=std::max(ex,std::abs(ma-mb));assert(std::abs(ma-mb)<1e-16L);
            if(d==2)break;
            const auto u=(gen()%999+1)/1000.L,v=(gen()%999)/1000.L;
            long double za=0,zb=0;
            for(int j=0;j<51;++j)za+=live[j]*=a[j]*u+(1-a[j])*v;
            for(int j=0;j<b->size;++j)zb+=s[j]*=b->x[j]*u+(1-b->x[j])*v;
            for(int j=0;j<51;++j)live[j]=live[j]/za*.99L+.01L*w[j]/total;
            for(int j=0;j<b->size;++j)s[j]=s[j]/zb*.99L+.01L*b->weight[j];
        }
    }
    const std::array<double,2> v={1,3},z={0,0},f={0,-2},o={1,1},invalid={1,std::numeric_limits<double>::infinity()};
    assert(!weighted_quadrature2(v.data(),z.data(),2)&&!weighted_quadrature2(v.data(),f.data(),2)&&
          !weighted_quadrature2(invalid.data(),o.data(),2)&&(!weighted_quadrature2<double,double>(nullptr,nullptr,0)));
    const auto pair=weighted_quadrature2(v.data(),o.data(),2);
    assert(pair&&pair->x[0]==1&&pair->x[1]==3);
    // 4th moment is intentionally NOT exact: three equal atoms at -1,0,1.
    const std::array<double,3> sym={-1,0,1},equal={1,1,1};
    const auto g=weighted_quadrature2(sym.data(),equal.data(),3);
    assert(g && g->size==2);
    long double fourth=0;
    for(int j=0;j<g->size;++j)fourth+=g->weight[j]*std::pow(g->x[j],4);
    assert(std::abs(fourth-4.L/9)<1e-16L && std::abs(fourth-2.L/3)>.2L);
    const auto ignored=weighted_quadrature2(invalid.data(),z.data(),2);
    assert(!ignored);
    const auto good_after_zero=weighted_quadrature2(invalid.data(),std::array{1,0}.data(),2);
    assert(good_after_zero && good_after_zero->size==1 && good_after_zero->x[0]==1);
    std::cout<<std::setprecision(15)<<"22000 measures, 88000 moments, 66000 public predictive means; max moment "<<peak<<" max Bayes "<<ex<<'\n';
}
