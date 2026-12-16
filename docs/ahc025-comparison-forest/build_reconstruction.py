#!/usr/bin/env python3
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'incumbent.cpp').read_text()
s='// AHC025 behavioral reconstruction, new source digest. Original candidate digest: 74e668a14d5bf7ccca7e35a7b8b3b345c233983296f8117c0f35b4c55ed27957.\n#pragma GCC optimize("O3")\n'+s
def put(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
put('#ifndef AHC025_CERT_TEST',(p/'forest.inc').read_text()+(p/'exchange.inc').read_text()+'\n#ifndef AHC025_CERT_TEST')
put('    const vector<int>* ordered=nullptr;',
    '    const vector<int>* ordered=nullptr;\n    const array<Set,100>* rankDag=nullptr;')
put('        const bool forward=x<y;',
    '''        if(rankDag&&nx<=2&&ny<=2){
            int a[2],b[2],i=0,j=0;
            x.each([&](int k){a[i++]=k;});y.each([&](int k){b[j++]=k;});
            auto ge=[&](int u,int v){return (*rankDag)[u].contains(Set::one(v));};
            auto gt=[&](int u,int v){return ge(u,v)&&!ge(v,u);};
            auto beats=[&](const int* x,int n,const int* y,int m){
                if(n<m)return false;
                if(m==1){for(int k=0;k<n;++k)if(gt(x[k],y[0]))return true;return false;}
                for(int k=0;k<2;++k)if(gt(x[k],y[0])&&gt(x[k^1],y[1]))return true;
                return false;
            };
            if(beats(a,i,b,j)){++rankHits;return 1;}
            if(beats(b,j,a,i)){++rankHits;return -1;}
            if(i==1&&j==1&&ge(a[0],b[0])&&ge(b[0],a[0])){++rankHits;return 0;}
        }
        const bool forward=x<y;''')
put('    Scale scale{nullptr,q};','    const bool low=q<10*n;\n    Scale scale{nullptr,q};')
put('    if(AHC025_CERTIFIED||(AHC025_CHAIN_MODE&&q>=AHC025_CHAIN_MIN_RATIO*n))scale.memory=&book;',
    '    if(low||AHC025_CERTIFIED||(AHC025_CHAIN_MODE&&q>=AHC025_CHAIN_MIN_RATIO*n))scale.memory=&book;')
put('''    auto ordered=budgeted_order_buckets(std::move(items),q-reserve,
        [&](int a,int b){return scale.single(a,b);},rng);''',
'''    auto askOrder=[&](int a,int b){return scale.single(a,b);};
    std::unique_ptr<forest025::RankGraph> graph;
    std::vector<forest025::TournamentData> forest;
    if(low){
        reserve=q<3*n?q/4:q<5*n?q/3:q*2/5;
        reserve+=(q-reserve-n+1)/2;
        graph=std::make_unique<forest025::RankGraph>(n);
        const int parts=2,rankBudget=q-reserve;
        for(int i=0;i<parts;++i){
            const int from=n*i/parts,to=n*(i+1)/parts;
            auto slice=std::vector<int>(items.begin()+from,items.begin()+to);
            const int cash=rankBudget*(i+1)/parts-rankBudget*i/parts;
            forest.push_back(forest025::topTree(std::move(slice),cash,*graph,askOrder));
        }
        book.rankDag=&graph->reach;
    }
    auto ordered=low?std::vector<std::vector<int>>{std::move(items)}:
        budgeted_order_buckets(std::move(items),q-reserve,askOrder,rng);''')
put('    cert::stats.ranks=q-scale.queries;',
'''    std::unique_ptr<Moments> calibrated;
    if(low){
        calibrated=std::make_unique<Moments>(b.w,ordered,d,.018);
        forest025::tournamentMoments(forest,*calibrated,d,440);
        forest025::treeShrink(*calibrated);
        forest025::posteriorStart(b,*calibrated,rng,stop,75000);
        for(int i=0;i<n;++i)b.w[i]=std::max(.0001,calibrated->mean[i]);
    }
    cert::stats.ranks=q-scale.queries;''')
put('''      }else b.balance(scale,rng,stop);''','''      }else if(low){
        if(scale.queries>0){
            scale.memory=&book;scale.model=calibrated.get();
            forest025::valueExchange(b,scale,book,*calibrated,rng,stop);
            scale.memory=nullptr;scale.model=nullptr;
        }
      }else b.balance(scale,rng,stop);''')
(p/'candidate_reconstructed.cpp').write_text(s)
