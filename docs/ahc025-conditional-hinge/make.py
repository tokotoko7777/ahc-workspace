from pathlib import Path
import argparse,hashlib
p=argparse.ArgumentParser();p.add_argument('--output',default='experiment.cpp');p.add_argument('--fixed',default='')
a=p.parse_args()
t=Path('incumbent.cpp').read_text()
assert hashlib.sha256(t.encode()).hexdigest()=='04700d76a901b392fb29d2d5f01a58d388975c67614b3fbceb315ca1adfaf412'
def put(x,y):
 global t
 assert t.count(x)==1,(x,t.count(x))
 t=t.replace(x,y)
def include(x):
 return Path(x+'.inc').read_text()
put('struct Scale {',include('ep')+'\nstruct Scale {')
put('if(!memory->exact.contains(c))model->observe(l,r,result);','if(!memory->exact.contains(c))hinge::ep.observe(*model,l,r,result);')
if not a.fixed:
 put('int main() {','int main(int argc,char**argv) {')
 mode='const std::string arm=std::filesystem::path(argv[0]).filename().string();'
else:
 assert a.fixed.isalnum()
 mode='const std::string arm="'+a.fixed+'";'
put('    const bool low=q<10*n;', '''    const bool low=q<10*n;
    '''+mode+'''
    const bool active=low&&d>=3;
    int startSteps=75000;
    if(active){
        auto& ep=hinge::ep;ep.until=stop;
        if(arm=="old150")startSteps=150000;
        if(arm=="old110")startSteps=110000;
        if(arm=="old220")startSteps=220000;
        if(arm=="old340")startSteps=340000;
        if(arm=="ep18")ep.period=18;
        if(arm=="ep05"){ep.period=18;ep.noise=.0005;}
        if(arm=="adf05"){ep.period=-1;ep.noise=.0005;}
        if(arm=="adf18"){ep.period=-1;ep.noise=.018;}
        if(arm=="epLate"){ep.period=36;ep.noise=.0005;}
    }''')
put(',rng,stop,75000);',',rng,stop,startSteps);')
if not a.fixed:
 put('    cert::stats.used=cert::stats.remaining-scale.queries;','''    if(low){
        auto& e=hinge::ep;
        std::cerr<<"EP "<<e.sites.size()<<' '<<e.rounds<<' '<<e.changed<<' '<<e.ignored<<' '<<(cert::Clock::now()>=stop)<<'\\n';
    }
    cert::stats.used=cert::stats.remaining-scale.queries;''')
exec(Path("window.py").read_text())
Path(a.output).write_text(t)
