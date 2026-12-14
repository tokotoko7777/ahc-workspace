#pragma GCC optimize("O3")
#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <vector>

// Independent finite certificate: enumerate multisets, NOT just their
// first n-1 cards. Propagate exact-sum counts, not cumulative counts.
struct Certificate {
    int n, cap;
    std::array<std::array<uint32_t,75>,21> ways{};
    std::vector<bool> seen;
    uint64_t leaves=0;
    Certificate(int count,int limit): n(count),cap(limit),seen((1u<<count)+1) {
        ways[0][0]=1;
    }
    void visit(int depth,int sum,int least) {
        if(depth==n) {
            ++leaves;
            uint32_t count=0;
            for(int x=0;x<=sum;++x) {
                count+=ways[depth][x];
                seen[count]=true;
            }
            return;
        }
        for(int w=least;sum+(n-depth)*w<=cap;++w) {
            auto& out=ways[depth+1];
            std::fill_n(out.begin(),sum+w+1,0);
            for(int x=0;x<=sum;++x) {
                out[x]+=ways[depth][x];
                out[x+w]+=ways[depth][x];
            }
            visit(depth+1,sum+w,w);
        }
    }
};
int main() {
    for(auto [n,cap]:{std::pair{19,70},std::pair{20,74}}) {
        Certificate c(n,cap);
        c.visit(0,0,1);
        auto covered=std::count(c.seen.begin()+1,c.seen.end(),true);
        std::cout<<"n="<<n<<" total_weight<="<<cap<<" multisets="<<c.leaves<<" covered="<<covered<<" expected="<<(1u<<n)<<'\n';
        if(covered!=(1u<<n)) return 1;
    }
}
