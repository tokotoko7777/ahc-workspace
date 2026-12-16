#!/usr/bin/env python3
import sys
from pathlib import Path
s=Path(sys.argv[1]).read_text();a=s.index('struct Set {');b=s.index('struct Evidence {',a)
inc=Path(__file__).with_name('proof_index.inc').read_text()
Path(sys.argv[2]).write_text('#include <bits/stdc++.h>\nusing namespace std;\n'+s[a:b]+inc+'''
int main(){
 mt19937_64 r(7543193);
 uint64_t total=0,hits=0,skip=0;
 for(int i=0;i<700;++i){
    LowProofIndex p;
    unordered_map<Edge,int,EdgeHash> exact;
    vector<Edge> stored;
    const int planned=i%13;
    p.init(planned);
    for(int a=0;a<850;++a){
       auto generate=[&]{
            Set x,y,all;
            int n=1+r()%9,m=1+r()%11;
            for(int i=0;i<n;++i){int k;do{k=r()%100;}while(all.contains(Set::one(k)));all.add(k);x.add(k);}
            for(int i=0;i<m;++i){int k;do{k=r()%100;}while(all.contains(Set::one(k)));all.add(k);y.add(k);}
            return x<y?Edge{x,y}:Edge{y,x};
       };
       const Edge k=generate();
       const int v=int(r()%3)-1;
       const auto[it,newElement]=exact.try_emplace(k,v);
       if(newElement){stored.push_back(k);p.mark(k,v);}
       for(int z=0;z<5;++z){
          const Edge q=z==0?stored[r()%stored.size()]:generate();
          const auto it=exact.find(q);const int w=it==exact.end()?2:it->second;
          if constexpr(J25_PROOFINDEX==4) assert(p.direct(q)==w);
          else {
             const bool reply=p.maybe(q,q.l.size(),q.r.size());
             assert(reply||w==2); skip+=!reply;
          }
          hits+=w!=2;++total;
       }
    }
 }
 cout<<J25_PROOFINDEX<<' '<<total<<" exact membership checks, "<<hits<<" hits, "<<skip<<" safe skips\\n";
}
''')
