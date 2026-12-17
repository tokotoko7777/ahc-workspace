from pathlib import Path
import sys
source=Path(sys.argv[1])
s=source.read_text(encoding='utf-8')
a='''                for(int seed:C.ends[d]){
                    if(!available[seed])continue;
                    const int p=latest[C.s(seed)];
                    if(p<lower||p>=d)continue;
                    const int take=draft.peek(d,p);
                    if(take>=d)continue;'''
b='''                for(int take=lower<d?draft.peek(d,lower):d;take<d;take=draft.peek(d,take+1)){
                    const int p=latest[take];
                    if(p<lower||p>=d||draft.peek(d,p)!=take)continue;'''
assert s.count(a)==1
with Path(sys.argv[2]).open('x',encoding='utf-8') as f:f.write(s.replace(a,b))
