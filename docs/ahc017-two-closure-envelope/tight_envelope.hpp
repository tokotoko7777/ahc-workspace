#pragma once
// https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/docs/ahc017-two-closure-envelope/tight_envelope.hpp
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <span>
namespace ahc {
struct envelope_answer {
    bool exact=false;
    std::int64_t lower_sum=0;
    int affected=0,proof_vertices=0,scanned_edges=0;
};
// Dist must contain finite original labels for a connected undirected graph.
// Two independent edge DELETIONS, no opening/weight changes. A and B give
// exact singleton SSSP (distance & parent). The change spans include every
// vertex whose distance changed; extra vertices are harmless.
// - Child(parent v, callback(child)): enumerate children in the ORIGINAL SPT.
// - Parent(v,edge): return {parent vertex, weight} for incident edge.
// - Incident(v, callback(parent,weight,edge)): only edges still open after both.
// - Open(edge), Edge[]: all parent edges are incident, -1 is the root marker.
// Distances, weights nonnegative, strictly positive edge weights. INF or a
// disconnected singleton must be handled before using this proof.
template<int Capacity> struct tight_envelope {
    std::array<unsigned,Capacity> affected_tag{},checked_tag{};
    std::array<int,Capacity> h{},affected{},proof{};
    unsigned epoch=0;
    int na=0,np=0,scan=0;
    template<class Dist,class OldParent,class A,class B,class Child,class Parent,class Incident,class Open>
    envelope_answer prove(int root,std::int64_t base_sum,Dist old,OldParent old_parent,
        const A& a,const B& b, std::span<const int> killed_child, Child children, Parent parent,
        Incident incident, Open open){
        if(++epoch==0){affected_tag.fill(0);checked_tag.fill(0);++epoch;}
        na=np=scan=0;
        auto make=[&](int v){
            if(affected_tag[v]==epoch)return;
            const int d=std::max(a.distance(v),b.distance(v));
            if(d==old(v))return;
            assert(d>old(v));
            affected_tag[v]=epoch; h[v]=d;
            affected[na++]=v; base_sum+=std::int64_t(d)-old(v);
        };
        for(int v:a.changed())make(v);
        for(int v:b.changed())make(v);
        auto mark=[&](int v){
            if(v>=0&&v!=root&&checked_tag[v]!=epoch){checked_tag[v]=epoch;proof[np++]=v;}
        };
        for(int v:killed_child)mark(v);
        for(int i=0;i<na;++i){
            const int v=affected[i];
            mark(v);
            children(v,mark);
        }
        auto dist=[&](int v){return affected_tag[v]==epoch?h[v]:old(v);};
        for(int i=0;i<np;++i){
            int v=proof[i],wanted=dist(v);
            auto tight=[&](int e){
                if(e<0||!open(e))return false;
                auto [pv,w]=parent(v,e);
                return std::int64_t(dist(pv))+w==wanted;
            };
            const int ea=a.parent(v),eb=b.parent(v),ec=old_parent(v);
            if(tight(ea)||(eb!=ea&&tight(eb))||(ec!=ea&&ec!=eb&&tight(ec)))continue;
            bool found=false;
            incident(v,[&](int to,int w,int e){
                if(found)return;
                ++scan;
                if(open(e)&&std::int64_t(dist(to))+w==wanted)found=true;
            });
            if(!found)return {false,base_sum,na,np,scan};
        }
        return {true,base_sum,na,np,scan};
    }
    template<class Base> int label(int v,Base old)const {
        return affected_tag[v]==epoch?h[v]:old(v);
    }
};
} // namespace ahc
