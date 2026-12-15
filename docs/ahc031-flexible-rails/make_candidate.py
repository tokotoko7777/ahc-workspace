from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'incumbent.cpp').read_text()
if 'AHC031_RAILS' in s: raise ValueError('unexpected source')
s=s.replace('#define AHC031_TOTAL_MS 2150','#define AHC031_TOTAL_MS 2380')
at=s.index('#ifndef AHC031_TEST')
s=s[:at]+(p/'rails.inc').read_text()+'\n'+(p/'patch.inc').read_text()+'\n'+(p/'temporal_pair.inc').read_text()+'\n'+s[at:]
target='    const auto end=start+chrono::milliseconds(AHC031_TOTAL_MS);'
new='''    const auto outerEnd=start+chrono::milliseconds(AHC031_TOTAL_MS);
    const int railTime=rails31::reserve(s);
    const auto end=outerEnd-chrono::milliseconds(railTime);'''
assert s.count(target)==1
s=s.replace(target,new)
target='    Score rgain=0;'
assert s.count(target)==1
s=s.replace(target,'''    if(railTime>0&&actual>1){
        if constexpr(AHC031_RAILS<=2)rails31::search(s,best.origin,best.p,output,actual,outerEnd);
        else {
            if constexpr(AHC031_RAILS==5)rails31::search(s,best.origin,best.p,output,actual,outerEnd-chrono::milliseconds(railTime*2/3));
            if constexpr(AHC031_RAILS>=11){
                if constexpr(AHC031_RAILS==12||AHC031_RAILS==14)rails31::search(s,best.origin,best.p,output,actual,outerEnd);
                else {
                    rails31::search(s,best.origin,best.p,output,actual,outerEnd-chrono::milliseconds(railTime*3/5));
                    if(AHC031_RAILS==11||(AHC031_RAILS==15&&rails31::spare(s)>=s.w*20))railpath31::search(s,output,actual,outerEnd-chrono::milliseconds(railTime/4),true,true);
                    railspatch31::search(s,output,actual,outerEnd,true);
                }
            }else if constexpr(AHC031_RAILS>=6){
                if constexpr(AHC031_RAILS!=7)
                    railpath31::search(s,output,actual,outerEnd-chrono::milliseconds(railTime/3),true,AHC031_RAILS!=8);
                if constexpr(AHC031_RAILS!=9)
                    railspatch31::search(s,output,actual,outerEnd,true);
            }else railspatch31::search(s,output,actual,outerEnd,AHC031_RAILS!=4);
        }
    }
'''+target)
(p/'candidate.cpp').write_text(s)
