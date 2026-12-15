from pathlib import Path
p=Path(__file__).parent
s=(p/'direct.cpp').read_text()
s='''#ifndef FAST_MIN
#define FAST_MIN 1
#endif
#ifndef FAST_REPLAY
#define FAST_REPLAY 1
#endif
'''+s
a='    int fresh(int i,int q,int c){'
assert s.count(a)==1
s=s.replace(a,(p/'fast_probe.part').read_text()+'\n'+a,1)
s=s.replace('const int k=advance(i-1,q,PROBE_DEPTH);',
            'const int k=FAST_REPLAY?advanceFast(i-1,q,PROBE_DEPTH):advance(i-1,q,PROBE_DEPTH);')
i=s.index('        ReuseProbe056 probe');j=s.index('        checks+=probe.tests;',i)
x=s[i:j]
a='        int next=0;\n'
b='''        int next=0,low=0,first=0,at_low=Q;
        auto add_color=[&](int q){
            int c=load[q]++;
            if constexpr(FAST_MIN){
                if(c==low){
                    if(--at_low==0){
                        first=-1;++low;
                        for(int i=0;i<Q;++i)if(load[i]==low){if(first<0)first=i;++at_low;}
                        assert(first>=0);
                    }else if(q==first)while(load[first]!=low)++first;
                }
            }
            return c;
        };
'''
assert a in x;x=x.replace(a,b,1)
x=x.replace('int least=int(min_element(load.begin(),load.end())-load.begin()),opt=least,ms=INT_MIN;',
            'int least=FAST_MIN?first:int(min_element(load.begin(),load.end())-load.begin()),opt=least,ms=INT_MIN;')
x=x.replace('int c=load[opt]++;','int c=add_color(opt);')
s=s[:i]+x+s[j:]
(p/'speed.cpp').write_text(s)
s=(p/'fixed_direct.cpp').read_text().replace('#include "direct.cpp"','#include "speed.cpp"')
(p/'fixed_speed.cpp').write_text(s)
