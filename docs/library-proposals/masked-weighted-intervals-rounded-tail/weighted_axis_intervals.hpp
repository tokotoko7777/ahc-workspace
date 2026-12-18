#ifndef AHC045_WEIGHTED_AXIS_INTERVALS_HPP
#define AHC045_WEIGHTED_AXIS_INTERVALS_HPP
#include <algorithm>
#include <cassert>
#include <cmath>
#include <limits>
#include <utility>
#include <vector>
namespace weighted_axis_intervals {
// Each supplied interval is inclusive, clipped to [lo,hi], contributes +1.
// Overlapping intervals for distinct observations contribute independently.
struct Span {int lo,length,satisfaction;};
struct Scratch {
    std::vector<std::pair<int,int>> events;
    std::vector<Span> spans;
    double ratio;
    std::vector<double> powers{1.0};
    explicit Scratch(double beta):ratio(std::exp(-beta)) {
        assert(std::isfinite(beta)&&beta>=0);
        events.reserve(320);spans.reserve(320);
    }
    void clear(){events.clear();}
    void add(int a,int b){
        assert(a<=b&&b<std::numeric_limits<int>::max());
        events.emplace_back(a,+1);events.emplace_back(b+1,-1);
    }
    void prepare(int lo,int hi) {
        assert(lo<=hi&&hi<std::numeric_limits<int>::max());
        events.emplace_back(lo,0);events.emplace_back(hi+1,0);
        spans.clear();std::sort(events.begin(),events.end());
        int value=0;
        for(size_t i=0;i<events.size();){
            const auto x=events[i].first;
            do{value+=events[i++].second;}while(i<events.size()&&events[i].first==x);
            if(i<events.size()){
                assert(x>=lo&&events[i].first<=hi+1&&value>=0);
                spans.push_back({x,events[i].first-x,value});
            }
        }
        assert(value==0&&!spans.empty());
    }
    int sample(double random) {
        assert(0<=random&&random<1&&!spans.empty());
        int best=0;
        for(auto s:spans)best=std::max(best,s.satisfaction);
        while(int(powers.size())<=best)powers.push_back(powers.back()*ratio);
        double norm=0;
        for(auto s:spans)norm+=s.length*powers[best-s.satisfaction];
        double q=random*norm;
        for(auto s:spans){
            const double per=powers[best-s.satisfaction],mass=s.length*per;
            if(q<mass)return s.lo+std::min(s.length-1,int(q/per));
            q-=mass;
        }
        // Subtraction can exhaust the scan after rounding at the upper
        // tail. A later span can have zero computed mass after underflow.
        // Clamp to the last positive span, not to the geometric endpoint.
        for(auto it=spans.rbegin();it!=spans.rend();++it){
            if(it->length>0&&powers[best-it->satisfaction]>0)
                return it->lo+(it->length-1);
        }
        assert(false && "prepare always creates a positive-mass maximum span");
        return spans.front().lo;
    }
};
} // namespace weighted_axis_intervals
#endif
