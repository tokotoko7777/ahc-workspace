from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'incumbent.cpp').read_text()
defs='''// Terminal certified leaf exchange. Original solver control is left unchanged until the end.
// Base: https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/docs/ahc045-boundary-swap/candidate.cpp
#ifndef SB_LATE
#define SB_LATE 1
#endif
#ifndef SB_LATE_BIG
#define SB_LATE_BIG 0
#endif
#ifndef SB_LATE_LEAVES
#define SB_LATE_LEAVES 1
#endif
#ifndef SB_LATE_PACK
#define SB_LATE_PACK 3
#endif
#ifndef SB_LATE_Q
#define SB_LATE_Q 56
#endif
#ifndef SB_REDIRECT
#define SB_REDIRECT 0
#endif
#ifndef SB_TERMINAL_INIT_TRIALS
#define SB_TERMINAL_INIT_TRIALS 22000
#endif
#ifndef SB_TERMINAL_INIT_STALE
#define SB_TERMINAL_INIT_STALE 2600
#endif
#ifndef SB_LATE_MS
#define SB_LATE_MS 34
#endif
'''
s=defs+s
h=(p.parent/'proposal/optional_weight_matching.hpp').read_text().replace('#pragma once\n','')
a='#pragma GCC optimize("O3")'
assert s.count(a)==1
s=s.replace(a,a+'\n'+h,1)
a='#ifndef AHC045_UNIT\nint main()'
assert s.count(a)==1
patch=(p/'late_pair.inc').read_text()
patch=patch.replace('#ifdef AHC045_DIAGNOSTIC','#if defined(AHC045_DIAGNOSTIC) || defined(AHC045_LATE_AUDIT)')
s=s.replace(a,patch+'\n'+a)
a='    std::cout<<"!\\n";'
assert s.count(a)==1
s=s.replace(a,'    if constexpr(SB_LATE!=0)late_pair_rescue(model,group,known);\n'+a)
s=s.replace('iter<22000&&','iter<SB_TERMINAL_INIT_TRIALS&&').replace('++stable>=2600&&','++stable>=SB_TERMINAL_INIT_STALE&&')
a='''    if constexpr(ADAPT_MODE<0)model.fit(group,known);
    else Adaptive045(model,group,known).run();'''
b='''    const int strict_q=model.budget;
    if constexpr(SB_REDIRECT>0) {
        int singles=0,eligible=0,certify=0;
        for(int h=0;h<model.m;++h){
            const int k=group[h].size();
            singles+=(k==1);
            eligible+=(k>=2&&k<=model.limit);
            certify+=(k>=3&&k<=model.limit&&known[h].empty());
        }
        const int transfer=std::min({SB_REDIRECT,singles,eligible, std::max(0,strict_q-model.used-certify)});
        if(singles>=2&&eligible>=2)model.budget-=transfer;
    }
    if constexpr(ADAPT_MODE<0)model.fit(group,known);
    else Adaptive045(model,group,known).run();
    model.budget=strict_q;'''
assert s.count(a)==1
s=s.replace(a,b)
(p/'terminal.cpp').write_text(s)
