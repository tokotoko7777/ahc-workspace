#include "active_strip_index.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <iostream>
#include <numeric>
#include <random>
#include <vector>
using namespace std;
template<int H,int W> long long test(mt19937& r,int samples) {
    using Strip=ahc::ActiveStripIndex<H,W>;
    long long checks=0;
    for(int j=0;j<samples;++j){
        typename Strip::WallRows row;
        typename Strip::WallCols col;
        for(auto& x:row)x=j%3==0?0:r()&((1u<<(W-1))-1);
        for(auto& x:col)x=j%3==0?0:r()&((1u<<(H-1))-1);
        Strip z(row,col);
        array<int,H*W> order;iota(order.begin(),order.end(),0);shuffle(order.begin(),order.end(),r);
        array<bool,H*W> left;left.fill(true);
        for(int i=0;i<H*W;++i){
            if(i%6==0||i==H*W-1){
              auto m=z.unvisited();
              for(int a=0;a<H*W;++a){
                assert(z.active(a)==left[a]);
                if(!left[a])continue;
                int y=a/W,x=a%W;
                int L=x,R=x+1,T=y,B=y+1;
                while(L&&left[y*W+L-1]&&!(row[y]&(1u<<(L-1))))--L;
                while(R<W&&left[y*W+R]&&!(row[y]&(1u<<(R-1))))++R;
                while(T&&left[(T-1)*W+x]&&!(col[x]&(1u<<(T-1))))--T;
                while(B<H&&left[B*W+x]&&!(col[x]&(1u<<(B-1))))++B;
                const auto h=z.bounds(a,0),v=z.bounds(a,1);
                assert(h.lo==L&&h.hi==R&&v.lo==T&&v.hi==B);
                vector<int> seq;
                Strip::Unvisited::ascending(m.in_lane(0,y,L,R),[&](int c){seq.push_back(c);});
                assert(int(seq.size())==R-L&&seq.front()==L&&seq.back()==R-1);
                m.mark(a);
                assert(!(m.in_lane(1,x,T,B)&(1u<<y)));
                // This scratch traversal does not mutate the persistent set.
                assert(z.active(a));++checks;
                m=z.unvisited();
              }
            }
            int p=order[i];z.erase(p);left[p]=false;
        }
    }
    return checks;
}
int main(){
    mt19937 rng(68181234);
    auto n=test<20,20>(rng,140)+test<3,7>(rng,100)+test<25,9>(rng,80)+test<1,12>(rng,60);
    cout<<n<<" comparisons against naive wall-following and cell deletion\n";
}
