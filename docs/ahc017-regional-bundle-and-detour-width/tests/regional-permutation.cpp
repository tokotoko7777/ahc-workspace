#pragma GCC optimize("O3")
#include "../library/regional-permutation.hpp"
#include <iostream>
#include <random>
using namespace regional_permutation;
int main(){
    Matrix<4> v{};
    for(int r=0;r<4;++r)for(int c=0;c<4;++c)v[r][c]=r==c?0:40;
    v[0][1]=v[1][2]=v[2][0]=-8;
    const auto e=exact<4>(v),p=local_pair<4>(v,true);
    assert(e.val==-24&&p.val==0&&largest_cycle<4>(e.p)==3);
    std::mt19937 rng(17307714);
    for(int k=0;k<1200;++k){
        Matrix<4> a{};
        for(int j=0;j<4;++j)for(int i=0;i<4;++i)a[j][i]=(j!=i&&rng()%4==0)?INF:int(rng()%100)-50;
        const auto out=exact<4>(a);long long expected=INF;
        for(int i=0;i<4;++i)for(int j=0;j<4;++j)for(int q=0;q<4;++q)for(int r=0;r<4;++r){
            if(((1<<i)|(1<<j)|(1<<q)|(1<<r))!=15)continue;
            const auto ci=a[0][i],cj=a[1][j],ck=a[2][q],cl=a[3][r];
            if(std::max({ci,cj,ck,cl})==INF)continue;
            expected=std::min(expected,ci+cj+ck+cl);
        }
        assert(expected==out.val);
        const auto local=local_pair<4>(a,true);
        assert(local.val>=out.val);
        for(int i=0;i<4;++i)for(int j=i+1;j<4;++j){
            auto a0=local.p;std::swap(a0[i],a0[j]);
            assert(cost<4>(a,a0)>=local.val);
        }
    }
    std::cout<<"1200 capacity-mask permutation tests and a planted 3-cycle inaccessible to 2-swaps\n";
}
