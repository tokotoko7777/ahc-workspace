#ifndef AHC_WINDOW_INVOLUTION_HPP
#define AHC_WINDOW_INVOLUTION_HPP
#include <array>
#include <cstddef>
namespace ahc {
template<std::size_t N,class I>
constexpr std::array<I,N> window_involution_right(const std::array<I,N>& a,
    const std::array<I,N>& mid,const std::array<I,N>& b){
    std::array<I,N> c{};
    for(std::size_t x=0;x<N;++x)c[mid[x]]=b[mid[a[x]]];
    return c;
}
template<std::size_t N,class I>
constexpr std::array<I,N> window_involution_left(const std::array<I,N>& a,
    const std::array<I,N>& mid,const std::array<I,N>& b){
    std::array<I,N> iv{},c{};
    for(std::size_t x=0;x<N;++x)iv[mid[x]]=x;
    for(std::size_t x=0;x<N;++x)c[x]=iv[b[mid[a[x]]]];
    return c;
}
}
#endif
