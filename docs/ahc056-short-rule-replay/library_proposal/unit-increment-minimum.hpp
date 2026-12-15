#ifndef AHC_RESEARCH_UNIT_INCREMENT_MINIMUM_HPP
#define AHC_RESEARCH_UNIT_INCREMENT_MINIMUM_HPP
#include <cassert>
#include <vector>

// Proposed reusable extraction from the AHC056 speed experiment.
// Counts start at zero and only increment by one. The smallest ID breaks ties.
class UnitIncrementMinimum {
    std::vector<int> counts_;
    int low_=0,first_=0,remaining_;
public:
    explicit UnitIncrementMinimum(int size):counts_(size),remaining_(size){assert(size>0);}
    int get(int i) const {return counts_[i];}
    int minimum() const {return low_;}
    int argmin() const {return first_;}
    int increment(int i){
        const int old=counts_[i]++;
        if(old!=low_)return old;
        if(--remaining_==0){
            first_=-1;++low_;
            for(int j=0;j<(int)counts_.size();++j)if(counts_[j]==low_){
                if(first_<0)first_=j;++remaining_;
            }
            assert(first_>=0);
        }else if(i==first_)while(counts_[first_]!=low_)++first_;
        return old;
    }
};
#endif
