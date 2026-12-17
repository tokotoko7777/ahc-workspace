#pragma once
// Observation boundary only. Deliberately no solver reference in the analysis TU.
#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace ahc045_probe {
using Edges = std::vector<std::pair<int,int>>;
using Groups = std::vector<std::vector<int>>;
struct PublicBox { int lx,rx,ly,ry; };
struct PastReply { int serial; std::vector<int> cities; Edges tree; };
struct Seam {
    int n=0,L=0,Q=0,used=0,missing=0;
    std::size_t tape_prefix=0;
    std::vector<int> quotas,known_edges; // metadata only; whole proof must be in the sealed past tape
    Groups groups; // sorted rows captured before legacy direct queries
};
struct Analysis {
    const char* status="invalid_snapshot";
    const char* history="not_applicable";
    int Q=0,u=0,missing=0,recomputed_missing=-1,global_slack=-1;
    int shape_pairs=0,group_a=-1,group_b=-1,n_block=0,b=0,rout=0,q0_group=-1,q0_size=0;
    unsigned q0=0; // local bitmask in ascending public city-id order
    std::vector<int> local_cities;
    int internal_events=0,internal_distinct=0,crossing_events=0,closed_supported=0;
    int current_proof_flags_ok=0,old_q0_guard=0,old_slot_guard=0,alt_partitions=0;
    int same_size_alternatives=0,already_asked_alternatives=0,unasked_alternatives=0;
    int old_guard_alternatives=0,guarded_candidates_top8=0;
    int guarded_distinct_top8=0,needed_possible_pairs_raw=0,needed_possible_pairs_top8=0;
    int guaranteed_pairs_top8=0,eligible_distinct_necessary_pairs=0;
    int eligible_distinct_guaranteed_pairs=0,eligible_distinct_candidate_sets=0;
    int old_query_necessary_pairs=0,old_query_guaranteed_pairs=0;
};
Analysis analyze(const Seam&,std::span<const PublicBox>,std::span<const PastReply>);
void emit(const Analysis&,std::ostream&);
void store(Seam&&) noexcept;
void capture_failed() noexcept;
bool failed() noexcept;
std::optional<Seam> take() noexcept;
void emit_error(std::ostream&,const char*) noexcept;

// Adapter depends on the *read-only* subset of the exact pinned Model.
// No method of the caller's Model is called; no pointers to model rows are retained.
template<class StockModel>
void capture(const StockModel& m,const Groups& sorted_groups,
             const std::vector<Edges>& known,int missing) noexcept {
    try {
        Seam s;
        s.n=m.n; s.L=m.limit; s.Q=m.budget; s.used=m.used; s.missing=missing;
        s.tape_prefix=m.qf_tape.size();
        s.groups=sorted_groups;
        s.quotas=m.sizes;
        s.known_edges.reserve(known.size());
        for(const auto& t:known) s.known_edges.push_back(static_cast<int>(t.size()));
        store(std::move(s));
    } catch (...) {
        capture_failed();
    }
}

// Run only after the old final stdout and old diagnostics have been written.
// The frozen stock appends to qf_tape and never edits past entries; take exact prefix.
template<class StockModel>
void analyze_after_output(const StockModel& m,std::ostream& diagnostics) noexcept {
    try {
        if(failed()){emit_error(diagnostics,"capture_failed"); return;}
        auto s=take();
        if(!s){emit_error(diagnostics,"no_capture"); return;}
        if(s->tape_prefix>m.qf_tape.size()){emit_error(diagnostics,"bad_tape_prefix"); return;}
        std::vector<PublicBox> boxes;
        boxes.reserve(m.pos.size());
        for(const auto& b:m.pos)boxes.push_back({b.lx,b.rx,b.ly,b.ry});
        std::vector<PastReply> tape;
        tape.reserve(s->tape_prefix);
        for(std::size_t i=0;i<s->tape_prefix;++i){
            const auto& r=m.qf_tape[i];
            tape.push_back({r.id,r.cities,r.tree});
        }
        emit(analyze(*s,boxes,tape),diagnostics);
    } catch (...) {
        emit_error(diagnostics,"analysis_failed");
    }
}
}
