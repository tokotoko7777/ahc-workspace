#pragma once
#include <array>
#include <cstddef>

namespace ahc {

/// Pack four fixed vectors once, then dot each against several shared rows.
/// Example: BatchDot4<128> bank(lhs); auto values = bank.dot(rhs, biases);
/// Parallel lanes are separate output values, not terms of one reduction.
template<std::size_t N>
class BatchDot4 {
public:
    using Row=std::array<double,N>;
    using Result=std::array<double,4>;
    using Left=std::array<Row,4>;

    explicit BatchDot4(const Left& lhs) noexcept {
        for(std::size_t i=0;i<N;++i) {
#if (defined(__GNUC__) || defined(__clang__)) && !defined(AHC_BATCH_DOT4_SCALAR)
            a_[i]=Lane{lhs[0][i],lhs[1][i]};
            b_[i]=Lane{lhs[2][i],lhs[3][i]};
#else
            lanes_[i]={lhs[0][i],lhs[1][i],lhs[2][i],lhs[3][i]};
#endif
        }
    }

    Result dot(const Row& rhs, const Result& bias={}) const noexcept {
#if (defined(__GNUC__) || defined(__clang__)) && !defined(AHC_BATCH_DOT4_SCALAR)
        Lane a{bias[0],bias[1]}, b{bias[2],bias[3]};
        for(std::size_t i=0;i<N;++i) {
            const Lane r{rhs[i],rhs[i]};
            a+=a_[i]*r;
            b+=b_[i]*r;
        }
        return {a[0],a[1],b[0],b[1]};
#else
        auto sum=bias;
        for(std::size_t i=0;i<N;++i)
            for(std::size_t j=0;j<4;++j) sum[j]+=lanes_[i][j]*rhs[i];
        return sum;
#endif
    }

private:
#if (defined(__GNUC__) || defined(__clang__)) && !defined(AHC_BATCH_DOT4_SCALAR)
    using Lane=double __attribute__((vector_size(16)));
    std::array<Lane,N> a_,b_;
#else
    std::array<Result,N> lanes_;
#endif
};

} // namespace ahc
