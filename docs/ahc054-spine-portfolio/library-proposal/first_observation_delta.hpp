#pragma once

#include <algorithm>
#include <climits>
#include <optional>

// Return the first public observation that changes when some fixed hidden
// values change. A negative index means "already public before turn zero"; a
// changed value there is incompatible with the replay. No new observation
// before the reference ends is represented by completed.
// Assumption: with equal public history and common external random events,
// the next cells read (including sequential reads within a turn), action and
// stored internal state are identical.
namespace ahc {
template<class FirstRead, class Changed>
std::optional<int> first_observation_delta(int completed, int values, FirstRead&& when, Changed&& differs) {
    int first=completed;
    for(int i=0;i<values;++i)if(differs(i)) {
        const int t=when(i);
        if(t<0)return std::nullopt;
        first=std::min(first,t);
    }
    return first;
}
}
