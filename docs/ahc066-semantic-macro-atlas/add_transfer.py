from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'candidate.cpp').read_text()
def edit(a,b):
    global s
    assert s.count(a)==1,(a[:110],s.count(a))
    s=s.replace(a,b)
edit('''#ifndef AHC066_WINDOW
#define AHC066_WINDOW 0
#endif''','''#ifndef AHC066_WINDOW
#define AHC066_WINDOW 0
#endif
#ifndef AHC066_TRANSFER
#define AHC066_TRANSFER 0
#endif''')
edit('''  int nextDict=0;''','''  int nextDict=0,transfer_tries=0,transfer_wins=0;''')
edit('''     a->num=i;
     a->refine(seed,effort,stop);''','''     a->num=i;
     if constexpr(AHC066_TRANSFER){
         a->refine(seed,0,stop);
         const auto okay=[&](C z){return pair{int((z&EXMASK)>C(w.T)),z};};
         int advanced=0;
         for(int j=0;j<min(int(top.size()),AHC066_TRANSFER==2?6:3);++j){
             if(Clock::now()>=stop)break;
             const auto& source=top[j]->order;
             const C v=a->eval(source);
             ++transfer_tries;
             if(okay(v)<okay(a->best)){
                 a->best=v;a->order=source;advanced=1;
             }
         }
         transfer_wins+=advanced;
     }
     a->refine(seed,effort,stop);''')
edit('''<<" windows="<<windows<<" window_wins="<<window_wins''','''<<" windows="<<windows<<" window_wins="<<window_wins
      <<" transfer_tries="<<transfer_tries<<" transfer_wins="<<transfer_wins''')
(p/'candidate.cpp').write_text(s)
