#pragma GCC optimize("O3")
#include "../library/ordinal_multiset_dominance.hpp"
#include <algorithm>
#include <array>
#include <random>
#include <iostream>
#include <cassert>
using namespace std;
int main(){
    mt19937 rng(4392991);
    int good=0,bad=0,sets=0;
    for(int c=0;c<12500;++c){
        const int n=1+rng()%9,k=rng()%9;
        array<unsigned,9> up{};
        for(int a=0;a<n;++a){
            up[a]=1u<<a;
            for(int b=a+1;b<n;++b)if(rng()%3==0)up[a]|=1u<<b;
        }
        for(int a=n-1;a>=0;--a)for(int b=a+1;b<n;++b)if(up[a]>>b&1u)up[a]|=up[b];
        vector<int> A(k),B(k);
        for(int& a:A)a=rng()%n;
        for(int& b:B)b=rng()%n;
        auto ge=[&](int a,int b){return up[a]>>b&1u;};
        auto z=ahc_ordinal::dominate<int>(B,A,ge);
        auto score=[](const auto& v,unsigned mask){int s=0;for(int x:v)s+=mask>>x&1;return s;};
        auto closure=[&](unsigned s){unsigned t=s;for(int i=0;i<n;++i)if(s>>i&1u)t|=up[i];return t;};
        bool truth=true;
        for(unsigned s=0;s<(1u<<n);++s)if(closure(s)==s){truth&=score(A,s)>=score(B,s);++sets;}
        assert(truth==z.certified());
        if(z.certified()){
            ++good;vector<bool> used(k);
            for(int i=0;i<k;++i){
                int j=z.matched_removed[i];assert(0<=j&&j<k&&!used[j]&&ge(B[i],A[j]));used[j]=1;
            }
        }else{
            ++bad;unsigned t=0;
            for(int i:z.deficient)t|=up[B[i]];
            assert(closure(t)==t&&score(A,t)<score(B,t)); // explicit monotone {0,1} witness
        }
    }
    cout<<good+bad<<" bounded posets, "<<sets<<" upward-closed sets, "<<good<<" certificates and "<<bad<<" counterexamples.\n";
}
