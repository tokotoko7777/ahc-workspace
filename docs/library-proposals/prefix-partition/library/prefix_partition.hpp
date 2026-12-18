#pragma once

#include <cstdint>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace ahc {
// Equal, complete prefixes may share a state. Per-item data ignored by step()
// (e.g. its prior Bayesian mixing weight) must live outside the returned state.
// If prefixes later diverge, advance() splits them, never merging different old
// prefixes, even when their states happen to be equal numerically.
//
// Repository: https://github.com/tokotoko7777/ahc-workspace
template<class State, std::size_t Alphabet>
class PrefixPartition {
    static_assert(Alphabet > 0,"PrefixPartition needs a nonempty alphabet");
    using Index=uint32_t;
    struct Link {
        uint16_t epoch=0;
        Index next=0;
    };
    static std::size_t validate(std::size_t items){
        if(items>std::numeric_limits<Index>::max()
            ||items>std::numeric_limits<std::size_t>::max()/Alphabet)
            throw std::length_error("PrefixPartition item count");
        return items;
    }
    std::vector<State> state_,scratch_;
    std::vector<Index> path_,next_path_;
    std::vector<Link> keys_;
    uint16_t epoch_=0;
public:
    explicit PrefixPartition(std::size_t items,State initial)
        :path_(validate(items)),next_path_(items),keys_(items*Alphabet) {
        state_.reserve(items);
        scratch_.reserve(items);
        if(items)state_.push_back(std::move(initial));
    }

    std::size_t size()const noexcept {return path_.size();}
    std::size_t groups()const noexcept {return state_.size();}
    std::size_t group_of(std::size_t i)const {return path_.at(i);}
    // Reference stays valid until next successful advance().
    const State& at(std::size_t i)const {return state_[group_of(i)];}

    // Range supports size() and [] and stores integer labels in [0, Alphabet).
    // f(const State&, label) returns the next state; it must not mutate the
    // incoming state or have side effects depending on which item was first.
    // Invalid labels and throwing f leave all visible item states unchanged.
    template<class Range,class F>
    void advance(const Range& labels,F&& f){
        using Label=std::remove_cv_t<std::remove_reference_t<decltype(labels[0])>>;
        static_assert(std::is_integral_v<Label>,"PrefixPartition labels must be integers");
        if(labels.size()!=size())throw std::invalid_argument("PrefixPartition label count");
        for(std::size_t i=0;i<size();++i)
            if(static_cast<std::size_t>(labels[i])>=Alphabet)
                throw std::out_of_range("PrefixPartition label");
        if(epoch_==std::numeric_limits<uint16_t>::max()){
            for(auto& k:keys_)k.epoch=0;
            epoch_=0;
        }
        ++epoch_;
        scratch_.clear();
        for(std::size_t i=0;i<size();++i){
            const auto old=path_[i];
            const auto label=static_cast<std::size_t>(labels[i]);
            auto& k=keys_[std::size_t(old)*Alphabet+label];
            if(k.epoch!=epoch_){
                const auto x=static_cast<Index>(scratch_.size());
                scratch_.push_back(f(std::as_const(state_[old]),label));
                k={epoch_,x};
            }
            next_path_[i]=k.next;
        }
        state_.swap(scratch_);
        path_.swap(next_path_);
    }
};
}
