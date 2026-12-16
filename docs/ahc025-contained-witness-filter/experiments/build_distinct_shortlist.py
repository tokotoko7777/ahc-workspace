#!/usr/bin/env python3
"""Use the same expensive repricing budget on genuinely different exchange candidates."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-aggregate-update.cpp').read_text()
lo=s.index('template<bool SaveComparisons=false>\nvoid valueExchange')
hi=s.index('} // namespace forest025',lo)
t=s[lo:hi]
def put(a,b):
 global t
 assert t.count(a)==1,(a,t.count(a))
 t=t.replace(a,b)
t='''#ifndef WB_DISTINCT
#define WB_DISTINCT 0
#endif
#ifndef WB_DISTINCT_LOG
#define WB_DISTINCT_LOG 0
#endif
'''+t
put('''    cert::PositiveParts pos;''','''    cert::PositiveParts pos;
    int dupe=0,swapped=0,isolated=0,rounds=0,slots=0,oneProof=0;
''')
put('''                    if(int(shortl.size())<bound||v>shortl.front().value){
                        if(int(shortl.size())==bound){pop_heap(shortl.begin(),shortl.end(),orderPriority);shortl.pop_back();}
                        shortl.push_back({a,c,s,t,cost,x,y,v,mt,mc,sqrt(tv),sqrt(cv),(gxt-tv)/sqrt(tv*cv),prior});
                        push_heap(shortl.begin(),shortl.end(),orderPriority);
                    }''','''                    if(int(shortl.size())<bound||v>shortl.front().value){
                        Proposed p={a,c,s,t,cost,x,y,v,mt,mc,sqrt(tv),sqrt(cv),(gxt-tv)/sqrt(tv*cv),prior};
                        if constexpr(WB_DISTINCT)if(SaveComparisons&&b.d>=3){
                            int localCount=0,heavyCount=0,localWorst=-1,heavyWorst=-1;
                            for(int j=0;j<(int)shortl.size();++j){
                                const auto& old=shortl[j];
                                if(old.a==a&&old.b==c){
                                    if(old.x==x&&old.y==y){++dupe;return;}
                                    ++localCount;
                                    if(localWorst<0||old.value<shortl[localWorst].value)localWorst=j;
                                }
                                if(old.cost==2){
                                    ++heavyCount;
                                    if(heavyWorst<0||old.value<shortl[heavyWorst].value)heavyWorst=j;
                                }
                            }
                            const int pairCap=max(8,bound/(b.d-1));
                            if((WB_DISTINCT==2||WB_DISTINCT==4)&&localCount>=pairCap){
                                ++isolated;
                                if(v>shortl[localWorst].value){
                                    ++swapped;shortl[localWorst]=p;make_heap(shortl.begin(),shortl.end(),orderPriority);
                                }
                                return;
                            }
                            if((WB_DISTINCT==3||WB_DISTINCT==4)&&cost==2&&heavyCount>=bound*3/4&&shortl.size()==bound){
                                ++isolated;
                                if(v>shortl[heavyWorst].value){
                                    ++swapped;shortl[heavyWorst]=p;make_heap(shortl.begin(),shortl.end(),orderPriority);
                                }
                                return;
                            }
                        }
                        if(int(shortl.size())==bound){pop_heap(shortl.begin(),shortl.end(),orderPriority);shortl.pop_back();}
                        shortl.push_back(p);
                        push_heap(shortl.begin(),shortl.end(),orderPriority);
                    }''')
put('''        if(!shortl.empty()&&best.cost>0){''','''        if(!shortl.empty()&&best.cost>0){
            ++rounds;slots+=shortl.size();
            if constexpr(WB_DISTINCT_LOG)for(const auto& p:shortl)oneProof+=p.cost==1;''')
put('''    if constexpr(WB_AGG_LOG)''','''    if constexpr(WB_DISTINCT_LOG)if(SaveComparisons&&b.d>=3)
        cerr<<"WB_DISTINCT "<<dupe<<' '<<swapped<<' '<<isolated<<' '<<rounds<<' '<<slots<<' '<<oneProof<<'\\n';
    if constexpr(WB_AGG_LOG)''')
(p/'engine-distinct-shortlist.cpp').write_text(s[:lo]+t+s[hi:])
