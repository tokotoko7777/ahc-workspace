#pragma GCC optimize("O3")
#include "../library/certified_three_cut.hpp"
#include <vector>
#include <iostream>
#include <random>
#include <numeric>
#include <cmath>
using namespace std;
using E=pair<int,int>;
int main(){
    mt19937 r(2105238);
    int ntest=0,found=0,pairs=0,wins=0;
    {
        // Both removed edges cross the old group boundary, but both map
        // to old groups 0-1. The new sizes still match, yet cost 44 -> 46.
        // No certifier may choose this pair.
        const E T[]={{1,5},{0,1},{0,2},{6,8},{1,4},{4,6},{3,5},{3,7}};
        const float key[]={3,4,4,4,6,9,11,14};
        const array<unsigned,3> before{7,56,448};
        auto q=ahc_three_cut::choose(T,before,key);
        assert(q.a!=0||q.b!=4);
        assert(3+4+4+4+6+9+11+14-3-6==46 && 8+17+19==44);
    }
    for(int t=0;t<26000;++t){
        const int n=5+r()%11;
        vector<E> xy(n),edges;
        for(int a=0;a<n;++a){
            xy[a]={r()%50,r()%50};
            for(int b=0;b<a;++b)edges.emplace_back(b,a);
        }
        auto d=[&](E p){auto a=xy[p.first],b=xy[p.second];int x=a.first-b.first,y=a.second-b.second;return int(sqrt(double(x*x+y*y)));};
        sort(edges.begin(),edges.end(),[&](E a,E b){return pair{d(a),a}<pair{d(b),b};});
        auto mst=[&](unsigned mask){
            int p[15];iota(p,p+n,0);vector<E> T;
            auto f=[&](int a){while(a!=p[a])a=p[a];return a;};
            for(auto [a,b]:edges)if((mask>>a&1U)&&(mask>>b&1U)&&f(a)!=f(b)){
                p[f(a)]=f(b);T.emplace_back(a,b);
            }
            return T;
        };
        const auto T=mst((1U<<n)-1);
        array<unsigned,3> old{1,2,4};
        for(int i=3;i<n;++i)old[r()%3]|=1U<<i;
        vector<float> key;
        for(auto e:T)key.push_back(float(d(e)+int(r()%5)-2));
        auto c=ahc_three_cut::choose(T,old,key);
        auto ow=[&](int id){for(int h=0;h<3;++h)if(old[h]>>id&1U)return h;abort();};
        float best=-1e9;int best_match=-1;std::tuple<int,int> cut;array<unsigned,3> masks{};
        for(int i=0;i<n-1;++i)for(int j=0;j<i;++j){
            ++pairs;
            auto x=T[i],y=T[j];int a=ow(x.first),b=ow(x.second),c=ow(y.first),e=ow(y.second);
            if(a==b||c==e||minmax(a,b)==minmax(c,e))continue;
            vector<vector<int>> G(n);
            for(int k=0;k<n-1;++k)if(k!=i&&k!=j){auto [x,y]=T[k];G[x].push_back(y);G[y].push_back(x);}
            unsigned visited=0;array<unsigned,3> C{};int nc=0;
            for(int v=0;v<n;++v)if(!(visited>>v&1U)){
                vector<int> q{v};unsigned s0=1U<<v;visited|=s0;
                for(size_t a=0;a<q.size();++a)for(int b:G[q[a]])if(!(visited>>b&1U)){
                    visited|=1U<<b;s0|=1U<<b;q.push_back(b);
                }
                assert(nc<3);C[nc++]=s0;
            }
            assert(nc==3);
            int perm[3]{0,1,2};
            do{
                array<unsigned,3> s{C[perm[0]],C[perm[1]],C[perm[2]]};
                if(s==old||popcount(s[0])!=popcount(old[0])||popcount(s[1])!=popcount(old[1]))continue;
                int v=0;for(int h=0;h<3;++h)v+=popcount(s[h]&old[h]);
                if(key[i]+key[j]>best||(key[i]+key[j]==best&&v>best_match)){best=key[i]+key[j];best_match=v;cut={j,i};masks=s;}
            }while(next_permutation(perm,perm+3));
        }
        ++ntest;
        assert((c.a<0)==(best==-1e9));
        if(c.a>=0){
            ++found;
            assert((cut==tuple{c.a,c.b})&& key[c.a]+key[c.b]==best);
            int before=0,after=0;
            for(int i=0;i<3;++i){
                for(auto e:mst(old[i]))before+=d(e);
                auto Y=mst(c.mask[i]);
                for(auto e:Y){
                    assert(std::find(T.begin(),T.end(),e)!=T.end()&&e!=T[c.a]&&e!=T[c.b]);after+=d(e);
                }
            }
            assert(after<=before);wins+=after<before;
        }
    }
    cout<<ntest<<" three-quota MST fixtures, "<<pairs<<" cut pairs, "<<found<<" certified changes, "<<wins<<" strict reductions.\n";
}
