#include "recourse_observer.hpp"
#include <cassert>
#include <iostream>
#include <string_view>
#include <vector>
using namespace ahc045_probe;

int main() {
    Seam old;
    old.n=6;old.L=4;old.Q=8;old.used=2;old.missing=2;old.tape_prefix=2;
    old.quotas={3,3};old.known_edges={0,0};old.groups={{2,4,5},{0,1,3}};
    std::vector<PublicBox> boxes{{13,26,12,17},{0,0,20,20},{13,13,8,8},
                                 {16,16,27,27},{7,7,10,10},{9,9,5,5}};
    std::vector<PastReply> inside{{1,{0,2,3},{{0,2},{0,3}}},{2,{1,4,5},{{1,4},{4,5}}}};
    const auto result=analyze(old,boxes,inside);
    assert(std::string_view(result.status)=="ok_observation_only");
    assert(std::string_view(result.history)=="closed_bounded"&&result.closed_supported);
    assert(result.b==2&&result.q0_group==0&&result.q0_size==3&&result.q0==52&&result.rout==0);
    assert(result.same_size_alternatives==19&&result.already_asked_alternatives==2&&result.unasked_alternatives==17);
    assert(result.old_slot_guard==1&&result.old_q0_guard==1&&result.current_proof_flags_ok==1);
    assert(result.old_guard_alternatives==1&&result.guarded_candidates_top8==2);
    assert(result.old_query_necessary_pairs==1&&result.old_query_guaranteed_pairs==1);
    assert(result.needed_possible_pairs_raw==1&&result.eligible_distinct_candidate_sets==1);
    assert(result.eligible_distinct_necessary_pairs==1&&result.eligible_distinct_guaranteed_pairs==1);

    auto known=old;
    known.known_edges[0]=2;known.used=3;known.tape_prefix=3;known.missing=1;
    auto appended=inside;
    appended.push_back({3,{2,4,5},{{2,5},{4,5}}});
    const auto sole=analyze(known,boxes,appended);
    assert(std::string_view(sole.status)=="ok_observation_only");
    assert(sole.b==1&&sole.q0==11&&sole.old_guard_alternatives==0);
    assert(std::string_view(sole.history)=="closed_exceeds_two"&&!sole.closed_supported);

    auto open=old;
    open.n=7;open.groups.push_back({6});open.known_edges.push_back(0);open.quotas.push_back(1);
    open.used=3;open.tape_prefix=3;
    auto more=boxes;more.push_back({10000,10000,10000,10000});
    appended=inside;
    appended.push_back({3,{0,2,6},{{0,2},{0,6}}});
    // Force the exact same pair through the structural API: adding a singleton
    // can make the public shortlist nominate a different pair, so keep it out
    // by a separated synthetic centroid that is not nearer than A,B.
    const auto crossing=analyze(open,more,appended);
    assert(std::string_view(crossing.status)=="ok_observation_only");
    assert(crossing.group_a==0&&crossing.group_b==1&&crossing.crossing_events==1);
    assert(std::string_view(crossing.history)=="open");
    assert(crossing.needed_possible_pairs_top8==1&&crossing.eligible_distinct_necessary_pairs==0);

    Seam tie;
    tie.n=7;tie.L=4;tie.Q=4;tie.used=0;tie.missing=2;tie.tape_prefix=0;
    tie.quotas={4,3};tie.known_edges={0,0};tie.groups={{0,1,2,3},{4,5,6}};
    std::vector<PublicBox> line;
    for(int x:{10,11,12,3,0,1,2})line.push_back({x,x,0,0});
    const auto exact_tie=analyze(tie,line,{});
    assert(std::string_view(exact_tie.status)=="ok_observation_only");
    assert(exact_tie.q0_size==4&&exact_tie.unasked_alternatives==34);
    // Adding x=3 has lower cross distance exactly equal to the internal bottleneck, 1.
    // Strictly separated alternatives add x=10,11,12; the equal lower bound is NOT credit.
    assert(exact_tie.old_guard_alternatives==3&&exact_tie.guarded_distinct_top8==3);
    assert(exact_tie.needed_possible_pairs_top8==0);

    auto dos=old;
    dos.Q=3;
    const auto bad_room=analyze(dos,boxes,inside);
    assert(std::string_view(bad_room.status)=="global_reserve_mismatch");
    auto false_proof=old;
    false_proof.known_edges[0]=2;false_proof.missing=1;
    const auto bad_evidence=analyze(false_proof,boxes,inside);
    assert(std::string_view(bad_evidence.status)=="old_evidence_mismatch");
    auto bad_tape=inside;
    bad_tape[1].tree={{1,4},{4,3}};
    assert(std::string_view(analyze(old,boxes,bad_tape).status)=="invalid_prior_tape");

    // Same city's two slots and conditions must not mutate any supplied bytes.
    assert(old.groups==Groups({{2,4,5},{0,1,3}}));
    assert((inside[0].tree==Edges{{0,2},{0,3}}));
    std::cout<<"observer contracts: planned pure fixture assertions passed\n";
}
