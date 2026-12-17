#pragma once
// AHC library proposal. Source: https://github.com/tokotoko7777/ahc-workspace
#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <limits>
#include <span>

namespace ahc {
template<std::size_t Cells>
class TimedTrailDepth {
 public:
    static constexpr int missing = std::numeric_limits<int>::max() / 4;
    struct Undo { int cell, previous; };

    // Before every fixed-length segment. Position zero is the head.
    void reset(std::span<const int> initial_head_first) {
        initial_.fill(missing);
        latest_.fill(-missing);
        assert(initial_head_first.size() < std::size_t(missing));
        for (std::size_t i=0; i<initial_head_first.size(); ++i) {
            const int cell=initial_head_first[i];
            assert(valid(cell));
            initial_[cell]=std::min(initial_[cell],int(i));
        }
    }

    // A value >= current length means the cell has left the trail.
    // Query at the current time, before the next visit.
    int depth(int cell,int time) const {
        assert(valid(cell)&&time>=0&&time<missing);
        return std::min(time+initial_[cell],time-latest_[cell]);
    }

    // Inputs are the actual integer time of a visit (first new visit at 1).
    // Roll back LIFO before choosing a sibling in a branching search.
    Undo visit(int cell,int time) {
        assert(valid(cell)&&time>0&&time<missing&&time>latest_[cell]);
        const Undo u{cell,latest_[cell]};
        latest_[cell]=time;
        return u;
    }

    void undo(Undo u) {
        assert(valid(u.cell));
        latest_[u.cell]=u.previous;
    }

 private:
    std::array<int,Cells> initial_{}, latest_{};
    static constexpr bool valid(int c) { return c>=0&&std::size_t(c)<Cells; }
};
}
