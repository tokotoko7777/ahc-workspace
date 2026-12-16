#!/usr/bin/env python3
"""Spend the evidence-filter CPU savings on pair coverage, not repeated weight estimates."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-recent-filter.cpp').read_text()
lo=s.index('template<bool SaveComparisons=false>\nvoid valueExchange')
hi=s.index('} // namespace forest025',lo)
t=s[lo:hi]
def put(a,b):
 global t
 assert t.count(a)==1,(a,t.count(a))
 t=t.replace(a,b)
t='''#ifndef WB_PAIR_MORE
#define WB_PAIR_MORE 0
#endif
#ifndef WB_PAIRMORE_LOG
#define WB_PAIRMORE_LOG 0
#endif
'''+t
put('''    cert::PositiveParts pos;''','''    cert::PositiveParts pos;
    array<int,64> lastProposed;lastProposed.fill(-500);
    int altPairs=0,actualAlt=0,withAlternates=0,orig=0;''')
put('''        Proposed best;
        vector<Proposed> shortl;''','''        const int oldPairs=pairs.size();
        array<unsigned char,64> added{};
        if constexpr(WB_PAIR_MORE)if(SaveComparisons&&b.d>=3){
            struct Chance{int a,c;double v;};
            vector<Chance> unseen;
            const auto key=[](int a,int c){return a*8+c;};
            for(auto [a,c]:pairs)lastProposed[key(a,c)]=iteration;
            for(int a=0;a<b.d;++a)for(int c=a+1;c<b.d;++c){
                if(lastProposed[key(a,c)]==iteration)continue;
                double cov=0.;group[a].each([&](int i){cov+=adj[c][i];});
                const double z=m[a]-m[c],v=max(1.e-7,vv[a]+vv[c]-2.*cov);
                double val=z*z+v;
                if(WB_PAIR_MORE==3){
                    int prior=orient.infer(a,c);
                    if(prior==cert::unknown)prior=book.infer(group[a],group[c]);
                    val*=prior==0?0.:prior==cert::unknown?.55:1.;
                }
                if(WB_PAIR_MORE>=2)val*=1.+.3*min(8,iteration-lastProposed[key(a,c)]);
                unseen.push_back({a,c,val});
            }
            sort(unseen.begin(),unseen.end(),[](auto a,auto b){return a.v>b.v;});
            int total=0;
            if(WB_PAIR_MORE==1)total=b.d<=5?99:3;
            if(WB_PAIR_MORE==2)total=3;
            if(WB_PAIR_MORE==3)total=2;
            if(WB_PAIR_MORE==4)total=oldPairs>=10?1:3;
            total=min(total,int(unseen.size()));
            withAlternates+=total>0;
            for(int i=0;i<total;++i){
                auto [a,c,val]=unseen[i];
                if(!val)continue;
                pairs.emplace_back(a,c);lastProposed[key(a,c)]=iteration;added[key(a,c)]=1;++altPairs;
            }
            orig+=oldPairs;
        }
        Proposed best;
        vector<Proposed> shortl;''')
put('''        const Set A=group[a].cut(x),B=group[c].cut(y);
        const int used0=scale.queries;''','''        const Set A=group[a].cut(x),B=group[c].cut(y);
        actualAlt+=added[a*8+c]!=0;
        const int used0=scale.queries;''')
put('''    if constexpr(WB_FILTER_LOG)if(SaveComparisons&&b.d>=3)''','''    if constexpr(WB_PAIRMORE_LOG)if(SaveComparisons&&b.d>=3)
        cerr<<"WB_PAIRMORE "<<altPairs<<' '<<actualAlt<<' '<<withAlternates<<' '<<orig<<'\\n';
    if constexpr(WB_FILTER_LOG)if(SaveComparisons&&b.d>=3)''')
(p/'engine-more-pairs.cpp').write_text(s[:lo]+t+s[hi:])
