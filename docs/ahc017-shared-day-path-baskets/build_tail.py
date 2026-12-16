#!/usr/bin/env python3
"""Structured construction parent: only the still-unassigned tail, same-day masks allowed."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-share-bounds.cpp').read_text()
a='bool use_monotone,Evaluate evaluate){'
assert s.count(a)==1
s=s.replace(a,'bool use_monotone,Evaluate evaluate,I64 threshold=0){')
a='if(trial.value>=0){++profile.provable;return trial;}'
assert s.count(a)==1
s=s.replace(a,'if(trial.value>=threshold){++profile.provable;return trial;}')
a='    assert(false);return -1;'
assert s.count(a)==1
s=s.replace(a,'    return -1; // construction window: this edge has not been assigned yet')
a='namespace monotone17 {'
assert s.count(a)==1
s=s.replace(a,(p/'warm_tail.inc').read_text()+'\n'+a)
a='''    std::vector<int> order_pos(r.m);
    if constexpr(AHC017_MONO_BATCH)for(int i=0;i<r.m;++i)order_pos[order[i]]=i;'''
b='''    std::vector<int> order_pos(r.m);
    if constexpr(AHC017_MONO_BATCH||AHC017_WARM_TAIL)
        for(int i=0;i<r.m;++i)order_pos[order[i]]=i;
    std::vector<::Patch> tail_patch(AHC017_WARM_TAIL?4*nr:0);
    Sites warm_sites{};
    if constexpr(AHC017_WARM_TAIL){
        warm_sites.count=nr;
        for(int i=0;i<nr;++i){warm_sites.source[i]=root[i];warm_sites.weight[i]=weight[i];}
    }
    auto tail=[&](int pos,int size)->bool{
        ++warmtail17::prof.trials;
        share17::Window w;
        w.n=size;
        std::array<int,4> member{};
        member[0]=pos;w.edge[0]=order[pos];
        for(int i=1;i<size;++i){
            int pick=r.m;
            for(int k=0;k<i;++k){
                const auto first=g.e[w.edge[k]];
                for(int v:{first.a,first.b})for(int a=g.off[v];a<g.off[v+1];++a){
                    const auto e=g.adj[a].id;
                    const int j=order_pos[e];
                    if(j>pos&&j<std::min(r.m,pos+18)&&
                       std::find(member.begin(),member.begin()+i,j)==member.begin()+i)
                        pick=std::min(pick,j);
                }
            }
            if(pick==r.m){
                ++warmtail17::prof.nonadj;
                for(int j=pos+1;j<r.m&&pick==r.m;++j)
                    if(std::find(member.begin(),member.begin()+i,j)==member.begin()+i)pick=j;
            }
            if(pick==r.m)return false;
            member[i]=pick;w.edge[i]=order[pick];
        }
        std::array<I64,32> approach{};
        std::array<int,32> first{};
        std::array<int,32> candidates{};
        int count_all=0;
        auto add=[&](int d){
            if(std::find(w.date.begin(),w.date.begin()+w.q,d)==w.date.begin()+w.q&&w.q<4)w.date[w.q++]=d;
        };
        for(int i=0;i<size;++i){
            const int e=w.edge[i];const int count=choose(e);if(!count)return false;
            add(day_order[0]);
            for(int k=0;k<count;++k){
                const int d=day_order[k];
                first[d]+=(k<2);
                approach[d]+=k;
            }
            count_all=0;
            for(int k=0;k<count;++k)candidates[count_all++]=day_order[k];
        }
        std::sort(candidates.begin(),candidates.begin()+count_all,[&](int a,int b){
            return std::tuple(-first[a],approach[a],-std::min(size,soft-loads[a]),a)
                <std::tuple(-first[b],approach[b],-std::min(size,soft-loads[b]),b);
        });
        for(int j=0;j<count_all&&w.q<4;++j)add(candidates[j]);
        int rooms=0;
        for(int d=0;d<w.q;++d){
            w.allowed[d]=w.full();
            w.room[d]=AHC017_WARM_TAIL==2?1:soft-loads[w.date[d]];
            rooms+=w.room[d];
        }
        if(rooms<size){++warmtail17::prof.fail;return false;}
        share17::Plan plan;
        {
            share17::WindowTransaction tx(w,colors);
            share17::LocalCost exact{work,warm_sites,w,table,tx,updates,until-std::chrono::milliseconds(90),true,false};
            auto costs=exact.init();
            plan=share17::refine(w,costs,size,AHC017_WARM_TAIL_BUDGET,true,[&](int d,unsigned mask){
                ++warmtail17::prof.exact_day;
                return exact.value(d,mask,nullptr,&costs);
            },share17::INF);
            if(plan.value>=share17::INF){++warmtail17::prof.fail;return false;}
            I64 validate=0;
            for(int d=0;d<w.q;++d)if(plan.group[d]){
                const auto result=exact.value(d,plan.group[d],tail_patch.data()+nr*d);
                if(!result){++warmtail17::prof.expired;return false;}
                assert(*result<share17::INF);
                validate+=*result;
            }
            assert(validate==plan.value);
        }
        for(int d=0;d<w.q;++d)if(plan.group[d]){
            const int day=w.date[d];
            for(unsigned b=plan.group[d];b;b&=b-1)colors[w.edge[__builtin_ctz(b)]]=day;
            loads[day]+=__builtin_popcount(plan.group[d]);
            assert(loads[day]<=soft);
            warmtail17::prof.collocated+=__builtin_popcount(plan.group[d])>1;
            for(int i=0;i<nr;++i)work.commit(table[day*nr+i],tail_patch[d*nr+i]);
        }
        for(int i=0;i<size;++i){
            const int where=order_pos[w.edge[i]];
            assert(where>=pos+i);
            std::swap(order[pos+i],order[where]);
            order_pos[order[pos+i]]=pos+i;order_pos[order[where]]=where;
        }
        stat.placed+=size;warmtail17::prof.placed+=size;warmtail17::prof.cost+=plan.value;
        return true;
    };'''
assert s.count(a)==1
s=s.replace(a,b)
a='''        const int e=order[pos++];
        const int count=choose(e);'''
assert s.count(a)==1
s=s.replace(a,'''        if constexpr(AHC017_WARM_TAIL)if(pos*100>=r.m*AHC017_WARM_TAIL_PERCENT&&pos+2<r.m&&
            SearchClock::now()+std::chrono::milliseconds(155)<until){
            if(tail(pos,3)){pos+=3;continue;}
        }
        const int e=order[pos++];
        const int count=choose(e);''')
a='    const auto& sh=share17::profile;'
assert s.count(a)==1
s=s.replace(a,'''    const auto& wt=warmtail17::prof;
    std::cerr<<"warmtail_trials="<<wt.trials<<" warmtail_edges="<<wt.placed<<" warmtail_failed="<<wt.fail
             <<" warmtail_joined="<<wt.collocated<<" warmtail_separate="<<wt.nonadj
             <<" warmtail_expired="<<wt.expired<<" warmtail_costs="<<wt.exact_day<<" warmtail_delta="<<wt.cost<<' ';
'''+a)
(p/'engine-warm-tail.cpp').write_text(s)
