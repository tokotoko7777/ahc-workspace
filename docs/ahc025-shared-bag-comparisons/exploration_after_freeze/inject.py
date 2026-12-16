#!/usr/bin/env python3
from pathlib import Path
a=Path(__file__).resolve().parent
s=(a.parent/'candidate.cpp').read_text()
s='#ifndef H25_REUSE\n#define H25_REUSE 0\n#endif\n'+s
def put(x,y):
 global s
 assert s.count(x)==1,(x,s.count(x))
 s=s.replace(x,y)
put('''} stat;
struct Node''','''} stat;
struct Reuse25 {long long scanned=0, matching=0, unique=0, outside=0, selected=0;} reuse25;
struct Node''')
put('''const Moments* posterior=nullptr){
    struct C''','''const Moments* posterior=nullptr,const Book* history=nullptr){
    struct C''')
put('''    vector<C> rejected;
    for(auto x:v){''','''    if constexpr(H25_REUSE){
        if(rich&&share&&history&&!v.empty()){
            vector<pair<double,Set>> ext;
            for(int j=0;j<history->count;++j){
                const auto& z=history->recent[j];
                ++reuse25.scanned;
                if(!z.sign)continue;
                const Set x=z.sign>0?z.l:z.r,y=z.sign>0?z.r:z.l;
                if(!p.H.contains(x)||!p.L.contains(y))continue;
                ++reuse25.matching;
                Set q=p.H.cut(x)|y;
                double w=total(q,b);
                if(w<half)q=p.all.cut(q);
                if(!q||q==p.all||q==p.H||q==p.L)continue;
                if(any_of(ext.begin(),ext.end(),[&](auto t){return t.second==q;}))continue;
                ext.emplace_back(abs(w-half),q);++reuse25.unique;
                if(none_of(v.begin(),v.begin()+min<int>(v.size(),limit),[&](auto t){return t.p==q;}))
                    ++reuse25.outside;
            }
            if constexpr(H25_REUSE>=2){
                sort(ext.begin(),ext.end());
                for(auto [cost,q]:ext){
                    if(int(p.node.size())>=min(limit/3,H25_REUSE==2?4:8))break;
                    if(any_of(p.node.begin(),p.node.end(),[&](auto t){return t.p==q;}))continue;
                    if(any_of(v.begin(),v.begin()+min<int>(v.size(),limit/3),[&](auto t){return t.p==q;}))continue;
                    p.node.push_back({q,cost});++reuse25.selected;
                }
            }
        }
    }
    vector<C> rejected;
    for(auto x:v){''')
put('''if((H25_POP||H25_LADDER)&&any_of(p.node.begin(),p.node.end(),[&](auto a){return a.p==x.p;}))continue;''','''if((H25_POP||H25_LADDER||H25_REUSE>=2)&&any_of(p.node.begin(),p.node.end(),[&](auto a){return a.p==x.p;}))continue;''')
put('''create(p,b,h,l,rng,rich,share,&model);''','''create(p,b,h,l,rng,rich,share,&model,&book);''')
put('''    if(H25_LOG&&H25_PROJECT){auto t=projector.stat;''','''    if(H25_REUSE)cerr<<"H25 reuse_scanned="<<reuse25.scanned<<" reuse_same_bags="<<reuse25.matching
        <<" reuse_unique="<<reuse25.unique<<" reuse_outside="<<reuse25.outside<<" reuse_selected="<<reuse25.selected<<'\\n';
    if(H25_LOG&&H25_PROJECT){auto t=projector.stat;''')
(a/'experiment.cpp').write_text(s)
