from pathlib import Path
import sys
h=Path(__file__).resolve().parent
s=Path(sys.argv[1]).read_text()
def sub(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b)
sub('namespace envelope17 {\n','#include <bitset>\nnamespace envelope17 {\n')
sub('int a,int b,const sparse17::Patch& pa,const sparse17::Patch& pb,int mode=1){','''int a,int b,const sparse17::Patch& pa,const sparse17::Patch& pb,int mode=1,
                  const std::bitset<MAXV>* roots=nullptr){''')
sub('        ++stats.queries;\n        if(!pa.ok||!pb.ok)', '''        ++stats.queries;
        const auto use=[&](int v){return !roots||t.source<v||!roots->test(v);};
        const auto single_sum=[&](const sparse17::Patch& p)->I64{
            if(!roots)return p.sum;
            I64 d=t.sum;
            for(int i=0;i<p.count;i++){
                int v=p.changed_ids[i];
                if(use(v))d+=2LL*(p.value[v]-t.dist[v]);
            }
            return d;
        };
        if(!pa.ok||!pb.ok)''')
sub('return {pb.sum,true,true};','return {single_sum(pb),true,true};')
sub('return {pa.sum,true,true};','return {single_sum(pa),true,true};')
sub('            if(plan.exact){++stats.certified;return {plan.lower_sum,true,true};}', '''            if(plan.exact){
                ++stats.certified;
                if(!roots)return {plan.lower_sum,true,true};
                I64 sum=t.sum;
                for(int i=0;i<cert.na;i++){
                    const int v=cert.affected[i];
                    if(use(v))sum+=2LL*(cert.h[v]-t.dist[v]);
                }
                return {sum,true,true};
            }''')
sub('        return {dense.sum,dense.connected,false};','''        if(!roots||!dense.connected)return {dense.sum,dense.connected,false};
        I64 sum=t.sum;
        if(dense.changed)for(int v=0;v<g.n;v++)if(use(v))sum+=2LL*(dense.dist[v]-t.dist[v]);
        return {sum,true,false};''')
inc=(h/'shortest_pair_cover.hpp').read_text().replace('#pragma once\n','')+(h/'cover.inc').read_text()+((h/'covered_driver.inc').read_text() if (h/'covered_driver.inc').exists() else '')
mark='\n#ifndef AHC017_NO_MAIN\nint main'
sub(mark,'\n'+inc+mark)
sub('    repair17::print();\n','    repair17::print();\n    cover17::print();\n')
if (h/'covered_driver.inc').exists():
    mark='            res=triangle17::improve(g,r,xy,std::move(res),end-std::chrono::milliseconds(12),repair17::arm);'
    sub(mark,mark+'\n        else if(repair17::arm>=11 && repair17::arm<=15)\n            res=covered_driver17::solve(g,r,xy,res,end-std::chrono::milliseconds(12),repair17::arm);')
Path(sys.argv[2]).write_text(s)
