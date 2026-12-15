#pragma once
#include <cstdint>

// Tracks the sum and number of unreachable labels as an external distance array
// is edited. The caller owns the array and supplies the old and new labels.
namespace ahc {
struct DistanceLedger {
  std::int64_t sum;
  int missing;
  const int infinity;
  constexpr void replace(int before,int after) {
    sum+=std::int64_t(after)-before;
    missing+=(after==infinity)-(before==infinity);
  }
  constexpr bool all_reached()const{return missing==0;}
};
}
