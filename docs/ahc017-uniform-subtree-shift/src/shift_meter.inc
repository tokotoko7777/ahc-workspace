#ifndef AHC017_SHIFT_MODE
#define AHC017_SHIFT_MODE 1
#endif
namespace shift17 {
struct Counters {
    long long calls=0,eligible=0,hit=0,zero=0,subtree=0,hit_size=0,unsupported=0,miss=0;
    long long boundary_vertices=0,boundary_arcs=0,entries=0,tight_scan=0,tight_alts=0,heap_push_avoided=0;
    long long checked=0,dist_mismatch=0,parent_mismatch=0,parent_vertices=0,connect_mismatch=0,sum_mismatch=0;
};
inline Counters stat;
inline int arm=AHC017_SHIFT_MODE;
static void print(){
    const auto& p=stat;
    std::cerr<<"shift_calls="<<p.calls<<" shift_eligible="<<p.eligible<<" shift_hit="<<p.hit
        <<" shift_zero="<<p.zero<<" shift_subtree="<<p.subtree<<" shift_hit_size="<<p.hit_size
        <<" shift_miss="<<p.miss<<" shift_no_boundary="<<p.unsupported<<" shift_vertices="<<p.boundary_vertices
        <<" shift_arcs="<<p.boundary_arcs<<" shift_entries="<<p.entries<<" shift_tight_scan="<<p.tight_scan
        <<" shift_tight_alts="<<p.tight_alts<<" shift_saved_push="<<p.heap_push_avoided
        <<" shift_cmp="<<p.checked<<" shift_dist_diff="<<p.dist_mismatch
        <<" shift_parent_diff="<<p.parent_mismatch<<" shift_parent_vertices="<<p.parent_vertices
        <<" shift_conn_diff="<<p.connect_mismatch<<" shift_sum_diff="<<p.sum_mismatch<<' ';
}
}
