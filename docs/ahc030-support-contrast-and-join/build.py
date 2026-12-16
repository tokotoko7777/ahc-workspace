#!/usr/bin/env python3
from pathlib import Path
import argparse,hashlib,subprocess
P=Path(__file__).resolve().parent
p=argparse.ArgumentParser()
p.add_argument('build',type=Path);p.add_argument('arms',nargs='+')
a=p.parse_args();a.build.mkdir(parents=True,exist_ok=True)
original=(P/'parents/incumbent.cpp').read_text()
assert hashlib.sha256(original.encode()).hexdigest()=='ffe2054ee2131cf43c2c8517fb7f88b3615e719568bfa4bfb5e7478b2aeea9c0'
options={'old':[],'strong':['AHC030_SIGNATURE_NODES 30000','AHC030_SIGNATURE_MS 7','AHC030_EXACT_JOIN_MS 22','AHC030_WORLD_CAP 144000'],
    'active':['AHC030_ACTIVE_SUPPORT 1'],'random':['AHC030_ACTIVE_SUPPORT 2'],
    'projection':['AHC030_ACTIVE_PROJECTION 1'],'projection-hard':['AHC030_ACTIVE_PROJECTION 2'],
    'proj-sign':['AHC030_ACTIVE_PROJECTION 3'],'proj-open':['AHC030_ACTIVE_PROJECTION 4'], 'compressed':['AHC030_COMPRESSED_JOIN 1'],'combined':['AHC030_ACTIVE_PROJECTION 1','AHC030_ACTIVE_SUPPORT 1']}
