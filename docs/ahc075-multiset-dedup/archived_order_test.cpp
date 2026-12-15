// GNU C++23. Standalone order-preserving test for finishing two cards.
// No contest input, no archived solver required.
#pragma GCC optimize("O3")
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <random>
#include <vector>
using namespace std;
struct Tail {
    int x, y, t;
    bool operator==(const Tail&) const = default;
};

// F is the inclusive prefix count of all labeled subsets of the fixed cards.
// caller must pad [-2*cap-1,-1] with 0 and [sum+1,sum+cap] with F(sum).
// 1 <= target <= 2 * F(sum), fixed cards <= 28, 1 <= cap <= 30.
Tail ordered_tail(const int* F, int sum, int target, int cap) {
    int start = 0;
    for (int x=1; x<=cap; ++x) {
        // Max reachable count with y >= x. The first feasible t never decreases.
        while (F[start] + 2*F[start-x] + F[start-2*x] < target) ++start;
        const auto G = [&](int i) { return F[i] + F[i-x]; };
        int v = max(-1, start-x);
        for (int t=start; t<=sum+x; ++t) {
            const int need = target - G(t);
            if (need < 0) break;
            if (need == 0) v = -1;
            for (int j=0; j<2 && G(v)>need; ++j) --v;
            if (G(v)>need) {
                int lo=-1, hi=v;
                while (hi-lo>1) {
                    const int mid=(lo+hi)/2;
                    if (G(mid)<=need) lo=mid;
                    else hi=mid;
                }
                v=lo;
            }
            if (G(v) == need) return {x,t-v,t};
        }
    }
    return {};
}

// Exhaustive reference: no sorting assumption on the last two cards.
// Iterate x, t, y in that order. y>t+1 has exactly the same effect as t+1.
Tail brute(const int* F, int sum, int target, int cap) {
    auto at=[&](int i){return i<0 ? 0 : F[min(i,sum)];};
    for (int x=1; x<=cap; ++x)
        for (int t=0; t<=sum+x; ++t)
            for (int y=1; y<=t+1; ++y)
                if (at(t)+at(t-x)+at(t-y)+at(t-x-y)==target)
                    return {x,y,t};
    return {};
}
uint64_t cases=0, hits=0, multisets=0;
void enumerate(vector<int>& a, int least) {
    ++multisets;
    int sum=accumulate(a.begin(),a.end(),0);
    constexpr int cap = 8;
    vector<int> buf(sum+3*cap+2);
    int* F=buf.data()+2*cap+1;
    F[0]=1;
    for (int w:a) for (int j=sum;j>=w;--j) F[j]+=F[j-w];
    partial_sum(F,F+sum+1,F); fill(F+sum+1,F+sum+cap+1,F[sum]);
    for (int s=1; s<=2*F[sum]; ++s) {
        auto r=ordered_tail(F,sum,s,cap), b=brute(F,sum,s,cap);
        if (!(r==b)) { cerr<<"mismatch: sum "<<sum<<" target "<<s<<endl; exit(1); }
        ++cases; hits += (r.x!=0);
    }
    if (a.size()>=6) return;
    for (int w=least;w<=5;w++){a.push_back(w); enumerate(a,w); a.pop_back();}
}
int main() {
    vector<int> a;
    enumerate(a,1);
    cout<<"multisets="<<multisets<<" target_checks="<<cases<<" hits="<<hits<<"\n";
}

