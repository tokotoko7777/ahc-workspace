#!/usr/bin/env python3
from pathlib import Path
import sys
base=Path(sys.argv[1]).read_text()
def rep(a,b):
    global base
    if base.count(a)!=1:raise ValueError(f"expected unique anchor {a}")
    base=base.replace(a,b)
rep('#define AHC012_REPLACEMENT 1','#define AHC012_REPLACEMENT 0')
rep('int boundary[2][50]{}, cols=0, stride[2]{};',
    'int boundary[2][MAXK]{}, cols[2]{}, stride[2]{};')
rep('void init(const Input& g,int s,mt19937& rnd) {\n        cols=s;stride[0]=1;stride[1]=s+1;',
    '''void init(const Input& g,int s,mt19937& rnd){init(g,s,s,rnd);}
    void init(const Input& g,int sx,int sy,mt19937& rnd) {
        cols[0]=sx;cols[1]=sy;stride[0]=1;stride[1]=sx+1;''')
rep('fill_n(size,(s+1)*(s+1),0);\n        for(int d=0;d<2;++d) {',
    'fill_n(size,(sx+1)*(sy+1),0);\n        for(int d=0;d<2;++d) {\n            int s=cols[d];')
rep('lower_bound(boundary[0],boundary[0]+s,g.pt[i].x)','lower_bound(boundary[0],boundary[0]+sx,g.pt[i].x)')
rep('lower_bound(boundary[1],boundary[1]+s,g.pt[i].y)','lower_bound(boundary[1],boundary[1]+sy,g.pt[i].y)')
rep('key[i]=x+(s+1)*y; ++size[key[i]];','key[i]=x+(sx+1)*y; ++size[key[i]];')
rep('for(int i=0;i<(s+1)*(s+1);++i)h.add(g.demand,size[i]);','for(int i=0;i<(sx+1)*(sy+1);++i)h.add(g.demand,size[i]);')
rep('out.reserve(2*cols);','out.reserve(cols[0]+cols[1]);')
rep('for(int d=0;d<2;++d)for(int i=0;i<cols;++i)','for(int d=0;d<2;++d)for(int i=0;i<cols[d];++i)')
rep('int d=rng()%2,q=rng()%board.cols,old=board.boundary[d][q];',
    'int d=rng()%2,q=rng()%board.cols[d],old=board.boundary[d][q];')
rep('int hi=q+1<board.cols?board.boundary[d][q+1]-1:RANGE;',
    'int hi=q+1<board.cols[d]?board.boundary[d][q+1]-1:RANGE;')
rep('        board.init(g,dim,rng);',
'''        int nx=dim,ny=dim;
        if(j>=3) {
            // Keep nominal cell area from the old symmetric scale; spend more
            // of the same 100-cut budget on one family. A transversal now
            // couples fewer strips, reducing damage to other counted cells.
            constexpr double narrow[3]={.42,.58,.32};
            const int cells=(dim+1)*(dim+1);
            int h=clamp(int(lround((dim+1)*narrow[j-3]))-1,3,dim);
            auto wide=[&](int y){return max(3,int(lround(double(cells)/(y+1)))-1);};
            while(h<dim&&h+wide(h)>g.k)++h;
            int w=min(g.k-h,wide(h));
            if(j==4)nx=h,ny=w;
            else nx=w,ny=h;
        }
        board.init(g,nx,ny,rng);''')
sys.stdout.write(base)

