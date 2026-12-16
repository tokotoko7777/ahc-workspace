#!/usr/bin/env python3
"""Exact distinct-day assignment across a handful of closed edges before construction commits."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-monotone.cpp').read_text()
a='namespace monotone17 {'
assert s.count(a)==1
s=s.replace(a,(p/'monotone_batch.inc').read_text()+'\n'+a)
s=s.replace('constexpr int nr=8;', 'constexpr int nr=AHC017_MONO_ROOTS;')
a='''    std::array<::Patch,nr> test{},best{};
    UpdateStats updates;'''
b='''    std::array<std::array<::Patch,nr>,2> patches{};
    auto* test=&patches[0];auto* best=&patches[1];
    struct Trial {I64 sum;int day;std::array<::Patch,nr> patches;};
    constexpr int nb=3,mx=4;
    // Allocate separate slots for each (edge, day). Orders never move patches.
    std::unique_ptr<Trial[]> trial(AHC017_MONO_BATCH?new Trial[nb*mx]:nullptr);
    UpdateStats updates;'''
assert s.count(a)==1
s=s.replace(a,b)
a='''    for(int e:order){
        if(SearchClock::now()>=until)return {};
        const int soft=AHC017_MONOTONE>=3?cap:r.k;
        int bestday=-1;I64 bestloss=std::numeric_limits<I64>::max();
        int count=0;
        for(int d=0;d<r.d;++d)if(loads[d]<soft){
            risk[d]=damage(e,d,false);
            day_order[count++]=d;
        }
        std::sort(day_order.begin(),day_order.begin()+count,[&](int a,int b){
            // Exact loss arbitrates near alternatives. Load breaks ties
            // and ensures initially interchangeable empty days get used.
            return std::tuple(risk[a],loads[a],a)<std::tuple(risk[b],loads[b],b);
        });
        for(int q=0;q<count;++q){
            if(q>=2&&bestday>=0)break;'''
b='''    const int soft=AHC017_MONOTONE>=3?cap:r.k;
    auto choose=[&](int e) {
        int count=0;
        for(int d=0;d<r.d;++d)if(loads[d]<soft){
            risk[d]=damage(e,d,false);
            day_order[count++]=d;
        }
        std::sort(day_order.begin(),day_order.begin()+count,[&](int a,int b){
            return std::tuple(risk[a],loads[a],a)<std::tuple(risk[b],loads[b],b);
        });
        return count;
    };
    std::vector<int> order_pos(r.m);
    if constexpr(AHC017_MONO_BATCH)for(int i=0;i<r.m;++i)order_pos[order[i]]=i;
    auto group=[&](int begin,int num){
        int nopt[nb]{}, selected[nb]{}, result[nb]{};
        ++monobatch17::stats.groups;
        for(int i=0;i<num;++i){
            const int e=order[begin+i];
            const int count=choose(e);
            for(int q=0;q<count&&nopt[i]<mx&&q<mx+2;++q){
                if(SearchClock::now()>=until){colors[e]=-1;return false;}
                const int d=day_order[q];colors[e]=d;
                auto& prop=trial[i*mx+nopt[i]];prop.day=d;prop.sum=0;
                ++monobatch17::stats.exact;
                bool ok=true;
                for(int k=0;k<nr;++k){
                    auto& tr=table[d*nr+k];
                    sparse17::ledger(work,tr,d,-1,e,prop.patches[k],updates);
                    if(!prop.patches[k].connected){ok=false;break;}
                    prop.sum+=I64(weight[k])*(prop.patches[k].sum-tr.sum);
                }
                if(ok)++nopt[i];
            }
            colors[e]=-1;
            if(!nopt[i])return false;
        }
        I64 best=std::numeric_limits<I64>::max();
        auto match=[&](auto self,int i,unsigned used,I64 sofar)->void{
            if(i==num){
                if(sofar<best){best=sofar;std::copy_n(selected,num,result);}
                return;
            }
            for(int q=0;q<nopt[i];++q){
                const auto& t=trial[i*mx+q];
                unsigned b=1u<<t.day;
                if(used&b||sofar+t.sum>=best)continue;
                selected[i]=q;self(self,i+1,used|b,sofar+t.sum);
            }
        };
        match(match,0,0,0LL);
        if(best==std::numeric_limits<I64>::max())return false;
        for(int i=0;i<num;++i){
            const int e=order[begin+i];
            auto& p=trial[i*mx+result[i]];
            colors[e]=p.day;++loads[p.day];++stat.placed;
            for(int k=0;k<nr;++k)work.commit(table[p.day*nr+k],p.patches[k]);
        }
        monobatch17::stats.placed+=num;
        return true;
    };
    int limit=0;
    for(int pos=0;pos<r.m;){
        if(SearchClock::now()>=until)return {};
        if constexpr(AHC017_MONO_BATCH)if(pos>=limit&&pos+1<r.m){
            int size=std::min(nb,r.m-pos);
            if constexpr(AHC017_MONO_BATCH>=2){
                size=1;
                auto init=g.e[order[pos]];
                for(int endpoint:{init.a,init.b}){
                    int choice=r.m;
                    for(int z=g.off[endpoint];z<g.off[endpoint+1];++z){
                        int j=order_pos[g.adj[z].id];
                        if(j>pos)choice=std::min(choice,j);
                    }
                    if(choice<r.m&&choice>=pos+size){
                        std::swap(order[choice],order[pos+size]);
                        order_pos[order[choice]]=choice;order_pos[order[pos+size]]=pos+size;
                        ++size;++monobatch17::stats.related;
                    }
                }
            }
            limit=pos+size;
            if(size>1){
                if(group(pos,size)){pos+=size;continue;}
                ++monobatch17::stats.unmatched;
            }
        }
        const int e=order[pos++];
        const int count=choose(e);
        int bestday=-1;I64 bestloss=std::numeric_limits<I64>::max();
        for(int q=0;q<count;++q){
            if(q>=AHC017_MONO_VISITS&&bestday>=0)break;'''
assert s.count(a)==1
s=s.replace(a,b)
s=s.replace('sparse17::ledger(work,t,d,-1,e,test[i],updates);','sparse17::ledger(work,t,d,-1,e,(*test)[i],updates);')
s=s.replace('if(!test[i].connected)','if(!(*test)[i].connected)')
s=s.replace('*(test[i].sum-t.sum)','*((*test)[i].sum-t.sum)')
s=s.replace('test.swap(best);','std::swap(test,best);')
s=s.replace('table[bestday*nr+i],best[i]','table[bestday*nr+i],(*best)[i]')
a='    const auto& mc=monotone17::stat;'
assert s.count(a)==1
s=s.replace(a,'''    const auto& mb=monobatch17::stats;
    std::cerr<<"group_trials="<<mb.groups<<" group_edges="<<mb.placed<<" group_failed="<<mb.unmatched
             <<" group_eval="<<mb.exact<<" group_adjacent="<<mb.related<<' ';
'''+a)
(p/'engine-monotone-batch.cpp').write_text(s)
