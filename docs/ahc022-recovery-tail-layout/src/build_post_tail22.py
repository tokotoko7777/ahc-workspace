import sys
from pathlib import Path
src=Path(sys.argv[1]).read_text()
fragment=Path(__file__).with_name('post_tail22.inc').read_text()
tag='static Outcome choose('
end='    if(a.weakest<=0||Steady::now()>=stop)return U;'
assert src.count(tag)==src.count(end)==1
hook='''
#if AHC022_POST_TAIL && AHC022_DIP_MODE==1
    // This pilot changes only the nine-warm-query branch; low noise is untouched.
    if(s>220){
#ifdef AHC022_POST_TAIL_FIXED
        const auto postStop=Steady::time_point::max();
#else
        const auto postStop=std::min(stop,Steady::now()+std::chrono::milliseconds(AHC022_POST_MS));
#endif
        const auto post=addPostTail(h,loc,P,offs,U.field,U.scaled,a,b,s,amp,postStop);
        U.minratio=post.weak/std::max(1e-12,b.weakest);
        U.debt_ratio=post.row_debt/b.debt;
    }
#endif
'''
print(src.replace(tag,fragment+'\n'+tag,1).replace(end,end+'\n'+hook,1),end='')
