from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'candidate.cpp').read_text()
def edit(a,b):
    global s
    assert s.count(a)==1,(a[:100],s.count(a))
    s=s.replace(a,b)
edit('''#ifndef AHC066_TRACE_PATCH
#define AHC066_TRACE_PATCH 0
#endif''','''#ifndef AHC066_TRACE_PATCH
#define AHC066_TRACE_PATCH 0
#endif
#ifndef AHC066_WINDOW
#define AHC066_WINDOW 0
#endif''')
# Chronological generator: include family helper inside Nav after Block is declared.
x=(p/'window.inc').read_text()
x=x.replace('rn(seed)','random_window(seed)')
x='''static uint32_t random_window(uint32_t& x){x^=x<<13;x^=x>>17;x^=x<<5;return x;}\n'''+x
edit(''' void refine(uint32_t seed,int iters,Clock::time_point stop);''',x+''' void refine(uint32_t seed,int iters,Clock::time_point stop);''')
edit('''  int oldRound=0,feedbacks=0;''','''  int oldRound=0,feedbacks=0,window_wins=0,windows=0;''')
edit('''           if constexpr(AHC066_ARM==7)a.refine(rn(x),950,stop);
           else {a.task_beam(12+14*((trial/4)%3),trial/4%3,stop);++beams;}''','''           if constexpr(AHC066_ARM==7)a.refine(rn(x),950,stop);
           else if(AHC066_WINDOW&&(AHC066_WINDOW==2||trial%8==1)){
              ++windows;window_wins+=a.window_hill(9+(trial/4)%4,x,stop);
           }else {a.task_beam(12+14*((trial/4)%3),trial/4%3,stop);++beams;}''')
edit('''<<" feedbacks="<<feedbacks<<" graphs="<<graphs''','''<<" feedbacks="<<feedbacks<<" windows="<<windows<<" window_wins="<<window_wins<<" graphs="<<graphs''')
(p/'candidate.cpp').write_text(s)
