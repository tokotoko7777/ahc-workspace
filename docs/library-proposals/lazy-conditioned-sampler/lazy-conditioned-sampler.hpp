#pragma once
// Generic sampler proposal. Not installed in the workspace library.
// Hides every variable outside the current predicate's declared support.
#include <array>
#include <cstdint>
#include <limits>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ahc_lazy_conditioned_sampler {
enum class Outcome { accepted, rejected, exhausted };
enum class Mode { lazy, eager };
struct Work {
    uint64_t draws=0;
    uint64_t predicates=0;
};
template<class Value, std::size_t N> class Plan {
    static_assert(N>0);
public:
    using World=std::array<Value,N>;
    using Support=std::vector<std::size_t>;
    using Schedule=std::vector<std::size_t>;
    class Observed {
        const World& values_;
        const Support& support_;
        friend class Plan;
        Observed(const World& v,const Support& s):values_(v),support_(s){}
    public:
        std::size_t size() const noexcept{return support_.size();}
        std::size_t variable(std::size_t i)const{return support_.at(i);}
        const Value& operator[](std::size_t i)const{return values_[variable(i)];}
    };
private:
    std::vector<Support> supports_;
    Schedule schedule_;
    void validate() const{
        if(schedule_.size()!=supports_.size())throw std::invalid_argument("predicates must form a permutation");
        std::vector<unsigned char> seen(supports_.size());
        for(auto ix:schedule_){
            if(ix>=supports_.size()||seen[ix])throw std::invalid_argument("invalid predicate permutation");
            seen[ix]=1;
            for(auto v:supports_[ix])if(v>=N)throw std::out_of_range("declared support variable");
        }
    }
public:
    Plan(std::vector<Support> support,Schedule schedule)
      :supports_(std::move(support)),schedule_(std::move(schedule)){validate();}

    // draw(attempt,variable) must be a pure function for reproducibility; for
    // independent prior variables give each pair its own deterministic RNG.
    // pred(index,Observed) sees only assigned support in caller order. It
    // may veto a draw only from those values, not from an unseen variable.
    // Successful probes commit an entire World; no output mutation on a
    // false predicate or exhausted cumulative draw budget. No allocation
    // in the hot loop. Value is default constructible and move assignable.
    template<class Draw,class Pred>
    Outcome attempt(uint64_t id,World& out,Draw&& draw,Pred&& pred,Work& stats,
                    uint64_t draw_budget=std::numeric_limits<uint64_t>::max(),
                    Mode mode=Mode::lazy) const {
        World values;
        std::array<bool,N> filled{};
        auto need=[&](std::size_t i){
            if(filled[i])return true;
            if(stats.draws>=draw_budget)return false;
            values[i]=draw(id,i);++stats.draws;filled[i]=true;
            return true;
        };
        auto complete=[&]{
            for(std::size_t j=0;j<N;++j)if(!need(j))return false;
            return true;
        };
        if(mode==Mode::eager&&!complete())return Outcome::exhausted;
        for(auto q:schedule_){
            for(auto i:supports_[q])if(!need(i))return Outcome::exhausted;
            if(stats.predicates==std::numeric_limits<uint64_t>::max())throw std::overflow_error("predicate counter");
            ++stats.predicates;
            if(!pred(q,Observed(values,supports_[q])))return Outcome::rejected;
        }
        if(mode==Mode::lazy&&!complete())return Outcome::exhausted;
        out=std::move(values);
        return Outcome::accepted;
    }
};
}
