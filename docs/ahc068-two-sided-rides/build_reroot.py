from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('output',type=Path)
p.add_argument('--style',type=int,choices=(1,2,3),default=1);a=p.parse_args()
s=f'#define AHC068_REROOT {a.style}\n'+a.source.read_text()
def put(x,y):
 global s
 assert s.count(x)==1,x
 s=s.replace(x,y)
put('''struct SearchStats {int generations=0,attempt=0,kept=0,reused=0,loaded_ops=0,changed=0,full=0,retied=0;};''','''struct SearchStats {int generations=0,attempt=0,kept=0,reused=0,loaded_ops=0,changed=0,full=0,retied=0,reroot=0,reroot_kept=0;};''')
put('''void search(Problem& p,const Board& initial''','''bool reroot(ScheduleTape& t,const Problem& p,Random& random,const ScheduleTape* donor) {
    const int keep=AHC068_REROOT==3?80+int(random.next()%200):150+int(random.next()%185);
    array<int,V> rank{};
    array<int,V> chosen{};
    for(int i=0;i<V;++i){
        if(donor)rank[donor->order[i]]=i;
        chosen[t.order[i]]=i<keep?-2:-1;
    }
    int root=t.order[keep+random.next()%(V-keep)];
    if(donor&&chosen[donor->root]==-1&&(random.next()&1))root=donor->root;
    std::vector<int> suffix{root};
    t.root=root;chosen[root]=0;t.parent[root]=-1;
    for(int i=0;i<int(suffix.size());++i){
        const int u=suffix[i];auto around=p.adj[u];
        if(donor)std::stable_sort(around.begin(),around.end(),[&](int x,int y){return rank[x]>rank[y];});
        else for(int j=int(around.size())-1;j>0;--j)swap(around[j],around[random.next()%(j+1)]);
        for(int v:around)if(chosen[v]==-1){
            chosen[v]=suffix.size();t.parent[v]=u;suffix.push_back(v);
        }
    }
    assert(suffix.size()==size_t(V-keep));
    std::reverse_copy(suffix.begin(),suffix.end(),t.order.begin()+keep);
    return true;
}
void search(Problem& p,const Board& initial''')
put('''        bool fresh=pool.empty()||i%diversify==0;
        int pick=-1,cut=0;''','''        bool fresh=pool.empty()||i%diversify==0;
        bool new_root=false;int pick=-1,cut=0;''')
put('''            if(!rearrange(t,rng,p,changes))fresh=true;
            if(!fresh){''','''            new_root=i%(AHC068_REROOT==3?3:4)==2;
            if(new_root){
                const ScheduleTape* donor=AHC068_REROOT>=2&&pool.size()>1?&pool[(pick+1)%pool.size()]:nullptr;
                ++stats.reroot;
                reroot(t,p,rng,donor);
            }else if(!rearrange(t,rng,p,changes))fresh=true;
            if(!fresh){''')
put('''               pool[pick]=move(t);++stats.kept;''','''               pool[pick]=move(t);++stats.kept;stats.reroot_kept+=new_root;''')
put('''<<" suffix_audited="<<reuse_stats.retied''','''<<" macro_reroot="<<reuse_stats.reroot<<" macro_kept="<<reuse_stats.reroot_kept<<" suffix_audited="<<reuse_stats.retied''')
a.output.write_text(s)
