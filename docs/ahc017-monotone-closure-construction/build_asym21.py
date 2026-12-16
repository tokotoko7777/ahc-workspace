#!/usr/bin/env python3
"""Insert only an asymmetric two-day 2+1 possibility into a fixed-work-verified floor baseline."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'cache_only.cpp').read_text()
key='namespace floor17 {\nstruct Floor'
assert s.count(key)==1
s=s.replace(key,(p/'dual17.inc').read_text()+'\n'+
            (p/'asym21.inc').read_text()+'\n'+key)
lo=s.index('namespace floor17 {\nstruct Floor');hi=s.index('#ifndef AHC017_NO_MAIN',lo)
t=s[lo:hi]
def put(a,b):
 global t
 assert t.count(a)==1,(a,t.count(a))
 t=t.replace(a,b)
put('''TP stop,SearchStats& stats,sparse17::Profile& price,cut_screen17::Profile& proof,eligibility17::More& extra){''','''TP stop,SearchStats& stats,sparse17::Profile& price,cut_screen17::Profile& proof,eligibility17::More& extra,
    const std::vector<std::pair<int,int>>& xy){''')
put('''    Floor none{};
    Distances sys(g,x);''','''    Floor none{};
    asym21::Holes dual;
    std::vector<int> cuts;
    if constexpr(AHC017_B21>=2)dual.setup(r,xy);
    cuts.reserve(r.k);
    Distances sys(g,x);''')
put('''    I64 cost=stats.sampled_before;
    for(;AHC017_FIXED_PROPOSALS''','''    I64 cost=stats.sampled_before;
    SearchRng branch{0x9b5ec264fb5b7931uLL};
    auto attempt=[&](const Proposal& seed){
        if((branch.next()%AHC017_B21_PERIOD)!=0)return;
        const auto edits=asym21::offer(dual,r,g,guide,index,load,x,seed,branch,cuts);
        if(edits.count!=3)return;
        int dates[2]{edits.old[0],edits.next[0]},opens[2][2]{{edits.a[0],edits.a[1]},{edits.a[2],-1}},
            closes[2][2]{{edits.a[2],-1},{edits.a[0],edits.a[1]}};
        const int oi[2]{2,1},ci[2]{1,2};
        const Floor* fl[2][2]{{&open(dates[0],opens[0][0]),&open(dates[0],opens[0][1])},
                              {&open(dates[1],opens[1][0]),&none}};
        I64 floor=fl[0][0]->sum+fl[0][1]->sum+fl[1][0]->sum;
        I64 gain=0;
        bool reachable=true,abort=false;
        ++asym21::prof.exact;
        edits.apply(x);
        for(int i=0;i<n&&!abort&&reachable;++i)for(int d=0;d<2;++d){
            if(!AHC017_FIXED_PROPOSALS&&SearchClock::now()>=stop){abort=true;break;}
            auto& dst=patch[2*i+d];
            auto& old=cache[dates[d]*n+i];
            bundle17::update(sys,old,dates[d],opens[d],oi[d],closes[d],ci[d],dst,stats.update);
            if(!dst.connected){reachable=false;break;}
            const I64 value=I64(sites.weight[i])*(dst.sum-old.sum);
            const I64 lower=fl[d][0]->term[i]+fl[d][1]->term[i];
            assert(value>=lower);
            gain+=value;floor+=value-lower;
            if(floor>=0){++asym21::prof.root_skips;abort=true;break;}
        }
        if(!abort&&reachable)++asym21::prof.valid;
        if(!reachable||abort||gain>=0){edits.undo(x);return;}
        ++asym21::prof.accepted;asym21::prof.gains-=gain;++stats.accepted;
        if constexpr(AHC017_B21_TRACE)
            std::cerr<<"B21 "<<edits.a[0]<<' '<<edits.a[1]<<' '<<edits.a[2]<<' '<<dates[0]<<' '<<dates[1]<<' '<<gain<<'\\n';
        cost+=gain;
        --load[dates[0]];++load[dates[1]];assert(load[dates[1]]<=r.k);
        index.move(edits);
        for(int d=0;d<2;++d){
            ++timestamp[dates[d]];
            for(int i=0;i<n;++i)sys.commit(cache[dates[d]*n+i],patch[2*i+d]);
        }
        best=x;
    };
    for(;AHC017_FIXED_PROPOSALS''')
put('''        if(!ok||abort||delta>0||(delta==0&&(rng.next()&3)!=0)){
            if(!ok)++stats.bad;undo_move(x,p);continue;
        }''','''        if(!ok||abort||delta>0||(delta==0&&(rng.next()&3)!=0)){
            if(!ok)++stats.bad;undo_move(x,p);
            if constexpr(AHC017_B21)if(AHC017_FIXED_PROPOSALS||SearchClock::now()+std::chrono::milliseconds(8)<stop)attempt(p);
            continue;
        }''')
s=s[:lo]+t+s[hi:]
a='floor17::search(r,g,sources,start,cutoff,stats,ped,screen,eligibility)'
assert s.count(a)==1
s=s.replace(a,a[:-1]+',xy)')
b='''    std::uint64_t hash=1469598103934665603ULL;'''
assert s.count(b)==1
s=s.replace(b,'''    const auto& as=asym21::prof;
    std::cerr<<"asym21_trigger="<<as.trigger<<" no_capacity="<<as.no_capacity<<" no_extra="<<as.no_extra
             <<" bad_target="<<as.bad_target<<" cycle="<<as.cycle<<" dual_open="<<as.dual_open
             <<" no_victim="<<as.no_victim<<" exact="<<as.exact<<" asym_valid="<<as.valid
             <<" asym_accept="<<as.accepted<<" asym_prune="<<as.root_skips<<" asym_gain="<<as.gains<<' ';
'''+b)
(p/'engine-asym21.cpp').write_text(s)
