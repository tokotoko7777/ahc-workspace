#!/usr/bin/env python3
"""Replace very generous open-only relaxations with exact release prefixes and safe endpoint bounds."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-share.cpp').read_text()
a='namespace share17 {\nstatic constexpr I64 INF'
assert s.count(a)==1
s=s.replace(a,'''#ifndef AHC017_SHARE_PREFIX
#define AHC017_SHARE_PREFIX 0
#endif
#ifndef AHC017_SHARE_ENDPOINTS
#define AHC017_SHARE_ENDPOINTS 0
#endif
'''+a)
a='chosen_baseline=0,staged_kept=0,day_rebuild=0;'
assert s.count(a)==1
s=s.replace(a,'''chosen_baseline=0,staged_kept=0,day_rebuild=0,prefix_eval=0,endpoint_raised=0,endpoint_infinite=0;''')
a='''        const auto mask=trial.group[choice];
        auto z=evaluate(choice,mask);'''
b='''        auto mask=trial.group[choice];
        if constexpr(AHC017_SHARE_PREFIX){
            const unsigned relaxed=mask&unsigned(w.old[choice]);
            if(relaxed!=mask&&!t[choice][relaxed].known&&__builtin_popcount(relaxed^unsigned(w.old[choice]))){
                mask=relaxed;++profile.prefix_eval;
            }
        }
        auto z=evaluate(choice,mask);'''
assert s.count(a)==1
s=s.replace(a,b)
a='''    Table init()const{'''
b='''    // Starting from the relaxed graph with only selected original closures
    // still closed, close arrivals. Distances can only grow. Lower-bound the
    // increase of each distinct child whose chosen parent arc is now absent.
    template<class IntArray>
    void child_bounds(int j,unsigned relax,const IntArray& dist,const IntArray& par,
                      I64* remainder,int weight)const{
        const unsigned arrivals=w.full()&~unsigned(w.old[j]);
        for(unsigned sub=arrivals;sub;sub=(sub-1)&arrivals){
            const unsigned total=relax|sub;
            if(remainder[total]>=INF||!w.valid(j,total))continue;
            I64 additive=0;
            for(unsigned k=sub;k;k&=k-1){
                const int close=w.edge[__builtin_ctz(k)];
                const auto a=system.g.e[close];
                const int v=par[a.a]==close?a.a:par[a.b]==close?a.b:-1;
                if(v<0)continue;
                int best=INF_D;
                for(int q=system.g.off[v];q<system.g.off[v+1];++q){
                    const auto arc=system.g.adj[q];
                    if(system.days[arc.id]==w.date[j])continue;
                    bool removed=false;
                    for(unsigned b=sub;b;b&=b-1)removed|=arc.id==w.edge[__builtin_ctz(b)];
                    if(!removed)best=std::min(best,dist[arc.to]+arc.w);
                }
                assert(best>=dist[v]);
                if(best>=INF_D){additive=INF;break;}
                additive+=I64(weight)*(best-dist[v]);
            }
            if(additive>=INF)remainder[total]=INF;
            else remainder[total]+=additive;
        }
    }
    void deepen(Table& t,int j,unsigned mask,const I64* bound,I64 value)const{
        const unsigned arrivals=w.full()&~unsigned(w.old[j]);
        for(unsigned sub=arrivals;sub;sub=(sub-1)&arrivals){
            const unsigned k=mask|sub;
            if(!w.valid(j,k))continue;
            const auto floor=bound[k]>=INF?INF:bound[k]+value;
            if(t[j][k].known){assert(floor<=t[j][k].exact);continue;}
            if(floor>t[j][k].base){
                t[j][k].base=floor;
                if(live_stats){
                    ++profile.endpoint_raised;profile.endpoint_infinite+=floor>=INF;
                }
            }
        }
    }
    Table init()const{'''
assert s.count(a)==1
s=s.replace(a,b)
a='''            tab[w.old[j]]={0,0,true};
        }
        return result;
    }
    std::optional<I64> value(int j,unsigned mask,::Patch* output=nullptr){'''
b='''            tab[w.old[j]]={0,0,true};
            if constexpr(AHC017_SHARE_ENDPOINTS){
                if(AHC017_SHARE_ENDPOINTS>=2){
                    I64 extra[16]{};
                    for(int i=0;i<sites.count;++i){
                        const auto& tree=old[d*sites.count+i];
                        child_bounds(j,w.old[j],tree.dist,tree.parent,extra,sites.weight[i]);
                    }
                    deepen(result,j,w.old[j],extra,0);
                }
            }
        }
        return result;
    }
    std::optional<I64> value(int j,unsigned mask,::Patch* output=nullptr,Table* t=nullptr){'''
assert s.count(a)==1
s=s.replace(a,b)
a='''        ::Patch scratch;
        I64 gain=0;'''
b='''        ::Patch scratch;
        I64 gain=0,endpoint[16]{};
        const bool do_bound=AHC017_SHARE_ENDPOINTS&&t&&nc==0&&(w.full()&~unsigned(w.old[j]));'''
assert s.count(a)==1
s=s.replace(a,b)
a='''            gain+=I64(sites.weight[i])*(z.sum-sr.sum);
        }
        return gain;'''
b='''            gain+=I64(sites.weight[i])*(z.sum-sr.sum);
            if constexpr(AHC017_SHARE_ENDPOINTS)if(do_bound){
                child_bounds(j,mask,z.changed?z.dist:sr.dist,z.changed?z.parent:sr.parent,endpoint,sites.weight[i]);
            }
        }
        if constexpr(AHC017_SHARE_ENDPOINTS)if(do_bound)deepen(*t,j,mask,endpoint,gain);
        return gain;'''
assert s.count(a)==1
s=s.replace(a,b)
a='''                return local.value(d,mask);
            });'''
assert s.count(a)==1
s=s.replace(a,'''                return local.value(d,mask,nullptr,&t);
            });''')
a='''<<" share_raised="<<sh.lower_improved<<" share_gain="<<sh.gain<<' ';'''
assert s.count(a)==1
s=s.replace(a,'''<<" share_raised="<<sh.lower_improved<<" share_gain="<<sh.gain
             <<" share_prefix="<<sh.prefix_eval<<" share_endpoint="<<sh.endpoint_raised
             <<" share_endpoint_bad="<<sh.endpoint_infinite<<' ';''')
a='    ~WindowTransaction(){for(int k=0;k<w.n;++k)x[w.edge[k]]=actual[k];}'
assert s.count(a)==1
s=s.replace(a,'''    void restore()const{for(int k=0;k<w.n;++k)x[w.edge[k]]=actual[k];}
    ~WindowTransaction(){restore();}''')
a='    Table init()const{\\n        Table result;'
# Use actual newline in the generated C++ anchor.
a='    Table init()const{\n        Table result;'
assert s.count(a)==1
s=s.replace(a,'''    Table init()const{
        if constexpr(AHC017_SHARE_ENDPOINTS>=2)tx.restore();
        Table result;''')
(p/'engine-share-bounds.cpp').write_text(s)
