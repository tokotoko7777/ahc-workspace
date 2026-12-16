#include <algorithm>
#include <array>
#include <cassert>
#include <iostream>
#include <numeric>
#include <random>
#include <utility>
#include <vector>
struct DS {
    std::vector<int> up;
    explicit DS(int n):up(n){std::iota(up.begin(),up.end(),0);}
    int find(int i){for(;i!=up[i];i=up[i])up[i]=up[up[i]];return i;}
    bool add(int a,int b){a=find(a);b=find(b);if(a==b)return false;up[a]=b;return true;}
};
int main(){
    std::mt19937 rng(512886284u);
    long long count=0,colors=0,larger=0;
    for(int t=0;t<25000;++t){
        const int n=7+rng()%38;
        DS A(n),B(n),U(n);
        struct E{int v,w,k;};
        std::vector<E> e;
        for(int z=0;z<3*n;++z){
            int a=rng()%n,b=rng()%n,c=rng()%2;
            if((c?B:A).add(a,b)){e.push_back({a,b,c});U.add(a,b);}
        }
        for(int rep=0;rep<5;++rep){
            std::vector<int> flip(n);for(auto& f:flip)f=rng()%2;
            DS x(n),y(n);std::array<int,2> after{};
            int changed=0;
            for(auto z:e){
                int other=flip[U.find(z.v)];assert(U.find(z.v)==U.find(z.w));
                int c=z.k^other;
                assert((c?x:y).add(z.v,z.w));
                ++after[c];changed+=other;++colors;
            }
            assert(after[0]+after[1]==int(e.size()));++count;larger+=changed>=6;
        }
    }
    std::cout<<count<<" legal component exchanges, "<<colors<<" colored-edge checks, "<<larger<<" changed >=6 roads\n";
}
