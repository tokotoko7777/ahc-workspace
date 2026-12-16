#!/usr/bin/env python3
"""Large legal exchange: swap the two forest colors on whole connected components of their union."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'cache_only.cpp').read_text()
a='namespace floor17 {\nstruct Floor'
assert s.count(a)==1
s=s.replace(a,(p/'dual17.inc').read_text()+'\n'+(p/'dual_component_swap.inc').read_text()+'\n'+a)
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
    comp17::Components dual;
    if constexpr(AHC017_COMPONENT)dual.init(r.e,xy);
    std::vector<Tree> new_tree(AHC017_COMPONENT?2*n:0);
    Distances sys(g,x);''')
put('''    I64 cost=stats.sampled_before;
    for(;AHC017_FIXED_PROPOSALS''','''    I64 cost=stats.sampled_before;
    SearchRng move_rng{0xcaccfef0c9765441uLL};
    auto renew=[&](const Proposal& previous){
        if(move_rng.next()%AHC017_COMPONENT_PERIOD)return;
        const int a=previous.da,b=previous.db;
        auto edits=comp17::offer(dual,x,index,a,b,r.k,load,guide,move_rng);
        if(edits.empty())return;
        const int next[2]{b,a},d[2]{a,b};
        std::vector<int> old;old.reserve(edits.size());
        I64 floor=0,delta=0;
        std::array<std::array<I64,20>,2> cur{};
        for(int i:edits){
            const int side=x[i]==a?0:1;
            const auto z=open(x[i],i);
            floor+=z.sum;
            for(int j=0;j<n;++j)cur[side][j]+=z.term[j];
            old.push_back(x[i]);
            x[i]=next[side];
        }
        ++comp17::log.priced;
        bool ok=true;
        for(int j=0;j<n&&ok;++j)for(int i=0;i<2;++i){
            if(!AHC017_FIXED_PROPOSALS&&SearchClock::now()+std::chrono::milliseconds(3)>=stop){
                ok=false;break;
            }
            auto& p=new_tree[2*j+i];
            // Whole components can include many simultaneous openings; this
            // exact first version doesn't guess the disturbance region.
            if(!sys.initialize(p,sites.source[j],d[i])){ok=false;break;}
            const I64 val=I64(sites.weight[j])*(p.sum-cache[d[i]*n+j].sum);
            assert(val>=cur[i][j]);
            floor+=val-cur[i][j];delta+=val;
            if(floor>=0){++comp17::log.abort;ok=false;break;}
        }
        if(!ok||delta>=0){
            for(int j=0;j<int(edits.size());++j)x[edits[j]]=old[j];
            return;
        }
        for(int k=0;k<int(edits.size());++k){
            const int e=edits[k];--load[old[k]];++load[x[e]];
            bundle17::Set sn;sn.add(e,old[k],x[e]);index.move(sn);
        }
        assert(load[a]<=r.k&&load[b]<=r.k&&load[a]>=0&&load[b]>=0);
        for(int i=0;i<2;++i){
            ++timestamp[d[i]];
            for(int j=0;j<n;++j)std::swap(cache[d[i]*n+j],new_tree[2*j+i]);
        }
        ++comp17::log.kept;comp17::log.large_kept+=edits.size()>=6;comp17::log.delta-=delta;
        ++stats.accepted;cost+=delta;best=x;
    };
    for(;AHC017_FIXED_PROPOSALS''')
put('''        if(!ok||abort||delta>0||(delta==0&&(rng.next()&3)!=0)){
            if(!ok)++stats.bad;undo_move(x,p);continue;
        }''','''        if(!ok||abort||delta>0||(delta==0&&(rng.next()&3)!=0)){
            if(!ok)++stats.bad;undo_move(x,p);
            if constexpr(AHC017_COMPONENT)if(AHC017_FIXED_PROPOSALS||SearchClock::now()+std::chrono::milliseconds(15)<stop)renew(p);
            continue;
        }''')
s=s[:lo]+t+s[hi:]
a='floor17::search(r,g,sources,start,cutoff,stats,ped,screen,eligibility)'
assert s.count(a)==1
s=s.replace(a,a[:-1]+',xy)')
a='''    std::uint64_t hash=1469598103934665603ULL;'''
assert s.count(a)==1
s=s.replace(a,'''    const auto& c=comp17::log;
    std::cerr<<"comp_checks="<<c.checks<<" comp_count="<<c.n_components<<" comp_max="<<c.biggest
             <<" comp_valid="<<c.valid<<" comp_price="<<c.priced<<" comp_keep="<<c.kept
             <<" comp_big_keep="<<c.large_kept<<" comp_gain="<<c.delta<<" comp_abort="<<c.abort<<' ';
'''+a)
(p/'engine-dual-component-swap.cpp').write_text(s)
