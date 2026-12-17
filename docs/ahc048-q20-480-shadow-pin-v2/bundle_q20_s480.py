#!/usr/bin/env python3
"""Assemble the artificial-only AHC048 Q20 shadow. No compiler or benchmark subprocess."""
import argparse
import hashlib
from pathlib import Path
import sys

MATRIX="6dab5543866ec49987f7eb2f6aba2128954237e453da24e9ebfaa9734b03b473"
V1="3993c718c27f49e494e5e358edd1940f27d7543d351937d1f0de317461c745a1"
MASK="ec8ac755f8806ff3cf62ca791b684183ac07d1ad3d8229043fcfdb264eb1cc33"


def digest(data): return hashlib.sha256(data).hexdigest()


def pinned(path, sha):
    b=path.read_bytes()
    if digest(b)!=sha:
        raise ValueError(f"source SHA mismatch: {path}, expected {sha}")
    return b.decode("utf-8")


def only(s, needle):
    if s.count(needle)!=1:
        raise ValueError(f"expected a unique immutable marker: {needle!r}")
    return s.index(needle)


def until(s, left, right):
    start=only(s,left)
    stop=only(s,right)
    if not start<stop:
        raise ValueError("marker order")
    return s[start:stop]


def inclusive(s, left, stop):
    return until(s,left,stop)+stop


def patch(s, from_, to):
    only(s,from_)
    return s.replace(from_,to,1)


