#include "../library/small_assignment.hpp"
#include <bits/stdc++.h>
using namespace std;
int main(){
    mt19937 r(764842);
    long long perms=0;
    for(int t=0;t<14200;++t){
        int n=1+r()%7; double c[7][7]; array<int,7> id;
        for(int a=0;a<n;++a){
            id[a]=a;
            for(int b=0;b<n;++b)c[a][b]=a!=b&&r()%4==0?INFINITY:(int(r()%400)-200)*.25;
        }
        auto z=ahc_small_assignment::solve(n,[&](int a,int b){return c[a][b];});
        double optimum=INFINITY;
        do{double s=0; for(int i=0;i<n;++i)s+=c[i][id[i]];optimum=min(optimum,s);++perms;}
          while(next_permutation(id.begin(),id.begin()+n));
        assert(z.value==optimum);
        double verify=0.; int used=0;
        for(int i=0;i<n;++i){assert(!(used>>z.match[i]&1));used|=1<<z.match[i];verify+=c[i][z.match[i]];}
        assert(verify==optimum);
    }
    cout<<"14200 exact assignments; "<<perms<<" brute permutations\n";
}
