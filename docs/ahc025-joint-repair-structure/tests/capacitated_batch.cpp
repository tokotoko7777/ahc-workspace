#include "../library/capacitated_batch.hpp"
#include <bits/stdc++.h>
using namespace std;
int main(){
    mt19937 r(898842);
    unsigned long long leaves=0;
    for(int t=0;t<12300;++t){
        const int g=1+r()%5,n=r()%(min(7,2*g)+1),m=1<<n;
        int C[7][128];
        for(int a=0;a<g;++a)for(int b=0;b<m;++b)C[a][b]=int(r()%300)-150;
        auto d=ahc_capacitated_batch::solve(g,n,[&](int a,unsigned mask){return C[a][mask];});
        array<int,7> bag{};
        int truth=INT_MAX;
        auto rec=[&](auto&& self,int i)->void{
            if(i==n){
                ++leaves;int sum=0;
                for(int a=0;a<g;++a)sum+=C[a][bag[a]];
                truth=min(truth,sum);return;
            }
            for(int a=0;a<g;++a)if(popcount(unsigned(bag[a]))<2){
                bag[a]|=1<<i;self(self,i+1);bag[a]^=1<<i;
            }
        };
        rec(rec,0);
        assert(d.value==truth);
        unsigned used=0;int z=0;
        for(int a=0;a<g;++a){assert(!(used&d.assigned[a])&&popcount(d.assigned[a])<=2);used|=d.assigned[a];z+=C[a][d.assigned[a]];}
        assert(used==unsigned(m-1)&&z==truth);
    }
    cout<<"12300 exact capacitated assignments; "<<leaves<<" brute leaves\n";
}
