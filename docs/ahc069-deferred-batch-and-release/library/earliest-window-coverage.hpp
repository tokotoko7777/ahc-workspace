#pragma once
// Exact earliest availability from already known release times on a square grid.
// Anchor = max over its cells. Per-cell coverage = min over covering anchors.
// No forecast of future occupants and no claim of simultaneous packing.
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <limits>
#include <span>
#include <utility>
#include <vector>
namespace earliest_window {
constexpr int NEVER=std::numeric_limits<int>::max()/4;
inline std::vector<int> anchors(std::span<const int> occupied_until,int n,int k){
    assert(0<k&&k<=n&&occupied_until.size()==std::size_t(n)*n);
    const int a=n-k+1;
    std::vector<int> row(n*a),out(a*a),queue(n);
    for(int x=0;x<n;++x){
        int l=0,r=0;
        auto s=occupied_until.subspan(x*n,n);
        for(int y=0;y<n;++y){
            while(l<r&&queue[l]<=y-k)++l;
            while(l<r&&s[queue[r-1]]<=s[y])--r;
            queue[r++]=y;
            if(y>=k-1)row[x*a+y-k+1]=s[queue[l]];
        }
    }
    for(int y=0;y<a;++y){
        int l=0,r=0;
        for(int x=0;x<n;++x){
            while(l<r&&queue[l]<=x-k)++l;
            while(l<r&&row[queue[r-1]*a+y]<=row[x*a+y])--r;
            queue[r++]=x;
            if(x>=k-1)out[(x-k+1)*a+y]=row[queue[l]*a+y];
        }
    }
    return out;
}
inline std::vector<int> coverage(std::span<const int> anchor_time,int n,int k){
    assert(0<k&&k<=n);
    const int a=n-k+1;
    assert(anchor_time.size()==std::size_t(a)*a);
    std::vector<int> horizontal(a*n),out(n*n),queue(a);
    for(int x=0;x<a;++x){
        int l=0,r=0;
        auto s=anchor_time.subspan(x*a,a);
        for(int y=0;y<n;++y){
            while(l<r&&queue[l]<=y-k)++l;
            if(y<a){
                while(l<r&&s[queue[r-1]]>=s[y])--r;
                queue[r++]=y;
            }
            assert(l<r);horizontal[x*n+y]=s[queue[l]];
        }
    }
    for(int y=0;y<n;++y){
        int l=0,r=0;
        for(int x=0;x<n;++x){
            while(l<r&&queue[l]<=x-k)++l;
            if(x<a){
                while(l<r&&horizontal[queue[r-1]*n+y]>=horizontal[x*n+y])--r;
                queue[r++]=x;
            }
            assert(l<r);out[x*n+y]=horizontal[queue[l]*n+y];
        }
    }
    return out;
}
inline std::pair<std::int64_t,std::int64_t> opportunity(std::span<const int> before,
       std::span<const int> after,int now,int deadline){
    assert(before.size()==after.size()&&deadline>=now);
    std::int64_t capacity=0,delay=0;
    for(std::size_t i=0;i<before.size();++i){
        const int x=std::clamp(before[i],now,deadline),y=std::clamp(after[i],now,deadline);
        assert(x<=y);
        capacity+=deadline-x;delay+=y-x;
    }
    return {capacity,delay};
}
}
