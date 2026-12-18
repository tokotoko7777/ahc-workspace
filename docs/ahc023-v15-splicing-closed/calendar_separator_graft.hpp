#pragma once
// https://github.com/tokotoko7777/ahc-workspace
#include <array>
#include <bitset>
#include <cassert>
#include <cstdint>
#include <vector>

// A region whose only exterior neighbour is a fixed separator. Take its
// per-date opening geometry from an independently feasible donor calendar.
// The outside of the recipient stays connected; for donor-region openings
// to join it, the separator must be open or a verified path must open it.
namespace calendar_separator_graft {
template<int N,int Q>
struct Graft {
    using Mask=unsigned __int128;
    using Dates=std::array<Mask,N>;
    using Set=std::bitset<N>;
    static Mask B(int q){return Mask(1)<<q;}
    static int ls(Mask x){
        assert(x);const uint64_t a=x;
        return a?__builtin_ctzll(a):64+__builtin_ctzll(uint64_t(x>>64));
    }
    struct Stats{bool valid=false;int repairs=0,extraCells=0,visits=0;};
    static bool validSeparator(const std::array<std::vector<int>,N>& g,const Set& region,int separator,int root){
        if(region.none()||region[separator]||region[root]||root==separator)return false;
        for(size_t v=region._Find_first();v<N;v=region._Find_next(v))
            for(int u:g[v])if(!region[u]&&u!=separator)return false;
        return true;
    }
    static Stats mix(const std::array<std::vector<int>,N>& g,const Dates& recipient,const Dates& donor,
                     int t,const Set& region,int separator,int root,bool repair,Dates& answer){
        assert(t>=1&&t+1<Q&&validSeparator(g,region,separator,root));
        assert((recipient[root]&(B(t+2)-B(1)))==(B(t+2)-B(1)));
        Stats out;
        Mask needs=0;
        for(size_t v=region._Find_first();v<N;v=region._Find_next(v))needs|=donor[v];
        assert((needs&~donor[separator])==0);
        Mask missing=needs&~recipient[separator];
        if(!repair&&missing)return out;
        answer=recipient;
        for(size_t v=region._Find_first();v<N;v=region._Find_next(v))answer[v]=donor[v];
        for(;missing;missing&=missing-1){
            const int q=ls(missing);const Mask when=B(q);int bfs[N],len=1,from[N],found=-1;
            from[separator]=separator;bfs[0]=separator;
            Set seen;seen[separator]=true;
            for(int at=0;at<len&&found<0;++at){
                const int u=bfs[at];++out.visits;
                for(int v:g[u])if(!region[v]&&!seen[v]){
                    seen[v]=true;bfs[len++]=v;from[v]=u;
                    if(answer[v]&when){found=v;break;}
                }
            }
            if(found<0)return out;
            ++out.repairs;
            for(int v=from[found];;v=from[v]){
                assert(!region[v]&&!(answer[v]&when));answer[v]|=when;++out.extraCells;
                if(v==separator)break;
            }
        }
        out.valid=true;
        return out;
    }
};
} // namespace calendar_separator_graft
