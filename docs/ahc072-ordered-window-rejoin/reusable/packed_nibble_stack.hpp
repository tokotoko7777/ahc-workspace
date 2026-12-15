// Source repository: https://github.com/tokotoko7777/ahc-workspace
#pragma once
#include <bit>
#include <cassert>
#include <cstdint>
#include <utility>

namespace ahc::nibble_stack {
using Word=std::uint32_t;
constexpr unsigned height(Word x) {return (std::bit_width(x)+3u)/4u;}
constexpr Word mask(unsigned low) {
    assert(low<=8);
    return low==8?UINT32_MAX:(Word{1}<<(4u*low))-1u;
}
constexpr Word reverse(Word word,unsigned size) {
    assert(size<=8 && (word&~mask(size))==0);
    if(size==0)return 0;
    word=((word&0x0f0f0f0fu)<<4)|((word&0xf0f0f0f0u)>>4);
    return std::byteswap(word)>>(4u*(8u-size));
}
// 0 = empty; every occupied nibble is 1..15, and bottom is least significant.
constexpr std::pair<Word,Word> move_reversed(Word from,Word to,unsigned keep) {
    unsigned h=height(from),g=height(to);
    assert(keep<h && h-keep+g<=8);
    const auto upper=reverse(from>>(4u*keep),h-keep);
    return {from&mask(keep),to|(upper<<(4u*g))};
}
}
