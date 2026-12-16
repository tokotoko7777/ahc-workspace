#include "planar_dual_faces.hpp"
#include <cassert>
#include <cstddef>
#include <iostream>
#include <numeric>
#include <random>
#include <vector>
struct DSU {
    std::vector<int> p;
    explicit DSU(int n):p(n){std::iota(p.begin(),p.end(),0);}
    int get(int a){return p[a]==a?a:p[a]=get(p[a]);}
    bool join(int a,int b){
        a=get(a);b=get(b);if(a==b)return false;p[a]=b;return true;
    }
};
int main(){
    auto square=ahc::planar_dual_faces({{0,0},{1,0},{1,1},{0,1},{2,1}},{{0,1},{1,2},{2,3},{3,0},{0,2},{2,4}});
    assert(square.count==3&&square.sides[0].first!=square.sides[0].second);
    assert(square.sides.back().first==square.sides.back().second); // primal bridge → dual loop
    assert(ahc::planar_dual_faces({{0,0}},{}).count==1);
    std::mt19937 rng(8297931);
    int trials=0,forests=0;
    for(int r=2;r<=9;++r)for(int c=2;c<=9;++c)for(int t=0;t<3;++t){
        std::vector<std::pair<int,int>> vertices,edges;
        for(int y=0;y<r;++y)for(int x=0;x<c;++x){
            int u=y*c+x;vertices.emplace_back(x*10,y*10);
            if(x+1<c)edges.emplace_back(u,u+1);
            if(y+1<r)edges.emplace_back(u,u+c);
            if(x+1<c&&y+1<r){
                if(rng()%2)edges.emplace_back(u,u+c+1);
                else edges.emplace_back(u+1,u+c);
            }
        }
        const auto topology=ahc::planar_dual_faces(vertices,edges);
        assert(topology.count==static_cast<int>(edges.size())-r*c+2);
        for(int i=0;i<140;++i){
            DSU g(r*c),d(topology.count);
            int components=r*c;bool forest=true;
            for(std::size_t e=0;e<edges.size();++e)if(static_cast<int>(rng()%140)<i){
                const auto [a,b]=topology.sides[e];
                forest &=d.join(a,b);
            }else{
                const auto [a,b]=edges[e];components-=g.join(a,b);
            }
            assert((components==1)==forest);++trials;forests+=forest;
        }
    }
    std::cout<<trials<<" exact deletion sets, "<<forests<<" forest/complement pairs connected\n";
}
