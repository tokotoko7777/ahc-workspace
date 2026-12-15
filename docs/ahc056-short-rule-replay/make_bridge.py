from pathlib import Path
p=Path(__file__).parent
s=(p/"wildcard.cpp").read_text()
s='''#ifndef WAIT_BRIDGE
#define WAIT_BRIDGE 2
#endif
#ifndef WAIT_SHARE
#define WAIT_SHARE 10
#endif
'''+s
s=s.replace('constexpr char letters[]="UDLR";','constexpr char letters[]="UDLRS";',1)
i=s.index('struct WildCompile {'); j=s.index('struct Stats056 {')
x=s[i:j]
# Five actions in all logical signature and inverse transition indices.
for a,b in [('Q*4','Q*5'),('(len+1)*4','(len+1)*5'),(')*4+d',')*5+d'),('r.s*4+r.d','r.s*5+r.d'),('color*4+r.d','color*5+r.d'),('state*4+d','state*5+d'),('q*4+dir','q*5+dir'),('next*4+d','next*5+d'),('col*4+dir','col*5+dir')]:
    x=x.replace(a,b)
x=x.replace('int64_t attempts=0,entries=0,unobserved=0,reused=0,bound=0;',
'''int64_t attempts=0,entries=0,unobserved=0,reused=0,bound=0,wait_used=0,wait_reuse=0;''')
a='''        auto previous_quality=[&](int i,int v,int before,int q,int c){'''
b='''        auto binding_id=[&](int col,int q,int dir){
            int i=map.find(key(col,q,dir));
            return map.stamp[i]==map.epoch?map.symbol[i]:-1;
        };
        auto compatible=[&](int col,int q,int dir){
            const int f=q*5+dir;
            if(col<0)return by_signature[f];
            const int r=binding_id(col,q,dir);
            return r>=0?r:open[f];
        };
        int turns_left=min(p.t-len,len/max(1,WAIT_SHARE));
        auto previous_quality=[&](int i,int v,int before,int q,int c){'''
assert a in x;x=x.replace(a,b,1)
a='''            if(id>=0){
                ++reused;a.initial[v]=a.rules[id].c;next=a.rules[id].q;continue;
            }'''
assert a in x;x=x.replace(a,(p/"bridge.part").read_text()+a,1)
s=s[:i]+x+s[j:]
s=s.replace("<<w.unobserved<<' '<<w.reused<<' '<<w.bound<<'\\n';","<<w.unobserved<<' '<<w.reused<<' '<<w.bound<<' '<<w.wait_used<<' '<<w.wait_reuse<<'\\n';")
(p/"bridge.cpp").write_text(s)
