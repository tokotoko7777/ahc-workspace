#!/usr/bin/env python3
"""Compare broader no-victim exact destination prices with the actual capped live plan."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-receiver-exact-shadow.cpp').read_text()
def put(a,b):
 global s
 assert s.count(a)==1,(s.count(a),a)
 s=s.replace(a,b)
put('outside=0,lower=0,triples=0;I64 gain=0;',
    'outside=0,lower=0,triples=0,live_eligible=0,live_strict=0,live_missing=0;I64 gain=0,added=0;')
put('void measure_receivers(', 'I64 measure_receivers(')
put('''    if(n<2||n>3)return;
    if(++stat.opportunities%7!=0)return;''','''    if(n<2||n>3)return 0;
    if(++stat.opportunities%7!=0)return 0;''')
put('''    if(wide<source)stat.gain+=source-wide;
}
struct Live''','''    if(wide<source){stat.gain+=source-wide;return source-wide;}
    return 0;
}
void compare_receivers(I64 wide,I64 current){
    if(wide<=0)return;
    auto& st=recvaudit17::stat;
    ++st.live_eligible;
    if(wide<=current)return;
    ++st.live_strict;st.live_missing+=current<=0;st.added+=wide-std::max(I64(0),current);
}
struct Live''')
put('''        Window w;
        bool path=false;
        if constexpr(AHC017_SHARE_PATH)''','''        Window w;
        bool path=false;
        I64 wide=0;
        if constexpr(AHC017_SHARE_PATH)''')
put('''if constexpr(AHC017_RECEIVER_EXACT)measure_receivers(paths,r,sites,tree,sys,x,load);''','''if constexpr(AHC017_RECEIVER_EXACT)wide=measure_receivers(paths,r,sites,tree,sys,x,load);''')
put('''            if constexpr(AHC017_PATH_REQUIRED){++profile.no_menu;return false;}''','''            if constexpr(AHC017_PATH_REQUIRED){++profile.no_menu;compare_receivers(wide,0);return false;}''')
put('''            if(plan.value>=0){++profile.no_safe;return false;}''','''            compare_receivers(wide,-plan.value);
            if(plan.value>=0){++profile.no_safe;return false;}''')
put('''<<" receiver_exact_subsets="<<re.subsets<<" receiver_exact_gain="<<re.gain<<' ';''','''<<" receiver_exact_subsets="<<re.subsets<<" receiver_exact_gain="<<re.gain
             <<" receiver_live_eligible="<<re.live_eligible<<" receiver_live_strict="<<re.live_strict
             <<" receiver_live_missing="<<re.live_missing<<" receiver_live_added="<<re.added<<' ';''')
(p/'engine-receiver-compare-shadow.cpp').write_text(s)
