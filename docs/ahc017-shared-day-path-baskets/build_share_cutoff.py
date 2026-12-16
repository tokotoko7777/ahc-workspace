#!/usr/bin/env python3
"""Use a conditional global DP lower bound to stop exact roots that cannot improve."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-share-bounds.cpp').read_text()
a='namespace share17 {\nstatic constexpr I64 INF'
assert s.count(a)==1
s=s.replace(a,'''#ifndef AHC017_SHARE_CUTOFF
#define AHC017_SHARE_CUTOFF 1
#endif
'''+a)
a="endpoint_infinite=0;"
assert s.count(a)==1
s=s.replace(a,'endpoint_infinite=0,row_prunes=0,row_roots_saved=0;')
a='''}
}

namespace share17 {
int old_label'''
b='''}
struct RowEvaluation{I64 value;bool exact;};
I64 row_lower(const Table& t,int day,unsigned mask){
    const auto& val=t[day][mask];if(val.known)return val.exact;
    auto lower=val.base;
    for(unsigned sub=mask;;sub=(sub-1)&mask){
        const auto& old=t[day][sub];
        if(old.known)lower=std::max(lower,old.exact);
        if(!sub)break;
    }
    return lower;
}
template<class Evaluate>
Plan cutoff_refine(const Window& w,Table& t,int move_cap,int budget,Evaluate evaluate){
    for(int d=0;d<w.q;++d)for(unsigned k=0;k<=w.full();++k)if(!w.valid(d,k))t[d][k]={INF,INF,true};
    for(int step=0;;++step){
        ++profile.rounds;
        const auto trial=best_fill(w,t,move_cap,true,true);
        if(trial.value>=0){++profile.provable;return trial;}
        int choice=-1;
        std::tuple<int,int,I64> priority{};
        for(int j=0;j<w.q;++j){
            const auto k=trial.group[j];const auto& cell=t[j][k];
            if(cell.known)continue;
            const auto p=std::tuple(__builtin_popcount(k&~unsigned(w.old[j])),
                __builtin_popcount(k^unsigned(w.old[j])),-cell.base);
            if(choice<0||p>priority){choice=j;priority=p;}
        }
        if(choice<0){++profile.provable;return trial;}
        if(step>=budget){++profile.cap;return best_fill(w,t,move_cap,false,true);}
        auto mask=trial.group[choice];
        // Given this row, the other parts of the optimistic optimum are
        // also optimal over their remaining edges. This exact relaxation
        // remains a lower bound of any complete plan using this row mask.
        I64 stop_row=row_lower(t,choice,mask)-trial.value;
        if constexpr(AHC017_SHARE_PREFIX){
            const unsigned relaxed=mask&unsigned(w.old[choice]);
            if(relaxed!=mask&&!t[choice][relaxed].known&&__builtin_popcount(relaxed^unsigned(w.old[choice]))){
                mask=relaxed;stop_row=INF;++profile.prefix_eval;
            }
        }
        auto z=evaluate(choice,mask,stop_row);
        if(!z){++profile.expired;return {};}
        auto& cell=t[choice][mask];
        if(z->exact){
            assert(z->value>=cell.base);
            ++profile.lower_improved;
            cell.exact=z->value;cell.known=true;
        }else {
            // An unfinished row contributes only a safe bound, never an
            // accepted plan cost. The optimistic negative value strictly
            // rises past 0 for every plan containing this particular row.
            assert(z->value>=stop_row&&z->value>cell.base);
            cell.base=z->value;
        }
    }
}
}
namespace share17 {
int old_label'''
assert s.count(a)==1
s=s.replace(a,b)
a='''    std::optional<I64> value(int j,unsigned mask,::Patch* output=nullptr,Table* t=nullptr){
        assert(w.valid(j,mask));'''
b='''    std::optional<I64> value(int j,unsigned mask,::Patch* output=nullptr,Table* t=nullptr,
                             I64 cutoff=INF,bool* completed=nullptr){
        assert(w.valid(j,mask));
        if(completed)*completed=true;'''
assert s.count(a)==1
s=s.replace(a,b)
a='''        const bool do_bound=AHC017_SHARE_ENDPOINTS&&t&&nc==0&&(w.full()&~unsigned(w.old[j]));
        if(live_stats)++profile.actual_day_costs;'''
b='''        const bool do_bound=AHC017_SHARE_ENDPOINTS&&t&&nc==0&&(w.full()&~unsigned(w.old[j]));
        I64 root_floor[20]{},total_floor=0;
        if constexpr(AHC017_SHARE_CUTOFF)if(cutoff<INF){
            for(int i=0;i<sites.count;++i){
                const auto& tree=old[d*sites.count+i];
                for(int k=0;k<no;++k){
                    const auto e=system.g.e[opens[k]];
                    root_floor[i]-=I64(system.g.n)*sites.weight[i]*
                      std::max(0,std::abs(tree.dist[e.a]-tree.dist[e.b])-e.w);
                }
                total_floor+=root_floor[i];
            }
        }
        if(live_stats)++profile.actual_day_costs;'''
assert s.count(a)==1
s=s.replace(a,b)
a='''            gain+=I64(sites.weight[i])*(z.sum-sr.sum);
            if constexpr(AHC017_SHARE_ENDPOINTS)if(do_bound){'''
b='''            const I64 diff=I64(sites.weight[i])*(z.sum-sr.sum);
            gain+=diff;
            if constexpr(AHC017_SHARE_CUTOFF)if(cutoff<INF){
                assert(diff>=root_floor[i]);total_floor+=diff-root_floor[i];
                if(i+1<sites.count&&total_floor>=cutoff){
                    assert(completed&&!output);*completed=false;
                    if(live_stats){++profile.row_prunes;profile.row_roots_saved+=sites.count-i-1;}
                    return total_floor;
                }
            }
            if constexpr(AHC017_SHARE_ENDPOINTS)if(do_bound){'''
assert s.count(a)==1
s=s.replace(a,b)
a='''            plan=refine(w,t,AHC017_SHARE_MOVE,AHC017_SHARE_BUDGET,AHC017_SHARE_LAZY!=0,[&](int d,unsigned mask){
                return local.value(d,mask,nullptr,&t);
            });'''
b='''            if constexpr(AHC017_SHARE_CUTOFF)plan=cutoff_refine(w,t,AHC017_SHARE_MOVE,AHC017_SHARE_BUDGET,
                [&](int d,unsigned mask,I64 cutoff)->std::optional<RowEvaluation>{
                    bool exact=false;
                    const auto v=local.value(d,mask,nullptr,&t,cutoff,&exact);
                    if(!v)return std::nullopt;
                    return RowEvaluation{*v,exact};
                });
            else plan=refine(w,t,AHC017_SHARE_MOVE,AHC017_SHARE_BUDGET,AHC017_SHARE_LAZY!=0,[&](int d,unsigned mask){
                return local.value(d,mask,nullptr,&t);
            });'''
assert s.count(a)==1
s=s.replace(a,b)
a='''<<" share_endpoint_bad="<<sh.endpoint_infinite<<' ';'''
b='''<<" share_endpoint_bad="<<sh.endpoint_infinite<<" share_row_prune="<<sh.row_prunes
             <<" share_root_saved="<<sh.row_roots_saved<<' ';'''
assert s.count(a)==1
s=s.replace(a,b)
(p/'engine-share-cutoff.cpp').write_text(s)
