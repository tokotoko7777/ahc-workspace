#!/usr/bin/env python3
"""Artificial-only live Q20 matrix assembler. Never modifies the three inputs."""
import argparse
from hashlib import sha256
from pathlib import Path

LIVE = "3993c718c27f49e494e5e358edd1940f27d7543d351937d1f0de317461c745a1"
INDEX = "dbff92fc6d54c3975f267f1e4d58db57158cffdaa38908ff3d99a383df96d88d"
ADAPTER = "640d73f6a429498dad33cd0481227d19e801ffeb4b0f38edc20fe05c6bfc625c"


def checked(path, expect):
    x=path.read_bytes()
    if sha256(x).hexdigest()!=expect:
        raise SystemExit(f"bad SHA: {path}")
    return x.decode("utf-8")


def replace(x,a,b):
    if x.count(a)!=1:
        raise SystemExit(f"expected exactly one pinned token, found {x.count(a)}: {a[:160]!r}")
    return x.replace(a,b,1)


def assemble(orig, header, cache, driver):
    # The original tail remains an internal old-only runner. The new main
    # cannot pass through an arbitrary mode, target, or input to it.
    orig=replace(orig,"#include <climits>\n","#include <climits>\n\n"+header+"\n")
    orig=replace(orig,"int main(int argc,char**argv) {",
                 "static int q20_matrix_capture_v1(int argc,char**argv) {")
    # Single common instrumented clock. Keep original clock check, threshold
    # and exception intact; use a nonthrowing callback for the fixed header.
    orig=replace(orig,'''    U64 polls=0,hits=0;
    void poll(){
        ++polls;
        if(synthetic && *synthetic==phase && ++hits>=static_cast<U64>(std::max(1,synthetic_after)))
            throw StopClock{phase};
        if(live&&QClock::now()>=stop)throw StopClock{phase};
    }
''','''    U64 polls=0,hits=0;
    std::array<U64,8> by_phase={};
    bool due() noexcept {
        ++polls;
        ++by_phase[static_cast<unsigned>(phase)];
        if(synthetic && *synthetic==phase && ++hits>=static_cast<U64>(std::max(1,synthetic_after)))
            return true;
        return live&&QClock::now()>=stop;
    }
    void poll(){if(due())throw StopClock{phase};}
''')
    cache=replace(cache,"    Status rebuild(const std::vector<V>& p,Work& work,Stop& stop,",
                   "    template<class Poll>\n    Status rebuild(const std::vector<V>& p,Work& work,Poll& stop,")
    cache=replace(cache,"    Answer one(V y,Work& work,Stop& stop,int number) const {",
                   "    template<class Poll>\n    Answer one(V y,Work& work,Poll& stop,int number) const {")
    orig=replace(orig,"} // namespace q20cert\n",
                 "} // namespace q20cert\n\n"+cache+"\n")
    orig=replace(orig,'''    int max_O=0,peak=0,pending=0,old_ready=0;
    Budget::CapEvidence last_cap;''','''    int max_O=0,peak=0,pending=0,old_ready=0,base_O=-1;
    q20morton::Work morton;
    U64 three_trace=0x74c6f4a4ab38e7eaULL;
    std::array<U64,1001> three_prefix={};
    Budget::CapEvidence last_cap;''')

    orig=replace(orig,'''Decision compute(int arm,const std::vector<V>& p,const std::vector<V>& y,int T,int D,
                 const std::string& old,I64 expected,int warm,TimeGate& watch){''','''struct MatrixPoll {
    TimeGate& clock;
    bool here(q20morton::Edge,U64,int=-1) noexcept {return clock.due();}
};
template<bool UseMorton=false,bool Guard=true>
Decision compute(int arm,const std::vector<V>& p,const std::vector<V>& y,int T,int D,
                 const std::string& old,I64 expected,int warm,TimeGate& watch){''')
    orig=replace(orig,'''        if(warm<18){a.reason="old-warm-incomplete";return a;}
        watch.enter(QPhase::Setup);
        const Search three(p,Q,work,c3);
''','''        if constexpr(Guard)if(warm<18){a.reason="old-warm-incomplete";return a;}
        watch.enter(QPhase::Setup);
        MatrixPoll bridge{watch};
        const auto three=[&](){
            if constexpr(UseMorton){
                q20morton::Exact3 b;
                const auto state=b.rebuild(p,a.morton,bridge);
                if(state==q20morton::Status::stopped)throw StopClock{watch.phase};
                if(state==q20morton::Status::allocation_failure)throw std::bad_alloc{};
                need(state==q20morton::Status::ok,"Morton Q20 build domain");
                return b;
            }else return Search(p,Q,work,c3);
        }();
''')
    orig=replace(orig,'''            const auto z=three.one(y[j],caps,work,c3);
            tape.push_back(z.rec);d3[j]=z.d;sqrt3[j]=roots_of(z.d);
            cost0.low+=sqrt3[j].low;cost0.hi+=sqrt3[j].hi;
            ++a.nearest3;''','''            const auto z=[&](){
                if constexpr(UseMorton){
                    const auto a3=three.one(y[j],a.morton,bridge,j);
                    if(a3.status==q20morton::Status::stopped)throw StopClock{watch.phase};
                    need(a3.status==q20morton::Status::ok&&bool(a3.hit),"Morton Q20 exact query");
                    return a3.hit->pick;
                }else return three.one(y[j],caps,work,c3);
            }();
            tape.push_back(z.rec);d3[j]=z.d;sqrt3[j]=roots_of(z.d);
            cost0.low+=sqrt3[j].low;cost0.hi+=sqrt3[j].hi;
            trace_add(a.three_trace,U64(z.d));
            trace_add(a.three_trace,q20morton::pack(z.rec));
            a.three_prefix[++a.nearest3]=a.three_trace;''')
    orig=replace(orig,"        a.max_O=base_q20->O;\n",
                      "        a.base_O=a.max_O=base_q20->O;\n")
    orig=replace(orig,'''    }catch(const std::runtime_error& failure){
        a.reason="uncertified";a.selected=false;a.result.reset();
#ifdef AHC048_Q20_QA
        std::cerr<<"Q20QA_FAILURE "<<failure.what()<<'\\n';
#else
        (void)failure;
#endif
    }''','''    }catch(const std::runtime_error& failure){
        a.reason="uncertified";a.selected=false;a.result.reset();
        a.matrix_error=failure.what();
    }''')
    orig=replace(orig,'    std::string reason="not-started";\n    std::optional<Finished> result;',
                 '    std::string reason="not-started",matrix_error;\n    std::optional<Finished> result;')
    # Honour v1's OLD clock scheme. Intercept ONLY the final handoff before
    # any Q20 computation. Preserve bytes, score and raw original warm value.
    keep_start="template<class S>\nvoid publish(int arm,const S& s,const std::string& old,I64 score,int warm,const char* family,"
    only_tail="\n#ifdef AHC048_Q20_QA\nint unit(){"
    assert orig.count(keep_start)==orig.count(only_tail)==1
    k0,k1=orig.index(keep_start),orig.index(only_tail)
    assert k0<k1
    orig=orig[:k0]+'''template<class S>
void publish(int arm,const S& s,const std::string& old,I64 score,int warm,const char* family,
             QClock::time_point origin,OldTiming stamps){
    need(arm==1&&eligible(s.n,s.k,s.h,s.t)&&!old.empty(),"artificial v1 capture handoff");
    const auto begin=QClock::now();
    std::cout<<old;
    std::cerr<<"Q20MATRIX_CAPTURE"
             <<" K="<<s.k<<" H="<<s.h<<" T="<<s.t<<" D="<<s.d
             <<" old_score="<<score<<" warm_observed="<<warm<<" old_path="<<family
             <<" old_fnv="<<q20fourfixed::fnv_board(old)
             <<" old_buffer_us="<<stamps.buffer<<" prior_q_begin_us="<<micros(origin,begin)<<'\\n';
}
'''+orig[k1:]
    return orig + "\n" + driver


def main():
    pa=argparse.ArgumentParser()
    pa.add_argument("--live-v1",type=Path,required=True)
    pa.add_argument("--index-header",type=Path,required=True)
    pa.add_argument("--exact-adapter",type=Path,required=True)
    pa.add_argument("--out",type=Path,required=True)
    a=pa.parse_args()
    d=(Path(__file__).resolve().parent/"q20_morton_timed_driver.inc").read_text(encoding="utf-8")
    x=assemble(checked(a.live_v1,LIVE),checked(a.index_header,INDEX),
               checked(a.exact_adapter,ADAPTER),d).encode("utf-8")
    with a.out.open("xb") as f:
        f.write(x)
    print(sha256(x).hexdigest(),a.out)


if __name__=="__main__":
    main()
