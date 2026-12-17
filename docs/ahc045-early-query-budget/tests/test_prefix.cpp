#pragma GCC optimize("O3")
#include "../library/stable_topk_float.hpp"
#include <vector>
#include <numeric>
#include <random>
#include <iostream>
#include <cmath>
using namespace std;
int main(){
    mt19937 r(421125);size_t items=0;
    for(int i=0;i<30000;++i){
        int n=i%3000==0?65535:1+r()%290;
        int k=1+r()%min(32,n),a=(i%3==0)?int(r()%n):-1;
        vector<int> all(n),y(k);iota(all.begin(),all.end(),0);shuffle(all.begin(),all.end(),r);
        vector<float> w(n);
        for(float& f:w){
            if(i%4==0)f=r()%2?-0.0f:0.0f;
            if(i%4==1)f=float(r()%17);
            if(i%4==2)f=bit_cast<float>(uint32_t(r()%0x7f800000));
            if(i%4==3)f=float(r()%10)/7.0f;
            assert(isfinite(f)&&f>=0);
        }
        ahc_stable_prefix::nearest<32>(n,a,k,[&](int x){return w[x];},y.data());
        sort(all.begin(),all.end(),[&](int x,int z){
            float u=x==a?-1:w[x],v=z==a?-1:w[z];
            if(u!=v)return u<v;
            return x<z;
        });
        all.resize(k);assert(y==all);items+=n;
    }
    cout<<"30,000 sorted-prefix trials, "<<items<<" inputs, tie/-0/subnormal/max-size coverage, all matched.\n";
}
