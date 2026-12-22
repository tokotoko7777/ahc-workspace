// Source: https://github.com/tokotoko7777/ahc-workspace/blob/main/library/merge-insertion-order.hpp
// https://github.com/tokotoko7777/ahc-workspace
// Comparison-budgeted stable sorting of opaque IDs. C++20 or later.
#ifndef AHC_WORKSPACE_LIBRARY_MERGE_INSERTION_ORDER_HPP
#define AHC_WORKSPACE_LIBRARY_MERGE_INSERTION_ORDER_HPP
#include <algorithm>
#include <bit>
#include <cassert>
#include <numeric>
#include <vector>
namespace ahc {
constexpr int merge_insertion_bound(int n) {
    int q = 0;
    for (int i = 1; i <= n; ++i) q += std::bit_width((3u*i - 1u) / 4u);
    return q;
}
struct certified_order {
    std::vector<int> ids;    // Increasing order, ties by increasing ID.
    std::vector<int> rank;   // Equal rank iff the observed values tie.
    int calls = 0;
    int compare(int i, int j) const { return (rank[i] > rank[j]) - (rank[i] < rank[j]); }
    std::vector<std::vector<int>> buckets() const {
        std::vector<std::vector<int>> r;
        for (int i : ids) {
            if (rank[i] == int(r.size())) r.emplace_back();
            r.back().push_back(i);
        }
        return r;
    }
};
// Compare must be a consistent *three-way* comparison on IDs 0,...,n-1.
// It may perform an expensive physical query. It must never return an unknown sign.
// Intended for small n: O(n²) auxiliary bookkeeping, <= merge_insertion_bound(n) calls.
template<class Compare>
certified_order merge_insertion_order(int n, Compare compare) {
    assert(n >= 0);
    certified_order out;
    out.ids.resize(n); out.rank.assign(n,0);
    std::iota(out.ids.begin(),out.ids.end(),0);
    std::vector<signed char> edge(std::size_t(n)*n,2);
    auto lt=[&](int i,int j) {
        assert(i!=j && edge[i*n+j]==2);
        const int s=compare(i,j);
        assert(-1<=s && s<=1);
        edge[i*n+j]=s; edge[j*n+i]=-s;
        ++out.calls;
        return s<0 || (s==0 && i<j);
    };
    using List=std::vector<int>;
    auto rec=[&](auto&& self,List ids)->List {
        const int m=int(ids.size());
        if (m<=1) return ids;
        const int start=out.calls;
        List maxima, mate(n,-1);
        for(int k=1;k<m;k+=2) {
            int x=ids[k-1], y=ids[k];
            if(lt(y,x)) std::swap(x,y);
            maxima.push_back(y); mate[y]=x;
        }
        auto upper=self(self,std::move(maxima));
        List delayed;
        for(int y:upper) delayed.push_back(mate[y]);
        if(m%2) delayed.push_back(ids.back());
        List chain=upper;
        chain.insert(chain.begin(),delayed[0]);
        for(int a=1,b=3;a<int(delayed.size());) {
            for(int j=std::min(b,int(delayed.size()))-1;j>=a;--j) {
                int lo=0,hi=int(chain.size());
                if(j<int(upper.size())) {
                    const auto at=std::find(chain.begin(),chain.end(),upper[j]);
                    assert(at!=chain.end());
                    hi=int(at-chain.begin()); // delayed[j] < upper[j] already known.
                }
                while(lo<hi) {
                    const int t=(lo+hi)/2;
                    if(lt(delayed[j],chain[t])) hi=t;
                    else lo=t+1;
                }
                chain.insert(chain.begin()+lo,delayed[j]);
            }
            const int c=b+2*a; a=b; b=c;
        }
        assert(out.calls-start<=merge_insertion_bound(m));
        return chain;
    };
    out.ids=rec(rec,std::move(out.ids));
    // Any adjacent pair must have been compared directly: otherwise a strict
    // total order swapping just those two has exactly the same answers.
    for(int k=1;k<n;++k) {
        int i=out.ids[k-1],j=out.ids[k];
        int s=edge[i*n+j];
        assert(s==-1 || (s==0 && i<j));
        out.rank[j]=out.rank[i]+(s!=0);
    }
    return out;
}
} // namespace ahc

#ifndef AHC_NO_SHORT_NAMES
using ahc::certified_order;
using ahc::merge_insertion_bound;
using ahc::merge_insertion_order;
#endif

#endif  // AHC_WORKSPACE_LIBRARY_MERGE_INSERTION_ORDER_HPP
