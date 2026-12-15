#ifndef AHC_SCATTERED_CYCLE_SHIFT_HPP
#define AHC_SCATTERED_CYCLE_SHIFT_HPP
#include <cassert>
#include <cstddef>
#include <span>
#include <utility>

namespace ahc {
// Move the value at cycle[i] to cycle[(i+shift) mod size]. The board indexes
// in cycle must be distinct and scratch must not alias any of them. For a
// nonzero normalized shift, report(index,new_value) is invoked once for every
// cycle member after that cell is written. Do not mutate board/cycle in report.
template<class Board, class T, class Report>
void rotate_scattered_cycle_by(Board& board,std::span<const int> cycle,
                               int shift,std::span<T> scratch,Report report) {
    assert(cycle.size()>=2 && scratch.size()>=cycle.size());
    const int n=static_cast<int>(cycle.size());
    shift%=n;
    if(shift<0)shift+=n;
    if(!shift)return;
    for(int p=0;p<n;++p)scratch[p]=std::move(board[cycle[p]]);
    for(int p=0;p<shift;++p){
        board[cycle[p]]=std::move(scratch[p+n-shift]);
        report(cycle[p],board[cycle[p]]);
    }
    for(int p=shift;p<n;++p){
        board[cycle[p]]=std::move(scratch[p-shift]);
        report(cycle[p],board[cycle[p]]);
    }
}
}
#endif
