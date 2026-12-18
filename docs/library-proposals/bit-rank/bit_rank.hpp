#pragma once
// https://github.com/tokotoko7777/ahc-workspace
#include <cstdint>
namespace ahc {
// Portable arithmetic, no required POPCNT/PDEP instruction.
constexpr unsigned bit_count32(std::uint32_t x) noexcept {
    x-=(x>>1)&0x55555555U;
    x=(x&0x33333333U)+((x>>2)&0x33333333U);
    x=(x+(x>>4))&0x0f0f0f0fU;
    return unsigned(std::uint32_t(x*0x01010101U)>>24);
}
constexpr unsigned bit_count64(std::uint64_t x) noexcept {
    x-=(x>>1)&0x5555555555555555ULL;
    x=(x&0x3333333333333333ULL)+((x>>2)&0x3333333333333333ULL);
    x=(x+(x>>4))&0x0f0f0f0f0f0f0f0fULL;
    return unsigned(std::uint64_t(x*0x0101010101010101ULL)>>56);
}
// Zero-based rank, from least to most significant. Missing rank returns
// the word width (including an empty mask), never passes zero to ctz.
inline unsigned bit_select32(std::uint32_t x,unsigned rank) noexcept {
    if(rank>=32)return 32;
    while(rank&&x){x&=x-1;--rank;}
    return x?unsigned(__builtin_ctzll(static_cast<unsigned long long>(x))):32;
}
inline unsigned bit_select64(std::uint64_t x,unsigned rank) noexcept {
    if(rank>=64)return 64;
    while(rank&&x){x&=x-1;--rank;}
    return x?unsigned(__builtin_ctzll(static_cast<unsigned long long>(x))):64;
}
// Word order: the first word occupies bits 0..63. Invalid rank returns
// 128 independently of which word is empty.
inline unsigned bit_select128(std::uint64_t lo,std::uint64_t hi,unsigned rank) noexcept {
    if(rank>=128)return 128;
    if(rank==0)return lo?bit_select64(lo,0):64+bit_select64(hi,0);
    const unsigned n=bit_count64(lo);
    return rank<n?bit_select64(lo,rank):64+bit_select64(hi,rank-n);
}
}
