#ifndef AHC017_PARENT_LEDGER
#define AHC017_PARENT_LEDGER 0
#endif
#ifndef AHC017_PARENT_STATS
#define AHC017_PARENT_STATS 0
#endif
namespace parent17 {
struct Counts{long long copied=0,parent_writes=0,parent_commits=0,trees=0,unchanged_parents=0;} counters;
struct Patch : ::Patch {
    std::array<std::uint64_t,(MAXV+63)/64> changed_bits{};
    void set(int v,int d,int e){
        parent[v]=e;dist[v]=d;
        changed_bits[v>>6]|=1ull<<(v&63);
        if constexpr(AHC017_PARENT_STATS)++counters.parent_writes;
    }
};
void commit(Distances& work,Tree& dest,const Patch& p,int style) {
    if(!p.changed)return;
    assert(p.connected);
    std::copy_n(p.dist,work.g.n,dest.dist);
    bool needs_tour=false;
    for(int i=0;i<int(p.changed_bits.size());++i){
        auto block=p.changed_bits[i];if(!block)continue;
        for(;block;block&=block-1){
            const int j=i*64+__builtin_ctzll(block);
            needs_tour|=dest.parent[j]!=p.parent[j];
            dest.parent[j]=p.parent[j];if constexpr(AHC017_PARENT_STATS)++counters.parent_commits;
        }
    }
    dest.sum=p.sum;
    if(needs_tour||style==2){dest.tour(work.g);if constexpr(AHC017_PARENT_STATS)++counters.trees;}
    else if constexpr(AHC017_PARENT_STATS)++counters.unchanged_parents;
}
}
