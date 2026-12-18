#pragma GCC optimize("O3")
#include "monotone_stock_scan.hpp"
#include <functional>
#include <iostream>
#include <random>
#include <numeric>
#include <vector>
using namespace std;
int main(){
    using S=monotone_stock::Scan<102>;
    auto check=[](int d,const auto& a,const auto& b){
        S s;s.load(d,a.data());
        assert((s.value(d,a.data(),b.data(),accumulate(b.begin()+1,b.begin()+d,0))==
            [&]{int x=0,v=0;for(int p=1;p<d;++p){x+=b[p];int f=min(x,a[p]);x-=f;v+=f*(d-p+1);}return v;}()));
        return s;
    };
    int exhaustive=0;
    for(int d=1;d<=6;++d){
        int lim=1;for(int i=1;i<d;++i)lim*=9;
        for(int n=0;n<lim;++n){
            array<int,102> a{};
            array<uint16_t,102> b{};
            for(int i=1,x=n;i<d;++i,x/=9)a[i]=x%3,b[i]=(x/3)%3;
            int optimum=0;
            vector<int> jobs;
            for(int p=1;p<d;++p)for(int i=0;i<a[p];++i)jobs.push_back(p);
            auto rec=[&](auto&& self,int i,int score)->void{
                if(i==(int)jobs.size()){optimum=max(optimum,score);return;}
                const int s=jobs[i];self(self,i+1,score);
                for(int p=1;p<=s;++p)if(b[p])--b[p],self(self,i+1,score+d-s+1),++b[p];
            };
            // Exhaustive displacement oracle on small sufficient inventories.
            if(jobs.size()<=6){
                rec(rec,0,0);
                auto c=check(d,a,b);
                assert(c.value(d,a.data(),b.data(),20)==optimum);
                ++exhaustive;
            }
        }
    }
    mt19937_64 g(324517);
    for(int it=0;it<55000;++it){
        const int d=(it%101)+1;
        array<int,102> a{};
        array<uint16_t,102> b{};
        if(it%5==0)for(int p=1;p<d;++p)a[p]=g()%2500,b[p]=g()%1800;
        else if(it%5==1&&d>1){
            a[1]=32767;
            b[d-1]=32767;
            if(it%7==0)++a[d-1];
            if(it%11==0)++b[1];
        } else if(it%5==2)for(int p=1;p<d;++p)a[p]=g()%100,b[p]=g()%380;
        else for(int p=1;p<d;++p)a[p]=g()%12,b[p]=g()%9;
        check(d,a,b);
    }
    std::cout<<exhaustive<<" brute-force assignment specimens; 55000 fuzz/capacity rows\n";
}
