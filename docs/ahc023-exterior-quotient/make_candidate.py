from pathlib import Path
p=Path(__file__).parent
s=(p/"incumbent.cpp").read_text()
h=(p/"boundary.hpp").read_text().replace("#pragma once\n","",1)
s='''#ifndef COMPACT_PLANT
#define COMPACT_PLANT 0
#endif
#ifndef BOUNDARY_SHARE
#define BOUNDARY_SHARE 0
#endif
#ifndef BOUNDARY_MS
#define BOUNDARY_MS 0
#endif
#ifndef BOUNDARY_WINDOW
#define BOUNDARY_WINDOW 20
#endif
#ifndef BOUNDARY_SIZE
#define BOUNDARY_SIZE 12
#endif
#ifndef BOUNDARY_ARMS
#define BOUNDARY_ARMS 2
#endif
#ifndef AHC023_BUDGET
#define AHC023_BUDGET 1700
#endif
'''+h+"\n"+s
key="class PhaseAccess {"
assert key in s
s=s.replace(key,(p/"local.part").read_text()+"\n"+key,1)
key="    // Test hook: predictor for one concrete planting date on a fixed outside."
assert key in s
s=s.replace(key,(p/"regional.part").read_text()+"\n"+(p/"compact.part").read_text()+"\n"+key,1)
s=s.replace('chrono::milliseconds(1700);','chrono::milliseconds(AHC023_BUDGET);')
s=s.replace('''        auto [gain,tries]=real.append(candidate,stop);
        plan.diag.raw+=gain;''','''        if constexpr(COMPACT_PLANT){
            const auto [n,d]=real.movePlantLater(stop-chrono::milliseconds(15));
            candidate=real.tasks();
#ifdef AHC023_GATE_DIAGNOSTICS
            cerr<<"SHIFT "<<n<<' '<<d<<'\\n';
#endif
        }
        auto [gain,tries]=real.append(candidate,stop-chrono::milliseconds(BOUNDARY_MS));
        plan.diag.raw+=gain;
        if constexpr(BOUNDARY_MS>0){
            LocalMeter loops;
            plan.diag.raw+=real.joint(candidate,parent,stop,loops);
#ifdef AHC023_GATE_DIAGNOSTICS
            cerr<<"REGION "<<loops.tries<<' '<<loops.accepted<<' '<<loops.gain<<' '
                <<loops.frames<<' '<<loops.proposals<<' '<<loops.cleared<<' '<<loops.alternates
                <<' '<<loops.unsafe<<' '<<loops.orders<<' '<<loops.rollback<<'\\n';
#endif
        }''')
(p/"research.cpp").write_text(s)
