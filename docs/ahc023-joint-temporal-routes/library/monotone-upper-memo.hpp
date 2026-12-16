#pragma once
// https://github.com/tokotoko7777/ahc-workspace
// MIT; use the repository LICENSE.
// If a maximization problem loses available options and/or gains
// restrictions, a proved upper bound for the larger region remains valid.
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace ahc {
template<std::size_t R> class MonotoneUpperMemo {
public:
    using Word = std::uint64_t;
    using Restrictions = std::array<Word,R>;
    void clear() { ready_=false; }
    void record(std::span<const Word> availability, std::span<const int> extra,
                Restrictions restrictions, int upper_bound) {
        availability_.assign(availability.begin(), availability.end());
        for(int id:extra) {
            assert(id>=0&&std::size_t(id/64)<availability_.size());
            availability_[id/64]|=Word(1)<<(id%64);
        }
        restrictions_=restrictions; upper_bound_=upper_bound; ready_=true;
    }
    bool proves_at_most(std::span<const Word> availability, std::span<const int> extra,
                        Restrictions restrictions, int cutoff) const {
        if(!ready_||upper_bound_>cutoff||availability.size()!=availability_.size())return false;
        for(std::size_t i=0;i<R;++i)if(restrictions_[i]&~restrictions[i])return false;
        for(std::size_t i=0;i<availability.size();++i)if(availability[i]&~availability_[i])return false;
        for(int id:extra) {
            assert(id>=0&&std::size_t(id/64)<availability_.size());
            if(!(availability_[id/64]>>(id%64)&1))return false;
        }
        return true;
    }
private:
    std::vector<Word> availability_;
    Restrictions restrictions_{};
    int upper_bound_=0;
    bool ready_=false;
};
}
