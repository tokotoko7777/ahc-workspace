#!/usr/bin/env python3
"""Splice the experiment into the unchanged 14eq ledger, no alternate solver."""
import hashlib,sys
from pathlib import Path
h=Path(__file__).resolve().parent
source=h/'protected.cpp'
assert hashlib.sha256(source.read_bytes()).hexdigest()=='1f432a4ea38f93610c7210821cf3c3fb48b8e8b4213122a73db5bde7d86541d6'
s=source.read_text()
left=s.index('static void ledger(Distances& sys,')
right=s.index('\nstruct Profile {int guided',left)
stock=s[left:right].replace('static void ledger(', 'static void ledger_reference(',1)
x=stock.replace('static void ledger_reference(', 'static void ledger_shift(',1)
def fix(a,b):
    global x
    assert x.count(a)==1,a
    x=x.replace(a,b)
fix('    ++s.calls;p.changed=false;p.connected=true;p.sum=old.sum;','''    ++shift17::stat.calls;
    ++s.calls;p.changed=false;p.connected=true;p.sum=old.sum;''')
fix('        s.invalid+=hi-lo;unvisited=hi-lo;', '''        s.invalid+=hi-lo;unvisited=hi-lo;
        const bool certify=open<0&&close>=0;
        ahc::uniform_subtree_shift<int> reduction;
        int seeds[MAXV], nseed=0;
        if(certify){
            ++shift17::stat.eligible;shift17::stat.subtree+=hi-lo;
            shift17::stat.boundary_vertices+=hi-lo;
        }''')
fix('''            for(int j=g.off[u];j<g.off[u+1];++j){
                const auto a=g.adj[j];const int k=old.tin[a.to];''',
    '''            for(int j=g.off[u];j<g.off[u+1];++j){
                const auto a=g.adj[j];const int k=old.tin[a.to];''')
fix('''        for(int i=lo;i<hi;++i){
            int u=old.order[i];int best=INF_D,e=-1;''', '''        for(int i=lo;i<hi;++i){
            int u=old.order[i];int best=INF_D,e=-1;
            if(certify)shift17::stat.boundary_arcs+=g.off[u+1]-g.off[u];''')
fix('''            if(e>=0)decrease(u,best,e);
        }''','''            if(e>=0) {
                if(certify){
                    reduction.offer(old.dist[u],best,i==lo);
                    seeds[nseed++]=u;
                    --unvisited;total+=best-INF_D;
                    p.dist[u]=best;p.parent[u]=e;
                }else decrease(u,best,e);
            }
        }
        if(certify){
            shift17::stat.entries+=nseed;
            if(reduction.exact()){
                const int add=reduction.delta();
                ++shift17::stat.hit;shift17::stat.zero+=add==0;
                shift17::stat.hit_size+=hi-lo;
                shift17::stat.heap_push_avoided+=nseed;
                for(int i=lo;i<hi;++i){
                    const int v=old.order[i],distance=old.dist[v]+add;
                    assert(distance<INF_D);
                    if(p.dist[v]!=distance){
                        // The reference keeps a tight boundary parent from
                        // initialization if present. Otherwise heap order
                        // is strict by (distance, vertex); at equal vertex,
                        // adjacency is visited by the original CSR order.
                        int edge=-1,pr=-1,bst=INF_D;
                        shift17::stat.tight_scan+=g.off[v+1]-g.off[v];
                        for(int j=g.off[v];j<g.off[v+1];++j){
                            const auto a=g.adj[j];
                            const int z=old.tin[a.to],du=old.dist[a.to];
                            if(z<lo||z>=hi||sys.days[a.id]==day||du+a.w!=old.dist[v])continue;
                            if(du<bst||(du==bst&&a.to<pr))bst=du,pr=a.to,edge=a.id;
                        }
                        assert(edge>=0);
                        shift17::stat.tight_alts+=edge!=old.parent[v];
                        p.parent[v]=edge;p.dist[v]=distance;
                    }
                }
                p.sum=old.sum+I64(add)*(hi-lo);
                return;
            }
            ++shift17::stat.miss;shift17::stat.unsupported+=!reduction.incoming;
            for(int j=0;j<nseed;++j){const int u=seeds[j];heap.put({p.dist[u],u});}
        }''')
wrap='''
static void ledger(Distances& sys,const Tree& old,int day,int open,int close,::Patch& p,UpdateStats& s) {
#ifdef AHC017_SHIFT_RUNTIME
    const int arm=shift17::arm;
#else
    constexpr int arm=AHC017_SHIFT_MODE;
#endif
    if(arm==0||open>=0){
        ledger_reference(sys,old,day,open,close,p,s);
        return;
    }
    ledger_shift(sys,old,day,open,close,p,s);
    if(arm>=2){
        ::Patch other;
        UpdateStats trace;
        ledger_reference(sys,old,day,open,close,other,trace);
        ++shift17::stat.checked;
        shift17::stat.sum_mismatch+=p.sum!=other.sum||p.changed!=other.changed;
        shift17::stat.connect_mismatch+=p.connected!=other.connected;
        if(p.changed&&other.changed){
            bool d=false,f=false;
            for(int u=0;u<sys.g.n;++u){
                d|=p.dist[u]!=other.dist[u];
                f|=p.parent[u]!=other.parent[u];
                shift17::stat.parent_vertices+=p.parent[u]!=other.parent[u];
            }
            shift17::stat.dist_mismatch+=d;shift17::stat.parent_mismatch+=f;
        }
    }
}
'''
s=s[:left]+stock+x+wrap+s[right:]
stack='namespace sparse17 {'
assert s.count(stack)==1
pre=(h/'uniform_subtree_shift.hpp').read_text().replace('#pragma once\n','')+(h/'shift_meter.inc').read_text()
s=s.replace(stack,pre+stack)
where='    const auto& d=dest17::stats;'
assert s.count(where)==1
s=s.replace(where,'    shift17::print();\n'+where)
Path(sys.argv[1]).write_text(s)
