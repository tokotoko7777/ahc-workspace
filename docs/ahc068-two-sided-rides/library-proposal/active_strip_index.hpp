#pragma once
// Source repository: https://github.com/tokotoko7777/ahc-workspace
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <utility>

namespace ahc {
// Fixed wall bits, monotone deletion. axis=0 scans columns within a row;
// axis=1 scans rows within a column. Wall bit i is between i and i+1.
template<int H,int W>
class ActiveStripIndex {
    static_assert(1<=H && H<=31 && 1<=W && W<=31);
public:
    using WallRows=std::array<std::uint32_t,H>;
    using WallCols=std::array<std::uint32_t,W>;
    struct Bounds { unsigned char lo,hi; };  // half-open, coordinates in lane
    struct Unvisited {
        std::array<std::uint32_t,H> rows;
        std::array<std::uint32_t,W> cols;
        void mark(int p){
            assert(0<=p&&p<H*W);
            rows[p/W]&=~(1u<<(p%W));cols[p%W]&=~(1u<<(p/W));
        }
        std::uint32_t in_lane(int axis,int lane,int a,int b)const{
            assert(0<=a&&a<=b&&b<=(axis?H:W));
            return (axis?cols.at(lane):rows.at(lane))&((1u<<b)-(1u<<a));
        }
        template<class F> static void ascending(std::uint32_t bits,F f){
            while(bits){f(std::countr_zero(bits));bits&=bits-1;}
        }
    };
private:
    std::array<std::array<Bounds,2>,H*W> bounds_{};
    Unvisited live_{};
public:
    explicit ActiveStripIndex(const WallRows& row_walls,const WallCols& col_walls){
        live_.rows.fill((1u<<W)-1);live_.cols.fill((1u<<H)-1);
        for(int r=0;r<H;++r)for(int c=0;c<W;++c){
            auto& cur=bounds_[r*W+c];
            cur[0].lo=c&&!(row_walls[r]&(1u<<(c-1)))?bounds_[r*W+c-1][0].lo:c;
            cur[1].lo=r&&!(col_walls[c]&(1u<<(r-1)))?bounds_[(r-1)*W+c][1].lo:r;
        }
        for(int r=H-1;r>=0;--r)for(int c=W-1;c>=0;--c){
            auto& cur=bounds_[r*W+c];
            cur[0].hi=c+1<W&&!(row_walls[r]&(1u<<c))?bounds_[r*W+c+1][0].hi:c+1;
            cur[1].hi=r+1<H&&!(col_walls[c]&(1u<<r))?bounds_[(r+1)*W+c][1].hi:r+1;
        }
    }
    bool active(int p)const{
        assert(0<=p&&p<H*W);
        return (live_.rows[p/W]>>(p%W))&1u;
    }
    Bounds bounds(int p,int axis)const{
        assert(active(p)&&0<=axis&&axis<2);
        return bounds_[p][axis];
    }
    void erase(int p){
        assert(active(p));
        const int r=p/W,c=p%W;
        const auto horizontal=bounds_[p][0],vertical=bounds_[p][1];
        for(int x=horizontal.lo;x<c;++x)bounds_[r*W+x][0].hi=c;
        for(int x=c+1;x<horizontal.hi;++x)bounds_[r*W+x][0].lo=c+1;
        for(int y=vertical.lo;y<r;++y)bounds_[y*W+c][1].hi=r;
        for(int y=r+1;y<vertical.hi;++y)bounds_[y*W+c][1].lo=r+1;
        live_.mark(p);
    }
    Unvisited unvisited()const{return live_;}
};
}
