#!/usr/bin/env python3
"""Change only the exact nearest-5 evaluator for fixed rendering equivalence."""
import sys,hashlib
from pathlib import Path
x=Path(sys.argv[1]).read_bytes()
assert hashlib.sha256(x).hexdigest()=='2870a5c423d59a3db55f0915f0970e0c2a65427efa99c1068c2d08ab972c5357'
a=x.decode()
lo=a.index('static Result five(')
hi=a.index('static array<Result,2> brute(',lo)
bridge='''static Result five(int q,const array<V,5>& x,V g){
    exact5grid::T tubes{};for(int i=0;i<5;++i)for(int j=0;j<3;++j)tubes[i][j]=x[i][j];
    const exact5grid::V goal{g[0],g[1],g[2]};
    exact5grid::Bank b(tubes);exact5grid::Counts counts;
    const auto h=q%2==0?exact5grid::exact<2>(b,goal,q/2,counts):exact5grid::Ans{};
    const auto ans=exact5grid::exact<4>(b,goal,q,counts,q%2==0?&h:nullptr);
    return {ans.err,ans.w};
}
'''
a=a[:lo]+bridge+a[hi:]
z='#include "k4_helpers.inc"'
assert a.count(z)==1
a=a.replace(z,z+'\n#include "k5_plane_kernel.hpp"')
Path(sys.argv[2]).write_text(a)
