#!/usr/bin/env python3
"""Reuse already-open primary patches even when exact prefix rejects the earlier swap."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-continuation21.cpp').read_text()
def put(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
put('''const Proposal& seed,SearchRng& random,bool full,UpdateStats& stats,TP stop){''','''const Proposal& seed,SearchRng& random,std::uint64_t have,UpdateStats& stats,TP stop){''')
put('''int visited=0,infeasible=0,queried=0,offered=0,used_full=0;''','''int visited=0,infeasible=0,queried=0,offered=0,used_full=0,reused=0;''')
put('''        if(full)continue;
        sparse17::ledger(sys,cache[da*n+s],da,a,y,temp[2*i],stats);
        sparse17::ledger(sys,cache[db*n+s],db,y,a,temp[2*i+1],stats);
        count.queried+=2;
        if(!temp[2*i].connected||!temp[2*i+1].connected){undo_move(x,seed);return {};}
    }
    count.used_full+=sample>0&&full;''','''        const std::uint64_t bits=(have>>(2*s))&3;
        if(bits&1)++count.reused;
        else {sparse17::ledger(sys,cache[da*n+s],da,a,y,temp[2*i],stats);++count.queried;}
        if(bits&2)++count.reused;
        else {sparse17::ledger(sys,cache[db*n+s],db,y,a,temp[2*i+1],stats);++count.queried;}
        if(!(bits&1?ordinary[2*s]:temp[2*i]).connected||
           !(bits&2?ordinary[2*s+1]:temp[2*i+1]).connected){undo_move(x,seed);return {};}
        count.used_full+=bits==3;
    }''')
put('''            const auto& A=full?ordinary[2*s]:temp[2*i];
            const auto& B=full?ordinary[2*s+1]:temp[2*i+1];''','''            const std::uint64_t bits=(have>>(2*s))&3;
            const auto& A=(bits&1)?ordinary[2*s]:temp[2*i];
            const auto& B=(bits&2)?ordinary[2*s+1]:temp[2*i+1];''')
put('''    auto attempt=[&](const Proposal& seed,bool full){''','''    auto attempt=[&](const Proposal& seed,std::uint64_t have){''')
put('''seed,branch,full,stats.update,stop);''','''seed,branch,have,stats.update,stop);''')
lo=s.index('namespace floor17 {\nstruct Floor')
hi=s.index('#ifndef AHC017_NO_MAIN',lo)
t=s[lo:hi]
def part(a,b):
 global t
 assert t.count(a)==1,(a,t.count(a))
 t=t.replace(a,b)
part('''        bool ok=true,abort=false;
        auto term''','''        bool ok=true,abort=false;std::uint64_t have=0;
        auto term''')
part('''            ++proof.plain_parts;
            if(!z.connected)''','''            ++proof.plain_parts;
            have|=1ull<<(2*i+j);
            if(!z.connected)''')
part('''std::chrono::milliseconds(8)<stop)attempt(p,!abort&&ok);''','''std::chrono::milliseconds(8)<stop)attempt(p,have);''')
s=s[:lo]+t+s[hi:]
put('''<<" cont_offer="<<bs.offered<<" cont_patches="<<bs.used_full<<' ';''','''<<" cont_offer="<<bs.offered<<" cont_patches="<<bs.used_full<<" cont_reuse="<<bs.reused<<' ';''')
(p/'engine-continuation-reuse.cpp').write_text(s)
