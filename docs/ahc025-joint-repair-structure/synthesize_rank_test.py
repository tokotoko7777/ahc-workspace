#!/usr/bin/env python3
from pathlib import Path
import sys
s=Path(sys.argv[1]).read_text()
st=s.index('struct Set {');en=s.index('\nstruct Edge',st)
h=Path(__file__).with_name('library').joinpath('two_rank_matching.hpp').read_text().replace('#pragma once','')
Path(sys.argv[2]).write_text('#include <bits/stdc++.h>\nusing namespace std;\n'+s[st:en]+'\n'+h+'''
int main(){
 mt19937 r(74876116);
 int cnt=0;
 for(int g=0;g<1100;++g){
  array<Set,100> ge;
  int n=80+r()%21;
  int cls[100];for(int i=0;i<n;++i)cls[i]=r()%40;
  int R[40];for(int i=0;i<40;++i)R[i]=i;
  int ord[40];iota(ord,ord+40,0);shuffle(ord,ord+40,r);
  for(int i=0;i<n;++i)for(int j=0;j<n;++j)
   if(cls[i]==cls[j]||(ord[cls[i]]>ord[cls[j]]&&r()%6==0))ge[i].add(j);
  for(int j=0;j<n;++j)for(int i=0;i<n;++i)if(ge[i].contains(Set::one(j)))ge[i]=ge[i]|ge[j];
  ahc_two_rank::Index<Set,100> f;f.build(ge,n);
  for(int t=0;t<430;++t){
   int a[2],b[2],nx=1+r()%2,ny=1+r()%2;
   Set x,y,all;
   for(int i=0;i<nx;++i){int j;do{j=r()%n;}while(all.contains(Set::one(j)));x.add(j);all.add(j);a[i]=j;}
   for(int i=0;i<ny;++i){int j;do{j=r()%n;}while(all.contains(Set::one(j)));y.add(j);all.add(j);b[i]=j;}
   auto weak=[&](int a,int c){return ge[a].contains(Set::one(c));};
   auto gt=[&](int a,int c){return weak(a,c)&&!weak(c,a);};
   auto yes=[&](int* l,int i,int* r,int j){
      if(i<j)return false;
      if(j==1){for(int k=0;k<i;++k)if(gt(l[k],r[0]))return true;return false;}
      return (gt(l[0],r[0])&&gt(l[1],r[1]))||(gt(l[1],r[0])&&gt(l[0],r[1]));
   };
   int want=yes(a,nx,b,ny)?1:yes(b,ny,a,nx)?-1:nx==1&&ny==1&&weak(a[0],b[0])&&weak(b[0],a[0])?0:2;
   assert(f.infer(x,y,nx,ny)==want);++cnt;
  }
 }
 cout<<cnt<<" exact ordinal bipartite matching queries\\n";
}
''')
