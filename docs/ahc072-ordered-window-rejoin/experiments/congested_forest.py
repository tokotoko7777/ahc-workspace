#!/usr/bin/env python3
from pathlib import Path
import sys
s=Path(sys.argv[1]).read_text()
def r(a,b):
 global s
 assert s.count(a)==1,a
 s=s.replace(a,b)
r('     bool use_order;\n     array<Sheet,12> near;', '''     bool use_order,use_cap;
     array<Sheet,12> near,with_ground,free_only;
     void static_geometry(){
        for(int c=0;c<p.K;++c)for(int mode=0;mode<2;++mode){
           auto& d=mode?free_only[c]:with_ground[c];
           const int h=p.homes[c];d.fill(-1);d[h]=0;
           short q[V];q[0]=h;int n=1;
           for(int j=0;j<n;++j){
              int u=q[j];
              for(int a=0;a<4;++a)for(int l=0;l<2-mode;++l){
                 const int v=p.ray[u][a][l];
                 if(v<0||d[v]>=0||(l&&p.g0[v]<0)||(mode&&p.g0[v]>=0))continue;
                 d[v]=1+d[u];q[n++]=v;
              }
           }
           if(mode)for(int pos=0;pos<p.s;++pos)if(p.g0[pos]>=0){
              int best=100000;
              for(int a=0;a<4;++a){
                 const int v=p.ray[pos][a][0];
                 if(v>=0&&p.g0[v]<0&&d[v]>=0)best=min(best,int(d[v])+1);
              }
              if(best<100000)d[pos]=best;
           }
        }
     }
     int path_cost(int c,int from,int load)const {
        const int base=near[c][from];
        if(!use_cap)return base;
        if(load==8)return free_only[c][from]<0?base+8:free_only[c][from];
        const int support=with_ground[c][from];
        return support<0?base:(support+base+1)/2;
     }''')
r('ShapeCost(const Problem& z,bool ord):p(z),use_order(ord),near(z.d0),tour(ord?0:1u<<z.K) {',
'''ShapeCost(const Problem& z,bool ord,bool cap=false):p(z),use_order(ord),use_cap(cap),near(z.d0),tour(ord?0:1u<<z.K) {
        if(cap)static_geometry();''')
r('best=min(int(near[a][at])+goal(x,p.homes[a]),int(near[b][at])+goal(y,p.homes[b]));',
  'best=min(path_cost(a,at,h)+goal(x,p.homes[a]),path_cost(b,at,h)+goal(y,p.homes[b]));')
r('ShapeCost f(*this,kind%2==0);','ShapeCost f(*this,kind%2==0||kind==5,kind>=5);')
Path(sys.argv[2]).write_text(s)
