from pathlib import Path
import sys
b=Path(sys.argv[1]).read_text()
inc=Path(__file__).with_name('warm_budget22.inc').read_text()
h='struct Puzzle {'
q='    for(int i=0;i<n;++i)for(int b:initialization)'
hook=r'''
    if constexpr(AHC022_WARM_BUDGET>0){
      if(shape && s>220 && Clock::now()+chrono::milliseconds(5)<deadline){
        auto next=warm_budget22::choose(initialization,offsets,signature,code,levels,delta,s,
                                         AHC022_WARM_BUDGET==2);
#ifdef AHC022_WARM_BUDGET_TRACE
        cerr<<"WARM_BUDGET "<<next.candidates<<' '<<setprecision(16)<<next.base<<' '<<next.opt;
        for(int b:next.offsets)cerr<<' '<<b;
        cerr<<'\n';
#endif
        if constexpr(AHC022_WARM_BUDGET!=3)initialization=std::move(next.offsets);
        else {
          const volatile double score=next.opt;
          (void)score;
        }
      }
    }
'''
assert b.count(h)==b.count(q)==1
print(b.replace(h,inc+'\n'+h,1).replace(q,hook+'\n'+q,1),end='')
