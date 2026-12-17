#pragma once
// https://github.com/tokotoko7777/ahc-workspace/tree/research/ahc-playbook/docs/ahc045-query-flow
// MIT. Finite integer intervals linked by actual ordinal evidence.
#include <algorithm>
#include <cassert>
#include <span>
#include <utility>
#include <vector>
namespace ahc_ordinal_intervals {
// lo assigns the same order as the tie key: smaller key precedes larger.
// observed pairs (v,u) mean (length(v),v) > (length(u),u).
// Each such inequality implies x[v]>=x[u]+[v<u]. Tightening is exact for
// these difference constraints alone, not for the full geometric problem.
// Throws no partial update when observations are cyclic; returns false.
inline bool tighten(std::span<float> lo,std::span<float> hi,std::span<const std::pair<int,int>> observed) {
    if(observed.empty())return true;
    assert(lo.size()==hi.size());
    std::vector<int> local(lo.size(),-1),code,head,indegree;
    std::vector<int> dst,next;
    dst.reserve(observed.size());next.reserve(observed.size());
    auto intern=[&](int e){
        assert(e>=0&&std::size_t(e)<lo.size());
        int& z=local[e];
        if(z<0){z=code.size();code.push_back(e);head.push_back(-1);indegree.push_back(0);}
        return z;
    };
    for(auto [v,u]:observed){
        const int a=intern(v),b=intern(u);
        const int i=dst.size();dst.push_back(a);next.push_back(head[b]);head[b]=i;++indegree[a];
    }
    std::vector<int> order;order.reserve(code.size());
    for(int i=0;i<int(code.size());++i)if(!indegree[i])order.push_back(i);
    for(int i=0;i<int(order.size());++i){
        int u=order[i];
        for(int j=head[u];j>=0;j=next[j])if(!--indegree[dst[j]])order.push_back(dst[j]);
    }
    if(order.size()!=code.size())return false;
    std::vector<float> l,h;l.reserve(code.size());h.reserve(code.size());
    for(int i:code){l.push_back(lo[i]);h.push_back(hi[i]);}
    for(int u:order)for(int j=head[u];j>=0;j=next[j]){
        const int v=dst[j];const int gap=code[u]>code[v];
        l[v]=std::max(l[v],l[u]+gap);
    }
    for(auto i=order.rbegin();i!=order.rend();++i)for(int j=head[*i];j>=0;j=next[j]){
        const int u=*i,v=dst[j];const int gap=code[u]>code[v];
        h[u]=std::min(h[u],h[v]-gap);
    }
    for(int i=0;i<int(code.size());++i)if(l[i]>h[i])return false;
    for(int i=0;i<int(code.size());++i){lo[code[i]]=l[i];hi[code[i]]=h[i];}
    return true;
}
}