def assemble(matrix,live,mask,driver):
    old= inclusive(matrix,"namespace q20cert {\n","} // namespace q20cert\n")
    old_live=inclusive(live,"namespace q20cert {\n","} // namespace q20cert\n")
    if old!=old_live:
        raise ValueError("borrowed legacy proof must be byte-identical to the original v1")
    header_mark="template<bool UseMorton=false,bool Guard=true>\nDecision compute("
    prefix=matrix[:only(matrix,header_mark)]
    # Copy the observed MU producer, but remove both score proofs and all selection/publication.
    build=until(matrix,header_mark,"        // Ready means whole fixed algorithm finished.")
    build=patch(build,"""template<bool UseMorton=false,bool Guard=true>
Decision compute(int arm,const std::vector<V>& p,const std::vector<V>& y,int T,int D,
                 const std::string& old,I64 expected,int warm,TimeGate& watch){
    Decision a; a.old_hash=fnv_board(old);a.old_ready=warm;""",
    """template<bool UseMorton=true,bool Guard=false>
static Decision produce_morton(const std::vector<V>& p,const std::vector<V>& y,int T,int D,
                               int warm,TimeGate& watch){
    static_assert(UseMorton&&!Guard,"only the frozen MU search is reachable");
    Decision a; a.old_ready=warm;""")
    build+= """        need(a.nearest4==a.positive&&a.rounds==int(ladder.size()),"wide completion");
        need(bool(best)&&best->H==H&&best->O<=T,"only a complete Q20 output");
        a.peak=best->m.peak;a.pending=pending_high(*best);
        a.result=std::move(best);
        a.full=true;
        a.reason="complete";
"""
    tail=until(matrix,"    }catch(const StopClock& stop){\n        a.reason=std::string(\"cut-\")+phase_name(stop.phase);",
               "inline const std::string& chosen(")
    color=until(matrix,"inline V int_color(", "template<class S>\nvoid publish(")
    frame=until(matrix,"namespace q20matrix {\n","int old_only(const Frame& a)")
    sealed=until(matrix,"struct Sealed {\n    std::string raw;", "Decision run(std::string_view arm,const Frame& a")
    # AHC048_UNIT originally ended after the old capture main; keep its balance.
    matrix_part=prefix+build+tail+color+"} // namespace q20live\n#endif // inherited AHC048_UNIT\n\n"+frame+sealed+"} // namespace q20matrix\n\n"
    assert inclusive(matrix_part,"namespace q20cert {\n","} // namespace q20cert\n")==old
    gate_begin="struct TimeGate {\n    QClock::time_point stop;"
    gate_end="struct Budget {\n    std::array<U64,3> ticks={};"
    assert until(matrix_part,gate_begin,gate_end)==until(matrix,gate_begin,gate_end)
    assert "q20_matrix_capture_v1(" not in matrix_part
    assert "std::string& chosen(const Decision" not in matrix_part
    assert not any(row.startswith("int main(") for row in matrix_part.splitlines())

    mass=until(mask,"namespace q20mass_lab {\nusing I=", "} // namespace q20mass_lab\n\nnamespace q20mass_lab {")
    mass+="} // namespace q20mass_lab\n"
    mass=patch(mass,"Ideal integer_proof(const Plan& p,const Input& in) {",
               "template<class Poll> Ideal integer_proof(const Plan& p,const Input& in,Poll& poll) {")
    mass=patch(mass,"    for(const auto& x:p.ev) {\n        auto a=v[x.a];",
               "    unsigned event_cursor=0;\n    for(const auto& x:p.ev) {\n        if(!(event_cursor++&15u))poll();\n        auto a=v[x.a];")
    mass=patch(mass,"    for(int i=0;i<Cells;++i)if(p.final_cap[i]){\n        need(units(v[i])<=p.final_cap[i]*Q,\"integer_final_capacity\");",
               "    for(int i=0;i<Cells;++i){\n        if(!(i&15))poll();\n        if(!p.final_cap[i])continue;\n        need(units(v[i])<=p.final_cap[i]*Q,\"integer_final_capacity\");")
    mass=patch(mass,"Machine machine_proof(const Plan& plan,const Input& in,bool both) {",
               "template<class Poll> Machine machine_proof(const Plan& plan,const Input& in,bool both,Poll& poll) {")
    mass=patch(mass,"    for(const auto& x:plan.ev) {\n        const auto a=v[x.a];",
               "    unsigned event_cursor=0;\n    for(const auto& x:plan.ev) {\n        if(!(event_cursor++&15u))poll();\n        const auto a=v[x.a];")
    topo=until(mask,"namespace q20mask_lab {\nnamespace q=q20mass_lab;", "} // namespace q20mask_lab\n\n\nnamespace q20mask_lab {")
    topo+="} // namespace q20mask_lab\n"
    topo=patch(topo,"Plan plan_mask(std::string_view raw,const Input& in,Diagnostic* audit=nullptr) {",
               "template<class Poll> Plan plan_mask(std::string_view raw,const Input& in,Poll& poll,Diagnostic* audit=nullptr) {")
    topo=patch(topo,"    for(int i=0;i<Edges;++i){\n        const int x=q::number(s,\"wall_token\");",
               "    for(int i=0;i<Edges;++i){\n        if(!(i&15))poll();\n        const int x=q::number(s,\"wall_token\");")
    topo=patch(topo,"    for(;;){\n        s>>std::ws;", "    for(;;){\n        if(!(p.O&15))poll();\n        s>>std::ws;")
    if not driver.endswith("\n"):
        raise ValueError("driver LF termination")
    out=("#if defined(AHC048_UNIT) || defined(__FAST_MATH__)\n"
         "#error \"The artificial shadow requires its default strict build.\"\n#endif\n"+
         matrix_part+
         "\n#include <cfenv>\n#include <cfloat>\n#pragma GCC push_options\n"
         "#pragma GCC optimize(\"O3\",\"no-fast-math\",\"fp-contract=off\")\n"+
         mass+"\n"+topo+
         "\n#pragma GCC pop_options\n"+driver)
    if sum(row.startswith("int main(") for row in out.splitlines())!=1:
        raise ValueError("exactly one artificial main")
    return out.encode("utf-8")


def main():
    p=argparse.ArgumentParser()
    p.add_argument("--matrix",type=Path,required=True)
    p.add_argument("--live-v1",type=Path,required=True)
    p.add_argument("--topology",type=Path,required=True)
    p.add_argument("--driver",required=True,help="file, or - for stdin")
    p.add_argument("--out",required=True,help="exclusive new file, or - for stdout")
    a=p.parse_args()
    d=sys.stdin.read() if a.driver=="-" else Path(a.driver).read_bytes().decode("utf-8")
    x=assemble(pinned(a.matrix,MATRIX),pinned(a.live_v1,V1),pinned(a.topology,MASK),d)
    if a.out=="-":
        sys.stdout.buffer.write(x)
    else:
        with open(a.out,"xb") as f: f.write(x)
        print(digest(x))


if __name__=="__main__":
    main()