base_strong=options['strong']
options.update(projShadow=['AHC030_ACTIVE_PROJECTION 4','AHC030_PROJECT_NO_APPLY 1'],strongProjOpen=base_strong+['AHC030_ACTIVE_PROJECTION 4'],strongProjShadow=base_strong+['AHC030_ACTIVE_PROJECTION 4','AHC030_PROJECT_NO_APPLY 1'],bridge=['AHC030_BRIDGE 1'], strongBridge=base_strong+['AHC030_BRIDGE 1'], bounded=['AHC030_BOUNDED_SCORE 1'], strongBounded=base_strong+['AHC030_BOUNDED_SCORE 1'], matched=['AHC030_ACTIVE_SUPPORT 5'], strongMatched=base_strong+['AHC030_ACTIVE_SUPPORT 5'], strongPairs=base_strong+['AHC030_ACTIVE_SUPPORT 6'], pad=['AHC030_ACTIVE_SUPPORT 3'], complement=['AHC030_ACTIVE_SUPPORT 4'], strongActive=base_strong+options['active'], strongRandom=base_strong+options['random'], strongPad=base_strong+['AHC030_ACTIVE_SUPPORT 3'])
for arm in a.arms:
 s=original
 flags=options[arm]
 if any('BOUNDED_SCORE' in f for f in flags):
  s=s.replace('            vector<double> joint((total+1)*groups),sum_v(total+1);','            const int last=*max_element(v.begin(),v.end());\n            vector<double> joint((last+1)*groups),sum_v(last+1);')
  s=s.replace('for(int u=0;u<=total;++u)if(sum_v[u]>0)', 'for(int u=0;u<=last;++u)if(sum_v[u]>0)')
  s=s.replace('        vector<double> joint((total+1)*groups);\n        vector<int> active;\n        vector<unsigned char> mark(total+1);','        const int last=*max_element(v.begin(),v.end());\n        vector<double> joint((last+1)*groups);\n        vector<int> active;\n        vector<unsigned char> mark(last+1);')
 if any('ACTIVE_SUPPORT' in f for f in flags):
  s=s.replace('void condition(Solver& s,Belief& b,',(P/'support_masks.inc').read_text()+'\nvoid condition(Solver& s,Belief& b,')
  s=s.replace('bool fine=do_survey&&AHC030_POSTERIOR_VALUE', '''if constexpr(AHC030_ACTIVE_SUPPORT)if(do_survey&&s.m>=4){
      auto t0=Clock::now();
      vector<vector<int>> proposals=supportMasks(b,subset,s,AHC030_ACTIVE_SUPPORT,stop);
      ++activestat.turns;
      activestat.offers+=proposals.size();
      size_t old=pool.size();
      for(auto& q:proposals)offer(std::move(q));
      activestat.added+=pool.size()-old;
      for(size_t i=old;i<pool.size();++i)pool[i].src=1;
      activestat.micros+=chrono::duration_cast<chrono::microseconds>(Clock::now()-t0).count();
    }
    bool fine=do_survey&&AHC030_POSTERIOR_VALUE''')
  s=s.replace('double price=0,gain=0,risk=1e100;', 'int src=0;double price=0,gain=0,risk=1e100;')
  s=s.replace('void trace() {','''void trace() {
#if AHC030_POSTERIOR_STATS
    if constexpr(AHC030_ACTIVE_SUPPORT)cout<<"#ACTIVE "<<activestat.turns<<' '<<activestat.offers<<' '<<activestat.added<<' '<<activestat.chosen<<' '<<activestat.micros<<'\\n';
#endif
''')
  s=s.replace('if(pool[k].cs.size()>1){','if(pool[k].cs.size()>1){activestat.chosen+=pool[k].src;')
 if any('ACTIVE_PROJECTION' in f for f in flags):
  s=s.replace('namespace terminal {\nvoid improved(', (P/'projection.inc').read_text()+(P/'signature_projection.inc').read_text()+'\nnamespace terminal {\nvoid improved(')
  s=s.replace('namespace signatures30 {void print();}','namespace signatures30 {void print();} namespace project30{void print();}')
  s=s.replace('component30::report();signatures30::print();','component30::report();signatures30::print();project30::print();')
  s=s.replace('        if(q<0)break;\n        s.dig(q);','''        if constexpr(AHC030_ACTIVE_PROJECTION)if(q>=0&&got_join&&s.m>=4){const auto clock_cut=min(stop,Clock::now()+chrono::milliseconds(6)); int chosen=q; if constexpr(AHC030_ACTIVE_PROJECTION<3)chosen=project30::query(s,zs,comps,weight,jmust,jmay,q,clock_cut,AHC030_ACTIVE_PROJECTION);else chosen=project30::compressed_query(s,zs,comps,weight,jmust,jmay,q,clock_cut,AHC030_ACTIVE_PROJECTION);
#ifndef AHC030_PROJECT_NO_APPLY
        q=chosen;
#else
        (void)chosen;
#endif
        }
        if(q<0)break;
        s.dig(q);''')
 if any('AHC030_BRIDGE' in f for f in flags):
  s=s.replace('namespace terminal {\nvoid improved(', (P/'projection.inc').read_text()+(P/'signature_projection.inc').read_text()+(P/'bridge.inc').read_text()+'\nnamespace terminal {\nvoid improved(')
  s=s.replace('namespace signatures30 {void print();}','namespace signatures30 {void print();} namespace bridge30{void print();}')
  s=s.replace('component30::report();signatures30::print();','component30::report();signatures30::print();bridge30::print();')
  s=s.replace('        if(q<0)break;\n        s.dig(q);','''        if(q>=0&&s.m>=4)q=bridge30::choose(s,zs,comps,weight,jmust,jmay,q,min(stop,Clock::now()+chrono::milliseconds(4)));
        if(q<0)break;
        s.dig(q);''')
 if any('COMPRESSED_JOIN' in f for f in flags):
  s=s.replace('namespace terminal {\nvoid improved(', (P/'compressed.inc').read_text()+'\nnamespace terminal {\nvoid improved(')
  s=s.replace('namespace signatures30 {void print();}','namespace signatures30 {void print();} namespace compress30{void print();}')
  s=s.replace('component30::report();signatures30::print();','component30::report();signatures30::print();compress30::print();')
  s=s.replace('            if(!p.w.empty()){\n                ++signatures30::met.global;', '''            if(p.w.empty()&&s.m>=4){
                p=compress30::join(s,zs,AHC030_WORLD_CAP,min(rich_end,Clock::now()+chrono::milliseconds(10)));
            }
            if(!p.w.empty()){
                ++signatures30::met.global;''')
 out=a.build/arm
 s=''.join('#define '+x+'\n' for x in ['AHC030_POSTERIOR_STATS 1','AHC030_EARLY_DIAG 1']+flags)+s
 (out.with_suffix('.cpp')).write_text(s)
 subprocess.run(['g++','-std=gnu++23',out.with_suffix('.cpp'),'-o',out],check=True)
