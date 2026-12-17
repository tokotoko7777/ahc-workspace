#pragma once
// Integer rectangle/distance proposal intervals for AHC045.
// https://atcoder.jp/contests/ahc045/tasks/ahc045_a
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

namespace ahc045_axis {

using i64 = std::int64_t;
inline i64 sq(i64 x){return x*x;}
inline int isqrt(i64 q){
    assert(0<=q && q<=(i64{1}<<52));
    i64 x=static_cast<i64>(std::sqrt(static_cast<double>(q)));
    while(sq(x+1)<=q)++x;
    while(sq(x)>q)--x;
    return static_cast<int>(x);
}
inline i64 floor_div(i64 a,i64 b){
    assert(b>0);
    const i64 d=a/b;
    return d-(a%b<0);
}
inline i64 ceil_div(i64 a,i64 b){return -floor_div(-a,b);}

// Outputs a superset. One-varying-edge constraints are exact. A two-varying-
// edge constraint first supplies a necessary bound on the squared difference;
// verify the canonical integer lengths after drawing before accepting.
class Domain {
    i64 lo_,hi_;
    std::vector<std::pair<int,int>> forbidden_;
public:
    Domain(int L,int R):lo_(L),hi_(R){}
    void reset(int L,int R){lo_=L;hi_=R;forbidden_.clear();}
    bool empty() const noexcept{return lo_>hi_;}
    void reserve(std::size_t n){forbidden_.reserve(n);}
    void intersect(i64 L,i64 R){lo_=std::max(lo_,L);hi_=std::min(hi_,R);}
    void require_at_most(int target_axis,int other_gap,int maximum){
        if(empty())return;
        if(maximum<0){lo_=1;hi_=0;return;}
        const i64 q=sq(i64{maximum}+1)-1-sq(other_gap);
        if(q<0){lo_=1;hi_=0;return;}
        const int r=isqrt(q);
        intersect(i64{target_axis}-r,i64{target_axis}+r);
    }
    void require_at_least(int target_axis,int other_gap,int minimum){
        if(empty()||minimum<=0)return;
        const i64 q=sq(minimum)-1-sq(other_gap);
        if(q<0)return;
        const int r=isqrt(q);
        forbidden_.emplace_back(target_axis-r,target_axis+r);
    }
    void require_order(int s_axis,int s_other,int l_axis,int l_other,int delta){
        assert(delta==0 || delta==1);
        if(empty())return;
        i64 rhs=-1;  // strict integer order => strict raw squared order
        if(delta==0){
            const i64 far=std::max(sq(lo_-l_axis),sq(hi_-l_axis))+sq(l_other);
            // dist_s < dist_l+1, hence D_s^2-D_l^2 < 2*dist_l+1.
            // The upper bound below is outward (can retain false positives).
            rhs=2*(i64{isqrt(far)}+1);
        }
        const i64 coef=2*(i64{l_axis}-s_axis);
        const i64 bias=sq(s_axis)-sq(l_axis)+sq(s_other)-sq(l_other);
        if(coef>0)hi_=std::min(hi_,floor_div(rhs-bias,coef));
        else if(coef<0)lo_=std::max(lo_,ceil_div(bias-rhs,-coef));
        else if(bias>rhs){lo_=1;hi_=0;}
    }
    void ranges_into(std::vector<std::pair<int,int>>& ans){
        ans.clear();
        if(empty())return;
        std::sort(forbidden_.begin(),forbidden_.end());
        i64 x=lo_;
        for(auto [l,r]:forbidden_){
            if(r<x)continue;
            if(l>hi_)break;
            if(l>x)ans.emplace_back(static_cast<int>(x),l-1);
            x=std::max(x,i64{r}+1);
            if(x>hi_)break;
        }
        if(x<=hi_)ans.emplace_back(static_cast<int>(x),static_cast<int>(hi_));
    }
    std::vector<std::pair<int,int>> ranges(){
        std::vector<std::pair<int,int>> ans;ranges_into(ans);return ans;
    }
};
}
