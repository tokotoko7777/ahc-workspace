// Source repository: https://github.com/tokotoko7777/ahc-workspace
#pragma once
#include <algorithm>
#include <bit>
#include <cstdint>
#include <utility>
#include <vector>
namespace ahc {
class StampedU64Set {
    std::vector<std::uint64_t> keys_;
    std::vector<std::uint32_t> epochs_;
    std::uint32_t epoch_=1;
    std::size_t used_=0;
public:
    // For uniformly spread, already-hashed keys. Memory is proportional to
    // the largest round. No iteration order; all uint64_t values are valid.
    explicit StampedU64Set(std::size_t expected=0) {
        const auto n=std::bit_ceil(std::max(std::size_t{64},2*expected));
        keys_.resize(n);epochs_.resize(n);
    }
    std::size_t size()const {return used_;}
    void clear() {
        if(++epoch_==0){std::fill(epochs_.begin(),epochs_.end(),0);epoch_=1;}
        used_=0;
    }
    bool contains(std::uint64_t value)const {
        const auto mask=keys_.size()-1;
        std::size_t p=value&mask;
        while(epochs_[p]==epoch_){
            if(keys_[p]==value)return true;
            p=(p+1)&mask;
        }
        return false;
    }
    bool insert(std::uint64_t value) {
        if(used_*2>=keys_.size()) {
            auto old_keys=std::move(keys_);auto old_epochs=std::move(epochs_);
            keys_.resize(old_keys.size()*2);epochs_.assign(old_epochs.size()*2,0);
            used_=0;
            for(std::size_t i=0;i<old_keys.size();++i)
                if(old_epochs[i]==epoch_)insert(old_keys[i]);
        }
        const auto mask=keys_.size()-1;
        std::size_t p=value&mask;
        while(epochs_[p]==epoch_){
            if(keys_[p]==value)return false;
            p=(p+1)&mask;
        }
        keys_[p]=value;epochs_[p]=epoch_;++used_;return true;
    }
};
}
