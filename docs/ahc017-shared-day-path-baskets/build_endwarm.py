#!/usr/bin/env python3
"""Pareto tie-breaking in monotone construction; exact local endpoint distance, unchanged rooted main acceptor."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-share-witness.cpp').read_text()
a='namespace monotone17 {'
assert s.count(a)==1
s=s.replace(a,(p/'warm_endpoint.inc').read_text()+'\n'+a)
a='''    Distances work(g,colors);
    std::vector<Tree> table(r.d*nr);'''
assert s.count(a)==1
s=s.replace(a,'''    Distances work(g,colors);
    endwarm17::Query query(g,colors);
    std::vector<Tree> table(r.d*nr);''')
a='''        int bestday=-1;I64 bestloss=std::numeric_limits<I64>::max();
        for(int q=0;q<count;++q){'''
assert s.count(a)==1
s=s.replace(a,'''        int bestday=-1,best_alt=-1;
        I64 bestloss=std::numeric_limits<I64>::max();
        for(int q=0;q<count;++q){''')
a='''            if(valid&&(bestday<0||std::pair(delta,loads[d])<std::pair(bestloss,loads[bestday]))){
                bestloss=delta;bestday=d;std::swap(test,best);
                if(bestloss==0)break;
            }'''
b='''            if(!valid)continue;
            bool take=bestday<0||std::pair(delta,loads[d])<std::pair(bestloss,loads[bestday]);
            int v=-1;
            if constexpr(AHC017_WARM_ENDPOINT)if(bestday>=0&&delta==bestloss){
                ++endwarm17::met.ties;
                if(AHC017_WARM_ENDPOINT==1){
                    if(best_alt<0){colors[e]=bestday;best_alt=query.edge_increase(e,bestday,INF_D/2);}
                    colors[e]=d;
                    v=query.edge_increase(e,d,best_alt);
                    const bool smaller=std::pair(v,loads[d])<std::pair(best_alt,loads[bestday]);
                    endwarm17::met.new_ties+=take!=smaller;
                    take=smaller;
                }else {
                    // Equal visit budget with the old load tie-breaking:
                    // this distinguishes endpoint evidence from simply
                    // choosing among more equally cheap receivers.
                    endwarm17::met.useful+=take;
                }
            }
            if(take){
                bestloss=delta;bestday=d;best_alt=v;std::swap(test,best);
                if(bestloss==0){
                    ++endwarm17::met.zero;
                    if(!AHC017_WARM_ENDPOINT)break;
                }
            }'''
assert s.count(a)==1
s=s.replace(a,b)
a='    const auto& sh=share17::profile;'
assert s.count(a)==1
s=s.replace(a,'''    const auto& ew=endwarm17::met;
    std::cerr<<"endpoint_q="<<ew.queries<<" endpoint_pop="<<ew.pops<<" endpoint_tail="<<ew.cutoff
             <<" endpoint_ties="<<ew.ties<<" endpoint_changes="<<ew.new_ties
             <<" endpoint_load="<<ew.useful<<" endpoint_zero="<<ew.zero<<' ';
'''+a)
(p/'engine-endwarm.cpp').write_text(s)
