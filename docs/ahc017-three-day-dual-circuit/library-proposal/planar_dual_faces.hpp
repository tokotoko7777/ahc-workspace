#pragma once
// Source repository: https://github.com/tokotoko7777/ahc-workspace
// Only for connected, proper straight-line embeddings (no crossings and
// no collinear overlaps). The result need not represent an abstract graph
// with arbitrary input coordinates. Both orientations of a bridge share a face.
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <utility>
#include <vector>

namespace ahc {
struct PlanarDualFaces {
    int count=0;
    std::vector<std::pair<int,int>> sides;
    explicit operator bool()const{return count>0;}
};

inline PlanarDualFaces planar_dual_faces(const std::vector<std::pair<int,int>>& xy,
       const std::vector<std::pair<int,int>>& edges){
    const int n=static_cast<int>(xy.size()), m=static_cast<int>(edges.size());
    if(n==0||m<n-1)return {};
    if(m==0)return {1,{}};
    std::vector<std::vector<int>> at(n);
    for(int i=0;i<m;++i){
        auto [u,v]=edges[i];
        if(u<0||v<0||u>=n||v>=n||u==v)return {};
        at[u].push_back(i*2);at[v].push_back(i*2+1);
    }
    for(const auto& row:at)if(row.empty())return {};
    auto end=[&](int a){return a&1?edges[a>>1].first:edges[a>>1].second;};
    std::vector<int> successor(2*m);
    for(int v=0;v<n;++v){
        auto& row=at[v];const auto [cx,cy]=xy[v];
        auto upper=[](auto x,auto y){return y>0||(y==0&&x>0);};
        std::sort(row.begin(),row.end(),[&](int a,int b){
            const auto [ax,ay]=xy[end(a)];
            const auto [bx,by]=xy[end(b)];
            const auto x=std::int64_t(ax)-cx,y=std::int64_t(ay)-cy,u=std::int64_t(bx)-cx,w=std::int64_t(by)-cy;
            if(upper(x,y)!=upper(u,w))return upper(x,y)>upper(u,w);
            const __int128 cross=__int128(x)*w-__int128(y)*u;
            return cross?cross>0:a<b;
        });
        for(int i=0;i<int(row.size());++i)successor[row[i]^1]=row[(i+int(row.size())-1)%row.size()];
    }
    std::vector<int> face(2*m,-1);int count=0;
    for(int i=0;i<2*m;++i)if(face[i]<0){
        int u=i;
        do{
            assert(face[u]<0);
            face[u]=count;u=successor[u];
        }while(u!=i);
        ++count;
    }
    if(count!=m-n+2)return {};  // necessary but NOT sufficient geometry validation
    PlanarDualFaces out{count,{}};
    for(int i=0;i<m;++i)out.sides.emplace_back(face[2*i],face[2*i+1]);
    return out;
}
}  // namespace ahc
