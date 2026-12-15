from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'candidate.cpp').read_text()
def edit(a,b):
    global s
    assert s.count(a)==1,(a[:120],s.count(a))
    s=s.replace(a,b)
edit('''#ifndef AHC066_NO_MAIN
int main(){''',(p/'two_tape.inc').read_text()+'''
#ifndef AHC066_NO_MAIN
int main(){''')
edit('''  int tape_checks=0,tape_win=0;int reordered=0,tape_improve=0;''','''  int tape_checks=0,tape_win=0;int reordered=0,tape_improve=0,two_evals=0;''')
edit('''     string chosen;
     const auto tape_stop=hard_stop-chrono::milliseconds(AHC066_TRACE_PATCH==2?19:2);''','''     string chosen;
     vector<pair<C,string>> singles;
     const auto tape_stop=hard_stop-chrono::milliseconds(AHC066_TRACE_PATCH==3?30:AHC066_TRACE_PATCH==2?19:2);''')
edit('''        const C z=tape.optimize(table,word);
        if(z<best''','''        const C z=tape.optimize(table,word);
        if(AHC066_TRACE_PATCH==3 && (z&EXMASK)<=C(w.T))singles.emplace_back(z,word);
        if(z<best''')
edit('''     }
  }
  assert(int(out.best.cmd.size())<=w.T''','''     }
     if constexpr(AHC066_TRACE_PATCH==3){
        if(singles.size()>=2&&Clock::now()<hard_stop){
          sort(singles.begin(),singles.end());
          singles.resize(min(size_t(12),singles.size()));
          TwoTape tw(tape);pair<int,int> wins{-1,-1};
          C value=code(out.best.cmd.size(),out.best.exp);
          for(int gap=1;gap<=2*int(singles.size())-2;++gap)for(int i=0;i<int(singles.size());++i){
             const int j=gap-i;
             if(j<0||j>=int(singles.size())||j==i||Clock::now()>=hard_stop-chrono::milliseconds(2))continue;
             const auto& a=singles[i].second;const auto& b=singles[j].second;
             const auto& ma=atlas->apply(a);const auto& mb=atlas->apply(b);
             if(ma==mb)continue;
             const C q=tw.run(ma,mb,a,b);
             if(q<value&&(q&EXMASK)<=C(w.T)&&(q>>EC)<=C(w.T))value=q,wins={i,j};
          }
          two_evals=tw.evals;
          if(wins.first>=0){
             const auto& a=singles[wins.first].second;const auto& b=singles[wins.second].second;
             Sol patch;int site=-1,nest=0;
             const auto& ma=atlas->apply(a);const auto& mb=atlas->apply(b);
             const auto q=tw.run(ma,mb,a,b,&patch,&site,&nest);assert(q==value);
             reordered=out.accept(move(patch),site,nest,a,site>=0?b:"-");
             tape_improve=original_keys-out.best.cmd.size();
          }
        }
     }
  }
  assert(int(out.best.cmd.size())<=w.T''')
edit('''<<" reordered="<<reordered''','''<<" reordered="<<reordered<<" two_evals="<<two_evals''')
(p/'candidate.cpp').write_text(s)
