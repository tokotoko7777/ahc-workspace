from pathlib import Path
p=Path(__file__).resolve().parent
root=p.parent.parent
a=(root/'local/incumbent.cpp').read_text().split('int main(){return online54::act(Clock::now());}')[0]
s=(p/'dual.inc').read_text()
s=s.replace('int dose=0,min_pair=INT_MAX,q25=INT_MIN,wins=0,catastrophic=0;',
'''int dose=0,min_pair=INT_MAX,q25=INT_MIN,wins=0,catastrophic=0,lower_sum=0;''')
s=s.replace('        r.q25=del[max(0,count/4-1)];',
'''        r.q25=del[max(0,count/4-1)];
        r.lower_sum=accumulate(del.begin(),del.begin()+max(1,count/4),0);''')
start=s.index('    vector<char> select(')
stop=s.index('\n};',start)
s=s[:start]+'''    vector<char> select(vector<E>& w,int rule){
        // 0: paired mean; 1/2: Q25 above zero versus old/both; 3: paired
        // mean plus separate worst catastrophic check; 4: average and
        // conditional lower-quartile expectation have equal weight.
        const E* choice=nullptr;
        long long best=0;
        for(auto& entry:w){
            const auto a=differences(entry.values,y,20);
            const auto b=differences(entry.values,zeta,20);
            if(min(a.dose,b.dose)<20*8)continue;
            if((rule==1||rule==2) && (a.catastrophic>0||a.q25<0))continue;
            if(rule==2 && (b.catastrophic>0||b.q25<0))continue;
            if(rule>=3&&(a.catastrophic>0||b.catastrophic>0))continue;
            if(rule!=4)return entry.board;
            // 20*mean(d) + 20*mean(five lowest d).
            const long long u=min(a.dose+4*a.lower_sum,b.dose+4*b.lower_sum);
            if(u>best){best=u;choice=&entry;}
        }
        return choice?choice->board:shadow;
    }'''+s[stop:]
s=s.replace('    out("dual-tail",s.select(B,2));',
'''    out("dual-tail",s.select(B,2));
    out("worst-only",s.select(B,3));
    out("tail-utility",s.select(B,4));''')
(p/'utility.cpp').write_text(a+(root/'lattice/replay.inc').read_text()+(root/'basis/route.inc').read_text()+s)
m=p/'measure.py';t=m.read_text()
t=t.replace("p.add_argument('--reference-from',type=Path)","p.add_argument('--reference-from',type=Path)\np.add_argument('--study',default='dual-study')")
t=t.replace("ROOT/'build/dual-study'","ROOT/'build'/a.study")
(p/'measure-utility.py').write_text(t)
