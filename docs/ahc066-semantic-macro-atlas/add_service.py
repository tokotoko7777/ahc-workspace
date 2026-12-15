from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'candidate.cpp').read_text()
def edit(a,b):
 global s
 assert s.count(a)==1,(a[:110],s.count(a))
 s=s.replace(a,b)
edit('''#ifndef AHC066_SYNTHESIS
#define AHC066_SYNTHESIS 0
#endif''','''#ifndef AHC066_SYNTHESIS
#define AHC066_SYNTHESIS 0
#endif
#ifndef AHC066_SERVICE
#define AHC066_SERVICE 0
#endif''')
edit('''#ifndef AHC066_NO_MAIN
int main(){''',(p/'service_tape.inc').read_text()+'''
#ifndef AHC066_NO_MAIN
int main(){''')
edit('''  const auto stop=hard_stop-chrono::milliseconds(AHC066_TRACE_PATCH?AHC066_PATCH_MS:0);''','''  const auto stop=hard_stop-chrono::milliseconds(AHC066_TRACE_PATCH?AHC066_PATCH_MS:AHC066_SERVICE?55:0);''')
edit('''  int tape_checks=0,tape_win=0;int reordered=0,tape_improve=0,two_evals=0;''','''  int tape_checks=0,tape_win=0;int reordered=0,tape_improve=0,two_evals=0,service_evals=0,service_wins=0;
  if constexpr(AHC066_SERVICE){
     const int old=out.best.cmd.size();
     PoseTape tape(w,out.best.cmd);
     ServiceTape eval(tape);
     vector<string> roots;
     if(out.A!="-"&&out.A.find('S')==string::npos)roots.push_back(out.A);
     for(const auto& q:top)if(find(roots.begin(),roots.end(),q->word)==roots.end())roots.push_back(q->word);
     const string literal=expand_repr(out.best.cmd);
     if(roots.empty())roots.push_back("FFF");
     auto words=service_pool(tape,roots);
     vector<ServiceTable> aa;
     for(auto& x:roots)aa.emplace_back(w,x);
     C current=code(out.best.cmd.size(),out.best.exp);
     int best_root=-1;string best_service;
     for(const auto& word:words){
        if(Clock::now()>=hard_stop-chrono::milliseconds(2))break;
        ServiceTable b(w,word);
        for(int i=0;i<min(6,int(aa.size()));++i){
           if(Clock::now()>=hard_stop-chrono::milliseconds(2))break;
           const C v=eval.run(aa[i],b);
           if(v<current&&(v&EXMASK)<=C(w.T)&&(v>>EC)<=C(w.T))
               current=v,best_root=i,best_service=word;
        }
     }
     service_evals=eval.trials;
     if(best_root>=0){
        ServiceTable b(w,best_service);Sol plan;int point=-1,nest=0;
        const auto v=eval.run(aa[best_root],b,&plan,&point,&nest);
        assert(v==current);
        service_wins=out.accept(move(plan),point,nest,aa[best_root].word,point>=0?best_service:"-");
        tape_improve=old-out.best.cmd.size();
     }
  }''')
edit('''<<" synth_nodes="<<synth_nodes''','''<<" synth_nodes="<<synth_nodes<<" service_evals="<<service_evals<<" service_wins="<<service_wins''')
(p/'candidate.cpp').write_text(s)
