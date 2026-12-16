#!/usr/bin/env python3
"""A repeated, strictly rejected two-day local change is identically rejected."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'cache_only.cpp').read_text()
needle='namespace floor17 {\nstruct Floor'
assert s.count(needle)==1
s=s.replace(needle,(p/'reject17.inc').read_text()+'\n'+needle)
lo=s.index(needle);hi=s.index('#ifndef AHC017_NO_MAIN',lo)
t=s[lo:hi]
def put(a,b):
 global t
 assert t.count(a)==1,(a,t.count(a))
 t=t.replace(a,b)
put('''    Floor none{};
    Distances sys(g,x);''','''    Floor none{};
    reject17::Cache rc(AHC017_REJECT_CACHE!=0);
    Distances sys(g,x);''')
put('''        ++stats.checked;price.guided+=guided;
        int date[2]''','''        ++stats.checked;price.guided+=guided;
        uint64_t key=0;
        reject17::Entry* where=nullptr;
        int da=0,db=0;
        if constexpr(AHC017_REJECT_CACHE){
            const bool use=AHC017_REJECT_CACHE==1||p.swap||guided;
            if(use){
                key=reject17::Cache::get_key(p);
                std::tie(da,db)=reject17::Cache::days(p);
                where=&rc.slot(key);
                ++reject17::stats.tested;
                if(where->key==key&&where->a==timestamp[da]&&where->b==timestamp[db]){
                    ++reject17::stats.reused;
                    continue;
                }
            }
        }
        int date[2]''')
put('''        if(!ok||abort||delta>0||(delta==0&&(rng.next()&3)!=0)){
            if(!ok)++stats.bad;undo_move(x,p);continue;''','''        if(!ok||abort||delta>0||(delta==0&&(rng.next()&3)!=0)){
            if constexpr(AHC017_REJECT_CACHE)if(where&&(!ok||abort||delta>0)){
                *where={key,timestamp[da],timestamp[db]};
                ++reject17::stats.written;
            }
            if(!ok)++stats.bad;undo_move(x,p);continue;''')
s=s[:lo]+t+s[hi:]
a='    std::uint64_t hash=1469598103934665603ULL;'
assert s.count(a)==1
s=s.replace(a,'''    const auto& rc=reject17::stats;
    std::cerr<<"reject_bench="<<rc.tested<<" reject_hits="<<rc.reused<<" reject_writes="<<rc.written<<' ';
'''+a)
(p/'engine-reject-cache.cpp').write_text(s)
