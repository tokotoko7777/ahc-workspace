#!/usr/bin/env python3
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'parent-longtail.cpp').read_text()
cut=s.index('#ifndef AHC023_GATE_TEST_ONLY\nint main() {')
s=s[:cut]+(p/'turnstile.inc').read_text()+s[cut:]
a='    const auto stop=gate_lns::Clock::now()+std::chrono::milliseconds(A23_TOTAL);'
assert s.count(a)==1
s=s.replace(a,'''    const auto start=gate_lns::Clock::now();
    const auto totalStop=start+std::chrono::milliseconds(A23_TOTAL);
    const auto stop=totalStop-std::chrono::milliseconds(A23_TURN_ARM?A23_TURN_MS:0);''')
b='#ifdef AHC023_GATE_DIAGNOSTICS\n    std::cerr << "GATE "'
assert s.count(b)==1
s=s.replace(b,'''    if constexpr(A23_TURN_ARM){
        auto z=turn23::run(root,t,h,w,crops,adj,result,totalStop-std::chrono::milliseconds(12),A23_TURN_ARM,A23_TURN_LIMIT);
        diag.raw+=z.activeGain;
        turn23::report(z);
    }
'''+b)
(p/'engine-turn.cpp').write_text(s)
