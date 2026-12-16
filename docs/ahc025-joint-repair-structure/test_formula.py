#!/usr/bin/env python3
from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('fastsrc',type=Path);p.add_argument('out',type=Path)
a=p.parse_args()
s=a.fastsrc.read_text()
risk=Path(__file__).with_name('risk.inc').read_text()
t=risk.index('inline double gini(')
gini=risk[t:risk.index('void refine',t)]
b=s.index('struct JointGain {')
j=s[b:s.index('\nstruct Proposed',b)]
x=Path(__file__).with_name('parents').joinpath('incumbent.cpp').read_text()
l=x.index('struct JointGain {')
old=x[l:x.index('\nstruct Proposed',l)].replace('JointGain','OldGain')
a.out.write_text('''#include <bits/stdc++.h>
using namespace std;
namespace cert { constexpr int unknown=2; }
'''+gini+'\n'+j+'\n'+old+'''
int main(){
 mt19937 rng(54380141);
 auto x=[&]{return (double(rng())+.5)/4294967296.;};
 int same=0,g=0;
 for(int it=0;it<89000;++it){
   const double ma=(x()-.5)*5., mb=(x()-.5)*5.,st=.03+x()*3.,sc=.03+x()*3.,rho=(2*x()-1.)*.999;
   const int opts[]={-1,0,1,2};
   const int s=opts[rng()%4],t=opts[rng()%4],p=opts[rng()%4];
   double plus=0.;
   const double z=JointGain::value(ma,mb,st,sc,rho,s,t,p,&plus);
   assert(z==OldGain::value(ma,mb,st,sc,rho,s,t,p));
   assert((p==2||p==1?OldGain::value(ma,mb,st,sc,rho,s,t,1):0.)==plus);
   ++same;
   const double q=abs(ma)/st;
   const double exact=st*(.79788456080286535588*exp(-.5*q*q)+q*erf(q*.70710678118654752440));
   assert(abs(gini(ma,st*st)-exact)<1.55e-6*st);
   ++g;
 }
 cout<<same<<" IEEE sign splits; "<<g<<" folded Gaussian bounds\\n";
}
''')
