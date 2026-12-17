#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include "../src/fixed-rail-envelope.hpp"
using namespace std;
namespace fe=fixed_rail_envelope;
constexpr long long inf=1LL<<60;
struct Rng {
    std::mt19937 gen{1848671122u};
    int next(int n){return int(gen()%n);}
};
int penalty(const vector<int>& a,const vector<int>& len,int w){
    int val=0;
    for(int i=0;i<int(len.size());++i)val+=100*max(0,a[i]-w*len[i]);
    return val;
}
vector<int> random_lengths(int n,int H,Rng&roll){
    vector<int> a(n,1);
    for(int i=n;i<H;++i)++a[roll.next(n)];
    return a;
}
struct Sample{
    int degree,w0,w1,H;
    vector<vector<vector<bool>>> neighbor; // selected horizontal wall unit cells
    array<vector<int>,2> rewards;
    Sample(int H0,int A,int B,int d,Rng&roll):degree(d),w0(A),w1(B),H(H0){
        for(auto& r:rewards)r.assign(H+1,0);
        for(int k=0;k<degree;++k){
            auto& q=neighbor.emplace_back(H+1,vector<bool>(A+B,false));
            for(int y=1;y<H;++y)for(int j=0;j<4;++j)if(roll.next(4)==0){
                int lo=roll.next(A+B),hi=lo+1+roll.next(A+B-lo);
                for(int x=lo;x<hi;++x)q[y][x]=true;
            }
            for(int y=1;y<H;++y)for(int x=0;x<A+B;++x)if(q[y][x])rewards[x>=A][y]+=2;
        }
    }
    pair<int,int> brute(int rail,const vector<int>& a)const{
        int w=rail?w1:w0,L=rail?w0:0;
        int min_pen=INT_MAX,min_unary=INT_MAX;
        auto calc=[&](auto&& self,int j,int y,int pen,int unary)->void{
            if(j+1==int(a.size())){
                assert(y<H);
                const int z=100*max(0,a[j]-w*(H-y));
                min_pen=min(min_pen,pen+z);
                min_unary=min(min_unary,pen+z+unary);
                return;
            }
            for(int r=y+1;r<=H-int(a.size())+j+1;++r){
                const int z=100*max(0,a[j]-w*(r-y));
                // Independent unit-cell count, without the cached reward vector.
                int diff=degree*w;
                for(int k=0;k<degree;++k)for(int x=L;x<L+w;++x)
                    if(neighbor[k][r][x])diff-=2;
                self(self,j+1,r,pen+z,unary+diff);
            }
        };
        calc(calc,0,0,0,0);
        return {min_pen,min_unary};
    }
    int construct(int rail,const vector<int>& a,const vector<int>& len)const{
        const int w=rail?w1:w0,L=rail?w0:0;
        assert(a.size()==len.size() && accumulate(len.begin(),len.end(),0)==H);
        int val=penalty(a,len,w), y=0;
        for(int j=0;j<int(len.size());++j){
            assert(len[j]>0);
            y+=len[j];
            if(y==H)continue;
            for(int k=0;k<degree;++k)for(int x=L;x<L+w;++x)
                val+=1-2*int(neighbor[k][y][x]);
        }
        return val;
    }
};
int main(){
    Rng roll;
    int evaluated=0,pruned=0,certified=0,middle=0,improves=0;
    for(int test=0;test<760;++test){
        const int H=2+roll.next(7),scope=roll.next(2)?8:210;
        const int A=1+roll.next(scope),B=1+roll.next(scope),N=2+roll.next(min(7,2*H)-1);
        Sample S(H,A,B,roll.next(3),roll);
        fe::CreditLimit ca(S.rewards[0]),cb(S.rewards[1]);
        const int ar=max(1,(A+B)*H/N);
        vector<int> a(N);
        for(int&v:a)v=1+roll.next(ar*2);
        const int all=(1<<N)-1;
        vector<pair<int,int>> prob;
        for(int x=1;x<all;++x)if(popcount(unsigned(x))<=H&&popcount(unsigned(all^x))<=H)
            prob.emplace_back(x,0);
        auto labels=[&](int x){
            array<vector<int>,2> u;
            for(int j=0;j<N;++j)u[!(x>>j&1)].push_back(a[j]);
            return u;
        };
        auto first=labels(prob[roll.next(prob.size())].first);
        const int ref=S.construct(0,first[0],random_lengths(first[0].size(),H,roll))
                     +S.construct(1,first[1],random_lengths(first[1].size(),H,roll));
        for(auto [x,_]:prob){
            auto u=labels(x);
            auto a0=S.brute(0,u[0]),a1=S.brute(1,u[1]);
            auto l0=fe::minimum_shortfall_lengths(u[0],A,H),l1=fe::minimum_shortfall_lengths(u[1],B,H);
            const int opt=a0.second+a1.second,z=S.construct(0,u[0],l0)+S.construct(1,u[1],l1);
            const int amin=a0.first+a1.first;
            assert(penalty(u[0],l0,A)+penalty(u[1],l1,B)==amin);
            auto e=fe::cost(amin,S.degree,A,int(l0.size())-1,ca,B,int(l1.size())-1,cb);
            assert(e.lower<=opt && opt<=z && z<=e.upper);
            if(e.excludes_strict_win(ref)){assert(opt>=ref);++pruned;}
            else if(e.certifies_strict_win(ref)){assert(z<ref);++certified;}
            else ++middle;
            ++evaluated;improves+=opt<ref;
        }
    }
    cout<<"synthetic layouts 760 masks "<<evaluated<<" pruned "<<pruned
        <<" certified "<<certified<<" undecided "<<middle<<" improving "<<improves<<'\n';
}
