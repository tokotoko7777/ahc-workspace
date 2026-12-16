from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('source',type=Path)
p.add_argument('out',type=Path)
p.add_argument('--multi',type=int,choices=[0,1,2],default=0)
p.add_argument('--defines',action='append',default=[])
a=p.parse_args();h=Path(__file__).resolve().parent
s=a.source.read_text()
def put(old,new):
 global s
 assert s.count(old)==1,old
 s=s.replace(old,new)
put('struct Roads {',(h/'dual17.inc').read_text()+'\nstruct Roads {\n    DualDayIndex dual;')
put('''        auto [s,t,w]=e[id];
        ++stamp;''','''        if(!dual.faces.empty())return dual.can_add(day,repair,id);
        auto [s,t,w]=e[id];
        ++stamp;''')
put('''    SparseGroupConflicts conflict(r.m);''','''    r.dual.build(r.e,xy);
    SparseGroupConflicts conflict(r.m);''')
if a.multi:
 put('std::pair<std::vector<int>,bool> archived_warm(Roads& r,SparseGroupConflicts& conflicts) {\n    std::mt19937 rng(4571301);',
     '''std::pair<std::vector<int>,bool> archived_warm(Roads& r,SparseGroupConflicts& conflicts,
        unsigned seed=4571301,bool add_backup=true,int rounds=60000) {
    std::mt19937 rng(seed);''')
 put('        r.add_backups(conflicts);','        if(add_backup)r.add_backups(conflicts);')
 put('        constexpr int proposals=60000;','        const int proposals=rounds;')
 put('''    std::vector<int> res=start;''','''    std::vector<int> res=start;
    if(connected){
        // Choose a warm parent using an independent set of uniform source roots.
        // Both alternatives share the same static path-conflict graph.
        auto [distinct,ok]=archived_warm(r,conflict,2308917,false,AHC017_WARM_ROUNDS);
        if(ok){
            const Graph g(r);
            Distances base(g,start),other(g,distinct);
            SearchRng rr{0x7aae6bea2f5d43c8ULL};
            I64 va=0,vb=0;
            for(int i=0;i<5;++i){
                int source=rr.next()%g.n;
                for(int d=0;d<g.d;++d){
                    va+=base.full_sum(source,d);vb+=other.full_sum(source,d);
                }
            }
            if(vb<va){start=std::move(distinct);res=start;}
        }
    }''')
defs=[f'AHC017_WARM_ROUNDS={24000 if a.multi==1 else 75000}',*a.defines]
a.out.write_text(''.join(f'#define {k} {v}\n' for k,v in [z.split('=',1) for z in defs])+s)
