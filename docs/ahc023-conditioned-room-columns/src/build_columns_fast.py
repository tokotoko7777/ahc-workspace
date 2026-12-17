from pathlib import Path
import sys
BASE=Path(__file__).resolve().parent
FAST=(BASE/'room_fast_selection.inc').read_text()
def build(s):
    def only(src,dst):
        nonlocal s
        if s.count(src)!=1: raise ValueError('unexpected source: '+src[:90])
        s=s.replace(src,dst,1)
    only('#define ROOM_STOCK_PREFIX', '#ifndef ROOM_FAST_COORD23\n#define ROOM_FAST_COORD23 1\n#endif\n#define ROOM_STOCK_PREFIX')
    only('std::vector<Task>& answer,std::vector<int>* guide=nullptr) {',
         'std::vector<Task>& answer,std::vector<int>* guide=nullptr,\n'
         '                       const std::vector<int>* seed=nullptr) {')
    a=s.index('    struct Profile {',s.index('static void room_soft23('))
    b=s.index('    if(guide){*guide=best.second;return;}',a)
    s=s[:a]+'#if ROOM_FAST_COORD23\n'+FAST+'#else\n'+s[a:b]+'#endif\n'+s[b:]
    only('room_soft23(begin,stop,start,t,C,room,city,available,crop,adj,answer);',
         'room_soft23(begin,stop,start,t,C,room,city,available,crop,adj,answer,nullptr,&guide);')
    return s
if len(sys.argv)>1:
    print(build(Path(sys.argv[1]).read_text()),end='')
else:
    for arm in ['room_pilot','timed_opt','timed_shadow']:
        p=BASE/('columns_'+arm+'.cpp')
        with p.with_name('columns_fast_'+arm+'.cpp').open('x') as f:f.write(build(p.read_text()))
