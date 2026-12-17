#pragma once
// https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/docs/ahc017-two-closure-envelope/shortest_pair_cover.hpp
#include <array>
#include <bitset>
#include <cassert>
#include <cstdint>
#include <span>
#include <utility>
namespace ahc {
// The two endpoint arrays are exact distances in the SAME base snapshot.
// Positive, undirected, connected graph; only deletions in that snapshot.
// If a shortest s--t path uses uv, then s and t are in the two opposite
// tight endpoint classes. It suffices to process one class per deleted edge.
template<int V,int E> struct shortest_pair_cover {
    static_assert(1<=E&&E<=12);
    using Mask=std::bitset<V>;
    std::array<std::array<Mask,2>,E> side{};
    void add(int bit,std::span<const int> from_u,std::span<const int> from_v,int weight){
        assert(0<=bit&&bit<E&&from_u.size()==from_v.size()&&from_u.size()<=V&&weight>0);
        side[bit][0].reset();side[bit][1].reset();
        for(std::size_t s=0;s<from_u.size();++s){
            if(std::int64_t(from_u[s])+weight==from_v[s])side[bit][0].set(s);
            if(std::int64_t(from_v[s])+weight==from_u[s])side[bit][1].set(s);
        }
    }
    std::pair<unsigned,Mask> choose(int k=E)const{
        assert(0<=k&&k<=E);
        unsigned best=0;Mask keep;std::size_t least=V+1;
        for(unsigned s=0;s<(1u<<k);++s){
            Mask m;
            for(int i=0;i<k;++i)m|=side[i][(s>>i)&1u];
            if(m.count()<least){least=m.count();keep=m;best=s;}
        }
        return {best,keep};
    }
    Mask roots(unsigned directions,unsigned closed)const{
        assert((closed>>E)==0);
        Mask r;
        for(int i=0;i<E;++i)if((closed>>i)&1u)r|=side[i][(directions>>i)&1u];
        return r;
    }
    // Count an unordered pair once: if both endpoints were selected as roots,
    // assign it to the smaller endpoint. No pair involving s itself matters.
    static bool count_target(const Mask& selected,int source,int v){
        return source<v||!selected.test(v);
    }
};
} // namespace ahc
