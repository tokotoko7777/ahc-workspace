#!/usr/bin/env python3
"""Pinned 105 + pinned Q20 wide + opt-in complete-output same-clock integration."""
import argparse
import hashlib
from pathlib import Path

BASE="5e6da34106940d384d7e842bc53292d83b7e6a250a0ea1da3a67a82aec6437d4"
QWIDE="085faa5f13f8b36f4fccd93143eeeaab2c23da879883cb670e5082a65e604901"


def sha(x):
    return hashlib.sha256(x).hexdigest()


def txt(p,h):
    b=p.read_bytes()
    if sha(b)!=h:
        raise ValueError(("signed source differs",p,sha(b),h))
    return b.decode()


def replace(s,a,b):
    if s.count(a)!=1:
        raise ValueError(("unique patch",a,s.count(a)))
    return s.replace(a,b)


def section(s,hi,lo):
    x,a,s=s.partition(hi)
    if not a:
        raise ValueError(("missing opening anchor",hi))
    y,b,z=s.partition(lo)
    if not b:
        raise ValueError(("missing closing anchor",lo))
    return a+y


def build(old,qsrc,gate,cert,live):
    if sha(old.encode())!=BASE or sha(qsrc.encode())!=QWIDE:
        raise ValueError("wrong pinned sources")
    qp=section(qsrc,"namespace q20pool {","} // namespace q20pool")
    qp=replace(qp,"struct Budget {",gate+"\nstruct Budget {")
    qp=replace(qp,"    void work(Phase p,bool=false){++ticks[p];}",
               "    TimeGate* gate=nullptr;\n    void work(Phase p,bool eager=false){\n"
               "        ++ticks[p];\n        if(gate&&(eager||!(ticks[p]&63)))gate->poll();\n    }")
    qp+="} // namespace q20pool\n\n"
    help0=section(qsrc,"namespace q20fourfixed {","struct Proposal {")
    help0=replace(help0,"Foot full_foot(const std::vector<Recipe>& tape,int K){",
                  "Foot full_foot(const std::vector<Recipe>& tape,int K,TimeGate* watch=nullptr){")
    help0=replace(help0,"    active.fill(-1);\n    for(const auto& rec:tape){",
                  "    active.fill(-1);int poll_at=0;\n    for(const auto& rec:tape){\n"
                  "        if(watch&&!(poll_at++&15))watch->poll();")
    help0+="} // namespace q20fourfixed\n\n"
    s,hit,m=old.partition("int main(int argc,char**argv) {")
    if not hit:
        raise ValueError("old main not identified")
    s=replace(s,'#pragma GCC optimize("O3")','#pragma GCC optimize("O3")\n#include <bits/stdc++.h>')
    at='static void print_fraction(std::ostream& out,const dose48::Plate& p){'
    s=replace(s,at,qp+help0+cert+"\n"+live+"\n"+at)
    edits=(
        ("    assert(argc>=1&&argc<=4);",
         "    assert(argc>=1&&argc<=4);\n"
         "#ifdef AHC048_Q20_QA\n"
         "    if(argc==2&&std::string_view(argv[1])==\"q20-live-unit\")return q20live::unit();\n"
         "#endif"),
        ('    const std::string requested=argc==1?"q16-portfolio":argv[1];',
         '    const std::string user_mode=argc==1?"q16-portfolio":argv[1];\n'
         '    const int q20mode=user_mode=="q20-shadow"?1:user_mode=="q20-portfolio"?2:0;\n'
         '    if(q20mode&&!prefix.empty())return 1;\n'
         '#ifndef AHC048_Q20_QA\n'
         '    if(q20mode&&work)return 1;\n'
         '#endif\n'
         '    const std::string requested=q20mode?"q16-portfolio":user_mode;'),
        ("    for(auto& c:s.target)for(auto& u:c)std::cin>>u;\n    std::optional<k4dual48::Build> cross4;",
         "    for(auto& c:s.target)for(auto& u:c)std::cin>>u;\n"
         "    const bool q20_active=q20mode&&q20live::eligible(s.n,s.k,s.h,s.t);\n"
         "    if(q20_active&&work)return 1;\n"
         "    q20live::OldTiming q20ticks;\n"
         "    const auto elapsed=[&](){return q20live::micros(start,Clock::now());};\n"
         "    std::string q20fallback;\n"
         "    if(q20_active){q20ticks.input=elapsed();q20fallback=q20live::plain(s.n,s.h);}\n"
         "    try{\n"
         "    std::optional<k4dual48::Build> cross4;"),
        ("    const auto deadline=timed_end;\n    auto old=s.run(false);",
         "    const auto deadline=q20_active?start+std::chrono::milliseconds(q20live::OldEnd):timed_end;\n"
         "    if(q20_active)q20ticks.dose=elapsed();\n"
         "    auto old=s.run(false);"),
        ("    best.sum_error=double(old.score-1-1LL*s.d*(best.pours-s.h))/1e4;\n",
         "    best.sum_error=double(old.score-1-1LL*s.d*(best.pours-s.h))/1e4;\n"
         "    if(q20_active){\n"
         "        std::ostringstream seal0;\n"
         "        const auto c0=std::min(dose_score,best.absolute);\n"
         "        if(repaired&&proposed<c0)q20live::write_fraction(seal0,*repaired);\n"
         "        else if(dose_score<best.absolute)q20live::write_fraction(seal0,dose);\n"
         "        else print_integer(seal0,s.n,best);\n"
         "        q20fallback=seal0.str();q20ticks.initial=elapsed();\n"
         "    }\n"),
        ("    before_finisher=best.absolute;\n    if constexpr(arm>=16){",
         "    if(q20_active)q20ticks.palette=elapsed();\n"
         "    before_finisher=best.absolute;\n    if constexpr(arm>=16){"),
        ("        best=refit48::improve(best,s.n,s.h,s.d,s.tube,s.target,recipe,cap,refit);",
         "        if(!q20_active||now<cap)\n"
         "            best=refit48::improve(best,s.n,s.h,s.d,s.tube,s.target,recipe,cap,refit);"),
        ("    if constexpr(arm>=19){",
         "    if(q20_active)q20ticks.refit=elapsed();\n"
         "    if constexpr(arm>=19){"),
        ("        best=terminal48::finish(best,s.n,s.h,s.d,s.tube,s.target,win,tailmode,\n"
         "                       deadline-std::chrono::milliseconds(merges),terminal);",
         "        const auto terminal_cut=deadline-std::chrono::milliseconds(merges);\n"
         "        if(!q20_active||Clock::now()<terminal_cut)\n"
         "            best=terminal48::finish(best,s.n,s.h,s.d,s.tube,s.target,win,tailmode,\n"
         "                           terminal_cut,terminal);"),
        ("    if(arm>=6 && arm!=11 && Clock::now()<deadline)\n",
         "    if(q20_active)q20ticks.terminal=elapsed();\n"
         "    if(arm>=6 && arm!=11 && Clock::now()<deadline)\n"),
        ("        best=finish_sealed_tails(best,s.n,s.h,s.t,s.d,s.tube,s.target,deadline,&tail);\n",
         "        best=finish_sealed_tails(best,s.n,s.h,s.t,s.d,s.tube,s.target,deadline,&tail);\n"
         "    if(q20_active)q20ticks.tail=elapsed();\n"),
        ("    if(dose_score<best.absolute){\n        dose.print();",
         "    if(q20_active){\n"
         "        std::ostringstream sealed;\n"
         "        const bool fractional=dose_score<best.absolute;\n"
         "        if(fractional)q20live::write_fraction(sealed,dose);\n"
         "        else print_integer(sealed,s.n,best);\n"
         "        std::string original=sealed.str();\n"
         "        if(original.empty()){std::cout<<q20fallback;return 0;}\n"
         "        q20fallback=std::move(original);q20ticks.buffer=elapsed();\n"
         "        q20live::publish(q20mode,s,q20fallback,std::min(dose_score,best.absolute),warm_count,\n"
         "                         fractional?(selected?\"dose-moving\":\"dose\"):\"integer\",start,q20ticks);\n"
         "        return 0;\n"
         "    }\n"
         "    if(dose_score<best.absolute){\n        dose.print();"),
    )
    for a,b in edits:
        m=replace(m,a,b)
    z,hit,last=m.rpartition("\n}\n#endif")
    if not hit or last.strip():
        raise ValueError("old final delim")
    m=z+"\n    }catch(const std::bad_alloc&){\n"
    m+="        if(!q20_active||q20fallback.empty())throw;\n"
    m+="        std::cout<<q20fallback;std::cerr<<\"Q20LIVE old-checkpoint-allocation\\n\";return 0;\n"
    m+="    }\n}\n#endif"+last
    return (s+"int main(int argc,char**argv) {"+m).encode()


def main():
    p=argparse.ArgumentParser()
    for f in ("old","qwide","gate","cert","live","out"):
        p.add_argument("--"+f,type=Path,required=True)
    a=p.parse_args()
    b=build(txt(a.old,BASE),txt(a.qwide,QWIDE),*(getattr(a,k).read_text(encoding="utf-8") for k in ("gate","cert","live")))
    with a.out.open("xb") as f:
        f.write(b)
    print(sha(b),a.out.name)


if __name__=="__main__":
    main()
