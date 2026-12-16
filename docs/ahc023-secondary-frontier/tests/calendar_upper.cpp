#pragma GCC optimize("O3")
#include "../library/calendar_upper.hpp"
#include <iostream>
#include <random>
#include <vector>
using namespace std;
using namespace ahc_calendar_upper;
int main(){
    mt19937 rng(19328357);
    int query=0;
    for(int i=0;i<6000;++i){
        const int T=3+rng()%10,N=rng()%11;
        vector<Crop> a(N);
        for(auto& z:a){z.harvest=2+rng()%(T-1);z.start=1+rng()%(z.harvest-1);}
        Upper u(T,a);
        int brute[13][13]{};
        for(int mask=0;mask<(1<<N);++mask){
            int o=0,v=0,S=T+1,D=0;bool bad=false;
            for(int j=0;j<N;++j)if(mask>>j&1){
                auto [s,d]=a[j];int bit=((1<<(d-s+1))-1)<<s;
                if(o&bit){bad=true;break;}
                o|=bit;v+=d-s+1;S=min(S,s);D=max(D,d);
            }
            if(!bad)for(int s=1;s<=S&&s<=T;++s)for(int d=max(s,D);d<=T;++d)
                brute[s][d]=max(brute[s][d],v);
        }
        for(int s=1;s<=T;++s)for(int d=s;d<=T;++d){
            assert(brute[s][d]==u.relaxed(s,d));++query;
        }
    }
    cout<<query<<" exact relaxed interval optima\n";
}
