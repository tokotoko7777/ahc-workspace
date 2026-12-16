from pathlib import Path
import argparse,hashlib,subprocess,concurrent.futures
p=argparse.ArgumentParser();p.add_argument('out',type=Path);p.add_argument('arms',nargs='+');args=p.parse_args()
d=Path(__file__).resolve().parent;args.out.mkdir(exist_ok=True,parents=True)
pins={'candidate':'6d74622ecfb2018c5639cbb0e052bebe2c315b9f62f2bcb592d113e5dcc06c91',
'incumbent':'ffd64cbc383a2df7c364d1b33dc35ec050d9ca63f4e06e67600fc5d658dcf451',
'wildcard':'4a1bdd271020c9bdb5e5b244806277994cb4146ebc1d334b7f692302b835dc4e'}
def one(name):
    parent=name if name in pins else 'candidate'
    raw=(d/'parents'/f'{parent}.cpp').read_bytes();assert hashlib.sha256(raw).hexdigest()==pins[parent]
    s=raw.decode()
    if name in ['liveOne','livePair','liveExact','liveGroup','instrument','fixed']:
        s=s.replace('static int solve056(Clock::time_point begin) {',(d/'live.part').read_text().replace('CTX_EXACT_DEFINITION',(d/'exact.part').read_text())+'\nstatic int solve056(Clock::time_point begin) {',1)
    if name in ['liveOne','livePair','liveExact','liveGroup','instrument']:
        s=s.replace('    if(AHC056_TRACE){\n        auto f=exercised(p,best,false);','    ctx56::improve(p,best,begin+chrono::milliseconds(1660));\n    if(AHC056_TRACE){\n        auto f=exercised(p,best,false);',1)
        assert s.count('ctx56::improve')==1
        s=f'#define CTX_MODE {1 if name=="liveOne" else 3 if name=="liveExact" else 4 if name=="liveGroup" else 2}\n'+s
    if name in ('routeOne','routeDAG','routeDAGshort','routeFast','roadFixSlow','roadFixFast','routeMacro','routeMacroOnly'):
        s=s.replace('struct ReuseProbe056 {',(d/'road.part').read_text()+'\nstruct ReuseProbe056 {',1)
        s=s.replace('    int fresh(int i,int q,int c){',(d/'road_probe.part').read_text()+(d/'road_batch.part').read_text()+'\n    int fresh(int i,int q,int c){\n        if(road)return node_edge(i,p.positions[i],q,c);',1)
        loc=s.index('struct WildCompile')
        t=s[loc:]
        choose=(d/'road_choose.part').read_text().replace('ROAD56_MODE>=2','(ROAD56_MODE==2||ROAD56_MODE==3)')
        t=t.replace('Program compile(const Problem& p,int Q,int style){','Program compile(Problem& p,int Q,int style,const Road056* road=nullptr){',1)
        t=t.replace('int64_t attempts=0,entries=0','int64_t route_delta=0,used_depth=0,macros=0,committed=0,attempts=0,entries=0',1)
        t=t.replace('        int next=0;\n        for(int i=len-1;i>=0;--i){','        probe.road=road;\n        int next=0;\n        for(int i=len-1;i>=0;--i){\n'+(d/'road_commit.part').read_text()+choose,1)
        s=s[:loc]+t
        s=s.replace('        WildCompile w(p.t);','        WildCompile w(p.t);Road056 road(p);',1)
        s=s.replace('            retain(w.compile(p,q,WILD_STYLE));','            retain(w.compile(p,q,WILD_STYLE,&road));',1)
        s=s.replace("        exercised(p,best,false);\n    }", "        if(AHC056_TRACE)cerr<<\"ROAD \"<<w.route_delta<<char(32)<<w.used_depth<<char(32)<<w.macros<<char(32)<<w.committed<<char(10);\n        exercised(p,best,false);\n    }",1)
        assert s.count('probe.road=road')==s.count('route_delta+=(nv!=old)')==1
        if name=='routeDAGshort':s='#define PROBE_DEPTH 3\n#define PROBE_NODES 18\n'+s
        s=f'#define ROAD56_MODE {1 if name=="routeOne" else 3 if name=="routeMacro" else 4 if name=="routeMacroOnly" else 2}\n#define ROAD56_CACHE {int(name in ("routeFast","roadFixFast","routeMacro","routeMacroOnly"))}\n'+s
        s=s.replace('#define WILD_MS 165','#define WILD_MS 255',1).replace('milliseconds(1560)','milliseconds(1660)')
    if name=='extra':
        s=s.replace('#define WILD_MS 165','#define WILD_MS 255',1).replace('milliseconds(1560)','milliseconds(1660)')
    if name not in pins:s='#define AHC056_TRACE 1\n'+s
    if name=='fixed':s=s.rsplit('int main(){return solve056(Clock::now());}',1)[0]+(d/'fixed.part').read_text()
    if name in ('roadFixSlow','roadFixFast'):
        s=s.rsplit('int main(){return solve056(Clock::now());}',1)[0]+(d/'road_fixed.part').read_text()
    f=args.out/f'{name}.cpp';f.write_text(s)
    subprocess.run(['g++','-std=gnu++23',f,'-o',args.out/name],check=True)
with concurrent.futures.ThreadPoolExecutor(max_workers=2) as x:list(x.map(one,args.arms))
