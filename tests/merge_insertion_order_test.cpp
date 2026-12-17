#pragma GCC optimize("O3")
#include "../library/merge-insertion-order.hpp"
#include <array>
#include <iostream>
#include <algorithm>
#include <random>
int main(){
    std::array<int,101> largest{};
    long long trials=0,calls=0,adj=0,eq=0;
    auto one=[&](const std::vector<int>& a){
        int n=int(a.size()),m=0;
        auto cmp=[&](int i,int j){return (a[i]>a[j])-(a[i]<a[j]);};
        auto o=ahc::merge_insertion_order(n,[&](int i,int j){++m;return cmp(i,j);});
        assert(m==o.calls && m<=ahc::merge_insertion_bound(n));
        std::vector<int> ids(n);std::iota(ids.begin(),ids.end(),0);
        std::stable_sort(ids.begin(),ids.end(),[&](int i,int j){return a[i]<a[j];});
        assert(ids==o.ids);
        auto bucket=o.buckets();
        for(int i=0;i<n;++i)for(int j:bucket[o.rank[i]])assert(a[i]==a[j]);
        for(int i=1;i<n;++i){
            int x=ids[i-1],y=ids[i];++adj;
            assert(o.compare(x,y)==cmp(x,y));eq+=cmp(x,y)==0;
        }
        ++trials;calls+=m;largest[n]=std::max(largest[n],m);
    };
    for(int n=0;n<=9;++n){
        std::vector<int> a(n);std::iota(a.begin(),a.end(),0);
        do one(a);while(std::next_permutation(a.begin(),a.end()));
        assert(largest[n]==ahc::merge_insertion_bound(n));
        int num=1;for(int j=0;j<n;++j)num*=3;
        for(int t=0;t<num;++t){
            int b=t;for(int&v:a){v=b%3;b/=3;}one(a);
        }
    }
    std::mt19937 rng(240611);
    for(int n=10;n<=100;++n){
        if(n>=30)assert(ahc::merge_insertion_bound(n)<=10*n-(10*n)/3);
        for(int h=0;h<96;++h){
            std::vector<int>a(n);
            for(int&i:a)i=rng()%((h%4==0)?1:(h%4==1)?3:(h%4==2)?n:1000000);
            one(a);
        }
    }
    std::cout<<"PASS cases="<<trials<<" calls="<<calls<<" adjacencies="<<adj<<" equal="<<eq<<" bound100="<<ahc::merge_insertion_bound(100)<<"\n";
}
