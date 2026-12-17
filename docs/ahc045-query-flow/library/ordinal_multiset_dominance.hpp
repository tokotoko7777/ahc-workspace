#pragma once
// https://github.com/tokotoko7777/ahc-workspace/tree/research/ahc-playbook/docs/ahc045-query-flow
// MIT. Certify the sum of equally many removed and inserted values using
// a known weak order, with an optional Hall-deficient witness on failure.
#include <cassert>
#include <span>
#include <vector>
#include <utility>
namespace ahc_ordinal {
struct Verdict {
    std::vector<int> matched_removed;   // per inserted position; -1 if unavailable
    std::vector<int> deficient;         // inserted positions in a Hall witness
    bool certified() const{return deficient.empty();}
};
// leq(a,b) must mean "value(a) <= value(b)". A subset of true evidence
// is sufficient for success to be sound. A failure is an exact limitation
// only when leq includes the full closed partial order under consideration.
// Indices are occurrence indices, so repeated IDs are handled as multisets.
template<class Id,class LEQ>
Verdict dominate(std::span<const Id> inserted,std::span<const Id> removed,LEQ leq){
    const int n=inserted.size();
    assert(removed.size()==inserted.size());
    Verdict o;o.matched_removed.assign(n,-1);
    std::vector<int> of(n,-1),seen(n,-1);
    std::vector<std::vector<int>> to(n);
    for(int i=0;i<n;++i)for(int j=0;j<n;++j)
        if(leq(inserted[i],removed[j]))to[i].push_back(j);
    auto find=[&](auto&& self,int i,int pass)->bool{
        if(seen[i]==pass)return false;
        seen[i]=pass;
        for(int j:to[i])if(of[j]<0||self(self,of[j],pass)){
            of[j]=i;o.matched_removed[i]=j;return true;
        }
        return false;
    };
    for(int v=0;v<n;++v)if(!find(find,v,v)){
        // The reachable inserted positions and their neighbors form an
        // alternating search forest. Every neighboring removed occurrence
        // is already matched back into this set, but v itself is unmatched.
        for(int i=0;i<=v;++i)if(seen[i]==v)o.deficient.push_back(i);
        assert(!o.deficient.empty());
        return o;
    }
    return o;
}
} // namespace ahc_ordinal
