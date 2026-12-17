from pathlib import Path
import sys
b=Path(sys.argv[1]).read_text()
inc=Path(sys.argv[2]).read_text()
tag='static Outcome choose('
assert b.count(tag)==1
b=b.replace(tag,inc+'\n'+tag,1)
a='''    const auto a=information(loc,P,offs,U.field,s,amp),b=information(loc,P,offs,U.scaled,s,amp);
    U.minratio=a.weakest/std::max(1e-12,b.weakest);U.debt_ratio=a.debt/b.debt;
    if(a.weakest<=0||Steady::now()>=stop)return U;
'''
z='''    auto a=information(loc,P,offs,U.field,s,amp),b=information(loc,P,offs,U.scaled,s,amp);
    U.minratio=a.weakest/std::max(1e-12,b.weakest);U.debt_ratio=a.debt/b.debt;
#if AHC022_DIP_REPAIR
    if(U.minratio<.97||U.debt_ratio>1.01){
        auto next=repair(h,fixed,loc,P,offs,U.field,a,s,amp,.98*b.weakest,stop);
        if(!next)return U;
        U.field=std::move(*next);
        U.scaled=scale(h,fixed,old,U.oldE,U.field.e);
        if(U.scaled.t.empty()||U.scaled.e<=0||std::abs(double(U.scaled.e)/U.field.e-1)>.01)return U;
        a=information(loc,P,offs,U.field,s,amp);b=information(loc,P,offs,U.scaled,s,amp);
        U.minratio=a.weakest/std::max(1e-12,b.weakest);U.debt_ratio=a.debt/b.debt;
        if(U.minratio<.97||U.debt_ratio>1.01)return U;
    }
#endif
    if(a.weakest<=0||Steady::now()>=stop)return U;
'''
assert b.count(a)==1
print(b.replace(a,z,1),end='')
