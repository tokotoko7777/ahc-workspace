from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'candidate.cpp').read_text()
def edit(a,b):
    global s
    assert s.count(a)==1,(a[:120],s.count(a))
    s=s.replace(a,b)
edit('''#ifndef AHC066_PATCH_MS
#define AHC066_PATCH_MS 75
#endif''','''#ifndef AHC066_PATCH_MS
#define AHC066_PATCH_MS 75
#endif
#ifndef AHC066_SYNTHESIS
#define AHC066_SYNTHESIS 0
#endif''')
edit('''#ifndef AHC066_NO_MAIN
int main(){''',(p/'synthesize.inc').read_text()+'''
#ifndef AHC066_NO_MAIN
int main(){''')
edit('''  int tape_checks=0,tape_win=0;int reordered=0,tape_improve=0,two_evals=0;''','''  int tape_checks=0,tape_win=0;int reordered=0,tape_improve=0,two_evals=0;
  long long synth_queries=0,synth_found=0,synth_nodes=0;''')
edit('''     vector<string> pool=semantic_pool(w,tape.lit,roots,x);''','''     vector<string> pool=semantic_pool(w,tape.lit,roots,x);
     if constexpr(AHC066_SYNTHESIS){
         ProductSynthesis synth(w);
         auto extra=pair_synthesis(synth,tape,min(hard_stop-chrono::milliseconds(30),Clock::now()+chrono::milliseconds(20)),x);
         synth_queries=synth.queries;synth_found=synth.found;synth_nodes=synth.nodes;
         pool.insert(pool.begin(),extra.begin(),extra.end());
     }''')
edit('''<<" two_evals="<<two_evals''','''<<" two_evals="<<two_evals<<" synth_queries="<<synth_queries<<" synth_found="<<synth_found<<" synth_nodes="<<synth_nodes''')
(p/'candidate.cpp').write_text(s)
