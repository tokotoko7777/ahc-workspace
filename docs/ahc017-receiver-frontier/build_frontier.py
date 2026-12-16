#!/usr/bin/env python3
"""Embed the exact receiver frontier and preserve the original live plan."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-receiver-compare-shadow.cpp').read_text()
def put(a,b):
 global s
 assert s.count(a)==1,(s.count(a),a)
 s=s.replace(a,b)
insert=(p/'day_partition_frontier.hpp').read_text().replace('#pragma once\n','')+'\n'+(p/'frontier_probe.inc').read_text()
put('void compare_receivers(I64 wide,I64 current);' if 'void compare_receivers(I64 wide,I64 current);' in s else
    'I64 measure_receivers(const PathGuide& p,',
    insert+'\nI64 measure_receivers(const PathGuide& p,')
put('''    auto score=[&](int d,int mask,bool release,I64 cutoff){''','''    auto score=[&](int d,int mask,bool release,I64 cutoff,unsigned must=(1u<<20)-1,
                    const I64* root_floor=nullptr,int* counts=nullptr){''')
put('''        ++stat.subsets;
        for(int i=0;i<s.count;++i){
            const auto& tree=t[d*s.count+i];
            ++stat.roots;
            bundle17::update(sys,tree,d,release?e:nullptr,release?len:0,release?nullptr:e,release?0:len,z,silent);
            if(!z.connected){value=recvupper17::bad;break;}
            value+=I64(s.weight[i])*(z.sum-tree.sum);
            if(!release&&value>=cutoff){value=recvupper17::bad;break;}
        }''','''        ++stat.subsets;
        I64 remain=0;
        if(root_floor)for(unsigned bits=must;bits;bits&=bits-1)remain+=root_floor[__builtin_ctz(bits)];
        for(unsigned bits=must&((1u<<s.count)-1);bits;bits&=bits-1){
            const int i=__builtin_ctz(bits);
            const auto& tree=t[d*s.count+i];
            ++stat.roots;if(counts)++*counts;
            if(!release&&len==1)sparse17::ledger(sys,tree,d,-1,e[0],z,silent);
            else bundle17::update(sys,tree,d,release?e:nullptr,release?len:0,release?nullptr:e,release?0:len,z,silent);
            if(!z.connected){value=recvupper17::bad;break;}
            const I64 partial=I64(s.weight[i])*(z.sum-tree.sum);
            value+=partial;
            if(root_floor){assert(partial>=root_floor[i]);remain-=root_floor[i];}
            if(!release&&value+remain>=cutoff){value=recvupper17::bad;break;}
        }''')
put('''    for(int d=0;d<r.d;++d)if(d!=src&&load[d]<r.k){
        for(int mask=1;mask<=menu;++mask)
            full[num][mask]=__builtin_popcount(unsigned(mask))<=r.k-load[d]?score(d,mask,false,source):recvupper17::bad;
        if(d==p.release_local[0])std::copy_n(full[num],8,local[0]);
        if(d==p.release_local[1])std::copy_n(full[num],8,local[1]);
        ++num;
    }
    const I64 wide=recvupper17::min_assign(full,num,menu);''','''    for(int d=0;d<r.d;++d)if(d!=src&&load[d]<r.k){
        if constexpr(AHC017_FRONTIER>0&&AHC017_FRONTIER<4)
            if(d!=p.release_local[0]&&d!=p.release_local[1])continue;
        for(int mask=1;mask<=menu;++mask)
            full[num][mask]=__builtin_popcount(unsigned(mask))<=r.k-load[d]?score(d,mask,false,source):recvupper17::bad;
        if(d==p.release_local[0])std::copy_n(full[num],8,local[0]);
        if(d==p.release_local[1])std::copy_n(full[num],8,local[1]);
        ++num;
    }
    I64 wide=recvupper17::bad;
    if constexpr(AHC017_FRONTIER==0||AHC017_FRONTIER>=4)
        wide=std::min(source,recvupper17::min_assign(full,num,menu));
    if constexpr(AHC017_FRONTIER){
        const auto fast=frontieraudit17::compute(r,s,sys.g,t,x,load,p.release_edges.data(),n,src,
          source,[&](int day,int mask,unsigned changed,const I64* floors,I64 cutoff,int* count){
            const int prev=stat.roots;
            const auto y=score(day,mask,false,cutoff,changed,floors,count);
            frontieraudit17::prof.zero_roots+=s.count-__builtin_popcount(changed);
            frontieraudit17::prof.root_order_skips+=__builtin_popcount(changed)-(stat.roots-prev);
            return y;
          },AHC017_FRONTIER>=4?AHC017_FRONTIER-3:AHC017_FRONTIER);
        if constexpr(AHC017_FRONTIER>=4){
            assert(fast.cost==wide);
            ++frontieraudit17::prof.oracle_checks;
        }
        wide=fast.cost;
    }''')
put('''    const I64 narrow=recvupper17::min_assign(local,2,menu);''','''    const I64 narrow=std::min(source,recvupper17::min_assign(local,2,menu));''')
put('''    const auto& re=recvaudit17::stat;''','''    const auto& fa=share17::frontieraudit17::prof;
    std::cerr<<"frontier_calls="<<fa.calls<<" frontier_rows="<<fa.rows
             <<" frontier_exact="<<fa.exact<<" frontier_roots="<<fa.roots
             <<" frontier_root_zero="<<fa.zero_roots<<" frontier_row_zero="<<fa.zero
             <<" frontier_loops="<<fa.loops<<" frontier_blocked="<<fa.blocked
             <<" frontier_oracle_checks="<<fa.oracle_checks
             <<" frontier_days="<<fa.affected_days<<" frontier_early_roots="<<fa.root_order_skips
             <<" frontier_lb_terms="<<fa.leaf_bounds<<' ';
    const auto& re=recvaudit17::stat;''')
(p/'engine-frontier-shadow.cpp').write_text(s)
