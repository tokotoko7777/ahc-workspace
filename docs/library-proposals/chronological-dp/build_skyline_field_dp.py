from pathlib import Path
import hashlib
s=Path('src/season_virtual_field.cpp').read_text()
def x(a,b):
 global s
 assert s.count(a)==1,a
 s=s.replace(a,b)
header=Path('src/monotone_predecessor_skyline.hpp').read_text().removeprefix('#pragma once\n')
x('using namespace std;',header+'\nusing namespace std;')
x('    bool virtualField=false;', '    bool virtualField=false,skylineField=false;\n    uint64_t oldPredCalls=0,skyPredCalls=0,skyRecords=0;')
x('explicit ConnectedPhases(const State& source,bool fast=false):','explicit ConnectedPhases(const State& source,bool fast=false,bool sky=false):')
x('        virtualField=fast;','        virtualField=fast;skylineField=fast&&sky;')
x('''        Mask forced=anchor,eligible=forced;
        for(int d=2;d<=g.t;++d){
            if(open[d][v]){
                eligible|=bit(d);
                if(!canRemove(v,d))forced|=bit(d);
            }else if(canAdd(v,d))eligible|=bit(d);
        }''','''        Mask forced=anchor,eligible=forced;
        if(skylineField){
            eligible=dates[v];
            for(int u:g.adj[v])eligible|=u==g.r?((bit(g.t+2)-1)&~bit(0)):dates[u];
            for(Mask z=dates[v]&~anchor;z;z&=z-1){
                const int d=low(z);
                if(!canRemove(v,d))forced|=bit(d);
            }
        }else{
            for(int d=2;d<=g.t;++d){
                if(open[d][v]){
                    eligible|=bit(d);
                    if(!canRemove(v,d))forced|=bit(d);
                }else if(canAdd(v,d))eligible|=bit(d);
            }
        }''')
x('''        int lo=1;
        for(Mask z=eligible&~bit(1);z;z&=z-1){''','''        int lo=1;
        monotone_predecessors::Skyline<Q> sky;
        if(skylineField)sky.seed(1,0);
        for(Mask z=eligible&~bit(1);z;z&=z-1){''')
x('''            for(int p=lo;p<q;++p)if(value[p]>NEG){
                const int a=value[p]+missed[d].benefit(d,p,s)*Q-!fixed;
                if(a>value[q])value[q]=a,last[q]=p;
            }
            if(fixed){assert(last[q]>0);lo=q;}''','''            if(skylineField){
                skyRecords+=sky.size();
                const auto b=sky.best([&](int p){return missed[d].benefit(d,p,s)*Q;},&skyPredCalls);
                last[q]=b.predecessor;value[q]=(int)b.value-!fixed;
                if(fixed)sky.seed(q,value[q]);
                else sky.append(q,value[q]);
            }else {
                for(int p=lo;p<q;++p)if(value[p]>NEG){
                    ++oldPredCalls;
                    const int a=value[p]+missed[d].benefit(d,p,s)*Q-!fixed;
                    if(a>value[q])value[q]=a,last[q]=p;
                }
            }
            if(fixed){assert(last[q]>0);lo=q;}''')
x('<<" dp_calls="<<dpCalls<<" dp_wins="<<dpWins', '<<" dp_calls="<<dpCalls<<" dp_wins="<<dpWins<<" old_pred="<<oldPredCalls<<" skyline_pred="<<skyPredCalls<<" skyline_pre_prune="<<skyRecords')
x('ConnectedPhases live(s.s,mode==1);','ConnectedPhases live(s.s,mode==1,argc>4&&stoi(argv[4])!=0);')
o=Path('src/season_skyline_field.cpp');o.write_text(s)
print(o,hashlib.sha256(o.read_bytes()).hexdigest())
