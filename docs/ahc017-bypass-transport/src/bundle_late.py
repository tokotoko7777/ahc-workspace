from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-repriced.cpp').read_text()
a='    if constexpr(AHC017_BYPASS_ARM)if(connected){'
assert s.count(a)==1
s=s.replace(a,'    if constexpr(AHC017_BYPASS_ARM && !AHC017_LATE_MATCH)if(connected){',1)
n='#ifndef AHC017_BYPASS_ARM'
s=s.replace(n,'''#ifndef AHC017_LATE_MATCH
#define AHC017_LATE_MATCH 1
#endif
#ifndef AHC017_LATE_MS
#define AHC017_LATE_MS 230
#endif
#ifndef AHC017_LATE_SHADOW
#define AHC017_LATE_SHADOW 0
#endif
'''+n,1)
b='        const auto cutoff=end-std::chrono::milliseconds(AHC017_VALID_MS);'
assert s.count(b)==1
s=s.replace(b,'        const auto cutoff=end-std::chrono::milliseconds(AHC017_VALID_MS+(AHC017_LATE_MATCH?AHC017_LATE_MS:0));',1)
c='        if constexpr(AHC017_ROTATE)res=rot17::guard(g,sources,start,candidate,end,stats);'
assert s.count(c)==1
s=s.replace(c,'''        if constexpr(AHC017_LATE_MATCH && AHC017_BYPASS_ARM){
            auto enlarged=batch17::wrapper(r,g,sources,candidate,end-std::chrono::milliseconds(AHC017_VALID_MS));
            if constexpr(!AHC017_LATE_SHADOW)candidate=std::move(enlarged);
            batch17::print();bypass17::print();
        }
'''+c,1)
(p/'engine-late.cpp').write_text(s)
