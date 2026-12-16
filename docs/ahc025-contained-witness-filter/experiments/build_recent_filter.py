#!/usr/bin/env python3
"""Drop recent dominance witnesses impossible for the unchanged pair of bags."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-aggregate-update.cpp').read_text()
def put(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
put('''struct Book {
''','''#ifndef WB_FILTER
#define WB_FILTER 0
#endif
#ifndef WB_FILTER_LOG
#define WB_FILTER_LOG 0
#endif
struct Book {
''')
put('''    int infer(Set a,Set b){''','''    int infer(Set a,Set b,const Evidence* allowed=nullptr,int nAllowed=0){''')
put('''        for(int i=0;i<count;++i){
            const auto& b=recent[i];''','''        if(!allowed){allowed=recent.data();nAllowed=count;}
        for(int i=0;i<nAllowed;++i){
            const auto& b=allowed[i];''')
lo=s.index('template<bool SaveComparisons=false>\nvoid valueExchange')
hi=s.index('} // namespace forest025',lo)
t=s[lo:hi]
def put(a,b):
 global t
 assert t.count(a)==1,(a,t.count(a))
 t=t.replace(a,b)
put('''    cert::PositiveParts pos;''','''    cert::PositiveParts pos;
    long long got=0,savedInspect=0,samples=0;''')
put('''        auto search=[&](int a,int c){
            int prior=orient.infer(a,c);''','''        auto search=[&](int a,int c){
            array<cert::Evidence,12> local;
            int nlocal=0;
            if constexpr(WB_FILTER)if(SaveComparisons&&b.d>=3){
                const auto A=group[a],B=group[c];
                for(int i=0;i<book.count;++i){
                    const auto w=book.recent[i];
                    if(w.sign>=0&&(A.contains(w.l)||B.contains(w.l))||
                       w.sign<=0&&(A.contains(w.r)||B.contains(w.r)))local[nlocal++]=w;
                }
            }
            auto known=[&](Set L,Set R){
                if constexpr(WB_FILTER)if(SaveComparisons&&b.d>=3){
                    if constexpr(WB_FILTER_LOG){++got;savedInspect+=book.count-nlocal;}
                    const int answer=book.infer(L,R,local.data(),nlocal);
                    if constexpr(WB_FILTER==2){
                        if((++samples&7)==0)assert(book.infer(L,R)==answer);
                    }
                    return answer;
                }
                return book.infer(L,R);
            };
            int prior=orient.infer(a,c);''')
put('''                prior=book.infer(group[a],group[c]);''','''                prior=known(group[a],group[c]);''')
put('''                int s=(!x||!y)?int(bool(x))-int(bool(y)):book.infer(x,y);''','''                int s=(!x||!y)?int(bool(x))-int(bool(y)):known(x,y);''')
put('''                int t=book.infer(A,B);''','''                int t=known(A,B);''')
put('''    if constexpr(WB_AGG_LOG)''','''    if constexpr(WB_FILTER_LOG)if(SaveComparisons&&b.d>=3)
        cerr<<"WB_FILTER "<<got<<' '<<savedInspect<<' '<<samples/8<<'\\n';
    if constexpr(WB_AGG_LOG)''')
s=s[:lo]+t+s[hi:]
(p/'engine-recent-filter.cpp').write_text(s)
