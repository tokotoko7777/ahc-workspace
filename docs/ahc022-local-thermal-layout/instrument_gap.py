from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'candidate.cpp').read_text()
s=s.replace('''    cycle_rebuild::Gap gap;''','''    cycle_rebuild::Gap gap;
    long long closing_ns=0,closing_calls=0;''',1)
s=s.replace('''      if constexpr(AHC022_REBUILD_POLICY==2)gap.build(cost,m,cap);''','''      if constexpr(AHC022_REBUILD_POLICY==2){
        auto t=Clock::now();gap.build(cost,m,cap);
        closing_ns+=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-t).count();++closing_calls;
      }''',1)
needle='''#ifdef AHC022_REBUILD_DIAGNOSTICS
    cerr<<"REBUILD'''
replace='''    cout<<"# gap "<<closing_calls<<' '<<closing_ns<<'\\n';
#ifdef AHC022_REBUILD_DIAGNOSTICS
    cerr<<"REBUILD'''
assert s.count(needle)==1
s=s.replace(needle,replace)
(p/'gap_probe.cpp').write_text(s)
