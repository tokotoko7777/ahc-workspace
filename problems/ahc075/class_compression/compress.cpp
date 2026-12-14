#pragma GCC optimize("O3")
#include <algorithm>
#include <bit>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <numeric>
#include <string>
#include <vector>

struct Answer { int k; std::vector<int> w; };

struct Support {
    int cap;
    std::vector<uint64_t> bits;
    Support(const Answer& a,int skip):cap(a.k),bits(cap/64+1) {
        bits[0]=1;
        int bound=0;
        for(int w:a.w) if(w!=skip&&w<=cap) {
            int end=std::min(cap,bound+w)/64;
            const int q=w/64,r=w%64;
            for(int i=end;i>=q;--i) {
                uint64_t add=bits[i-q]<<r;
                if(r&&i>q)add|=bits[i-q-1]>>(64-r);
                bits[i]|=add;
            }
            bound=std::min(cap,bound+w);
        }
        if(cap%64!=63)bits.back()&=(uint64_t{1}<<(cap%64+1))-1;
    }
    int le(int p) const {
        p=std::min(p,cap);
        if(p<0)return -1;
        int i=p/64,r=p%64;
        auto b=bits[i] & (~uint64_t{0}>>(63-r));
        while(true) {
            if(b)return i*64+63-std::countl_zero(b);
            if(i==0)return -1;
            b=bits[--i];
        }
    }
    int gt(int p) const {
        if(p>=cap)return -1;
        p=std::max(p+1,0);
        int i=p/64;
        auto b=bits[i]&(~uint64_t{0}<<(p%64));
        while(true) {
            if(b)return i*64+std::countr_zero(b);
            if(++i==int(bits.size()))return -1;
            b=bits[i];
        }
    }
};

int floor_div(int a,int d) {return a/d-(a%d<0);}
int ceil_div(int a,int d) {return a/d+(a%d>0);}

std::pair<int,int> best_class(const Answer& a,int w) {
    Support other(a,w);
    int m=std::count(a.w.begin(),a.w.end(),w);
    std::vector<std::pair<int,int>> lower{{0,1}},upper{{0,a.k}};
    for(int j=0;j<=m;++j) {
        int k=a.k-j*w;
        int l=other.le(k),r=other.gt(k);
        if(l!=-1)lower.emplace_back(j,l);
        if(r!=-1)upper.emplace_back(j,r-1);
    }
    int lo=1,hi=w;
    for(auto [i,l]:lower)for(auto [j,u]:upper) {
        if(i>j)hi=std::min(hi,floor_div(u-l,i-j));
        else if(i<j)lo=std::max(lo,ceil_div(l-u,j-i));
        else if(l>u)std::abort();
    }
    if(lo>hi)std::abort(); // The starting answer is feasible.
    int y=1;
    for(auto [i,l]:lower)y=std::max(y,l+i*lo);
    return {lo,y};
}

void normalize(Answer& a) {
    int g=0;
    for(int w:a.w)g=std::gcd(g,w);
    if(g>1 && a.k>=g) {
        for(int& w:a.w)w/=g;
        a.k/=g;
    }
    const int p=Support(a,0).le(a.k);
    if(p>0)a.k=p;
}

void compress(Answer& a,bool neutral=false) {
    normalize(a);
    for(int round=0;round<4;++round) {
        std::vector<int> w=a.w;
        std::sort(w.begin(),w.end(),std::greater<>());
        w.erase(std::unique(w.begin(),w.end()),w.end());
        bool changed=false;
        for(int weight:w) {
            auto [x,y]=best_class(a,weight);
            if(y>a.k || (y==a.k && (!neutral||x==weight)))continue;
            std::replace(a.w.begin(),a.w.end(),weight,x);
            a.k=y;changed=true;
        }
        if(!changed)break;
        normalize(a);
    }
}

#ifndef AHC075_TEST
int main(int argc,char** argv) {
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    if(argc!=2)return 2;
    const std::string mode=argv[1];
    Answer a{0,std::vector<int>(60)};
    if(!(std::cin>>a.k)||a.k<1||a.k>(1<<20))return 2;
    for(int& x:a.w)if(!(std::cin>>x)||x<1||x>(1<<20))return 2;
    if(mode=="normalize")normalize(a);
    else if(mode=="class")compress(a);
    else if(mode=="neutral")compress(a,true);
    else return 2;
    std::cout<<a.k<<'\n';
    for(int i=0;i<60;++i)std::cout<<a.w[i]<<(i==59?'\n':' ');
}
#endif
