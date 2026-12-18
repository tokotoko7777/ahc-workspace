#pragma GCC optimize("O3")
#include "kernel.hpp"
#include <bit>
#include <cfenv>
#include <iostream>
#include <limits>
#include <numeric>
using namespace std;
using namespace ahc_ordinal_gradient;
bool equal(float a,float b){return bit_cast<uint32_t>(a)==bit_cast<uint32_t>(b);}
bool domain(const vector<V>& points){
    // An intentionally generous sufficient range, much larger than the
    // normalized [0,20] AHC coordinates; differences and squared sums
    // must remain finite; hidden comparisons use zero float margin.
    for(auto p:points)for(float v:p)if(!isfinite(v)||abs(v)>0x1p40f)return false;
    return true;
}
void compare_vec(const vector<V>& u,const vector<V>& v){
    assert(u.size()==v.size());
    for(unsigned i=0;i<u.size();++i)for(int j=0;j<2;++j)assert(equal(u[i][j],v[i][j]));
}
int main(){
    assert(fegetround()==FE_TONEAREST);
    const vector<E> edges{{0,1},{0,2},{1,2},{0,0}};
    const vector<E> cmp{{0,1},{2,3},{3,2},{0,1},{1,0}};
    Scratch old(3,edges.size()),lazy(3,edges.size());
    size_t tests=0,rounded_ties=0;
    for(float tiny:{0.f,numeric_limits<float>::denorm_min(),numeric_limits<float>::min(),
                    nextafterf(0x1p-12f,2.f),0x1p-11f,0x1p-10f,0x1p-6f}){
        for(float x:{0.f,1.f,2.f,4.f,0x1p30f}){
            vector<V> p{{0,0},{x,0},{x,tiny}};assert(domain(p));++tests;
            float q0=x*x+1e-10f,q1=x*x+tiny*tiny+1e-10f;
            rounded_ties+=(q1>q0&&equal(__builtin_sqrtf(q1),__builtin_sqrtf(q0)));
            old.calc(p,edges,cmp,Mode::Eager);
            for(auto mode:{Mode::Lazy,Mode::Sparse,Mode::Hybrid}){
                lazy.calc(p,edges,cmp,mode);compare_vec(old.force(),lazy.force());
                for(unsigned j=0;j<edges.size();++j)assert(equal(old.delta()[j],lazy.delta()[j]));
            }
        }
    }
    assert(rounded_ties>=1);
    for(auto x:{numeric_limits<float>::infinity(),-numeric_limits<float>::infinity(),
                 numeric_limits<float>::quiet_NaN(),numeric_limits<float>::max()})
        assert(!domain({{1,0},{0,x}}));
    // Deliberate all-active comparison sweep, followed by no violations.
    vector<V> p{{0,0},{1,0},{2,0}};
    const vector<E> shortedges{{0,1},{0,2},{1,2}};
    const vector<E> active{{0,1},{2,1}}, passive{{1,0},{1,2}};
    Scratch reference(3,3),adapt(3,3);
    auto a=adapt.calc(p,shortedges,active,Mode::Hybrid);
    assert(a.square_roots==3&&a.nonzero==3);
    auto b=adapt.calc(p,shortedges,passive,Mode::Hybrid);
    assert(b.square_roots==3&&b.nonzero==0);
    auto c=adapt.calc(p,shortedges,passive,Mode::Hybrid);
    assert(c.square_roots==0&&c.nonzero==0);
    reference.calc(p,shortedges,passive,Mode::Eager);compare_vec(reference.force(),adapt.force());
    cout<<tests<<" numeric input cases, "<<rounded_ties<<" strict-square/sqrt-tie fixtures, 4 rejected"
        <<" nonfinite/overflow domain examples and dense-to-empty switch\n";
}
