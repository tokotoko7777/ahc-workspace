from pathlib import Path
import hashlib,sys
root=Path(__file__).resolve().parent
old=(root/'k5_frozen.cpp').read_bytes()
assert hashlib.sha256(old).hexdigest()=='3d4b8fcac6c8722643e51f2bd155e3c1524edea9711ef5cd01fcd226dcffe589'
p=(root/'k6_fixed_exact.hpp').read_text().removeprefix('#pragma once\n')
p,tail=p.split('inline uint32_t key(W w)',1)
assert 'class Lattice' in tail and 'optional<Ans> plane_guarded(' in p
p+='} // namespace k6\n'
a=old.decode()
def only(x,y):
    global a
    assert a.count(x)==1,x
    a=a.replace(x,y,1)
anchor='} // namespace k5pilot48\n'
only(anchor,anchor+'\n'+p+'\n'+(root/'k6_optin.inc').read_text()+'\n')
original='''    const int k5arm=requested=="k5-shadow"?1:requested=="k5-q19"?2:requested=="k5-portfolio"?3:0;'''
only(original,'''    const int k6arm=requested=="k6-shadow"?1:requested=="k6-portfolio"?2:0;
    const int k5arm=requested=="k5-shadow"?1:requested=="k5-q19"?2:(requested=="k5-portfolio"||k6arm)?3:0;''')
claim='    long long dose_score=LLONG_MAX,proposed=LLONG_MAX;'
only(claim,'''    std::optional<k6pilot48::Pick> k6candidate;
    if(k6arm&&k6pilot48::eligible(s.n,s.k,s.h,s.t))
        k6candidate.emplace(k6pilot48::build(s,start+std::chrono::milliseconds(160),bool(work),!prefix.empty()));
'''+claim)
pick='    if(k5candidate&&k5pilot48::select(*k5candidate,k5arm,std::min(dose_score,best.absolute)))return 0;'
only(pick,pick+'''
    if(k6candidate&&k6pilot48::select(*k6candidate,k6arm,std::min(dose_score,best.absolute),prefix))return 0;''')
assert not any(x.startswith('#include "') for x in a.splitlines())
Path(sys.argv[1]).write_text(a)
