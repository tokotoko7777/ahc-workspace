#pragma once
// Minimum positive-height shortage in one fixed-width rail, for many subsets
// of room labels. The returned quantity is area, before the contest's ×100.
#include <algorithm>
#include <bit>
#include <cassert>
#include <limits>
#include <vector>
namespace rail_subset {
class Strip {
    int width_,size_;
    std::vector<int> sum_;
    std::vector<std::pair<int,int>> first_;
public:
    Strip(const std::vector<int>& a,int w):width_(w),size_(a.size()){
        assert(w>0&&0<size_&&size_<=16);
        sum_.resize(1u<<size_);
        std::vector<int> ceil(size_);
        for(int i=0;i<size_;++i){
            assert(a[i]>0);
            ceil[i]=(a[i]+w-1)/w;
            const int r=a[i]-(ceil[i]-1)*w;
            if(ceil[i]>1)first_.emplace_back(r,i);
        }
        for(unsigned mask=1;mask<sum_.size();++mask){
            const int i=std::countr_zero(mask);
            sum_[mask]=sum_[mask&(mask-1)]+ceil[i];
        }
        std::sort(first_.begin(),first_.end());
    }
    int occupied(unsigned mask)const{return sum_[mask];}
    int loss(unsigned mask,int H)const{
        assert(mask<sum_.size()&&H>0);
        if(std::popcount(mask)>H)return std::numeric_limits<int>::max()/8;
        int remove=std::max(0,sum_[mask]-H),lost=0;
        if(remove==0)return 0;
        for(auto [w,i]:first_)if(remove&&(mask>>i&1)){
            --remove;lost+=w;
        }
        return lost+remove*width_;
    }
};
}
