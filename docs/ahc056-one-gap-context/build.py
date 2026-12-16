import argparse,concurrent.futures,hashlib,subprocess
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('out',type=Path);p.add_argument('arms',nargs='+');a=p.parse_args()
p=Path(__file__).resolve().parent;q=a.out;q.mkdir(exist_ok=True,parents=True)
PIN='f27f23a0c4dbcedc940a0adc9eaafa7b1be77382199ca47f295dad9cddc9aae7'
raw=(p/'parents/incumbent.cpp').read_bytes();assert hashlib.sha256(raw).hexdigest()==PIN
opts={'more':(0,4),'shadow':(1,4),'commit':(2,4),'commitDense':(2,2),'commitSparse':(2,6),'hint':(3,4),'balanced':(4,4),'fixed':(-1,4),'fixed2':(-1,4),'compact':(-1,4),'rejoin':(-1,4),'rejoinPaint':(-1,4),'deplete':(-1,4),'joinUnit':(-1,4)}
def one(name):
    text=raw.decode()
    if name not in ('base','moreTiny'):
        mode,period=opts[name]
        text=f'#define GAP56_ACTIVE {mode}\n#define GAP56_PERIOD {period}\n'+text
        text=text.replace('struct WildCompile {',(p/'gap.part').read_text()+'\nstruct WildCompile {',1)
        text=text.replace('    FlatCompile map;\n    int64_t route_delta','    FlatCompile map;\n    gap56::Meter gap;\n    int64_t route_delta',1)
        text=text.replace('Program compile(Problem& p,int Q,int style,const Road056* road=nullptr){',
                          'Program compile(Problem& p,int Q,int style,const Road056* road=nullptr,int gapmode=0){',1)
        block='        for(int i=len-1;i>=0;--i){\n            if(road){'
        assert text.count(block)==1
        text=text.replace(block,'        for(int i=len-1;i>=0;--i){\n'+(p/'commit.part').read_text()+'\n            if(road){',1)
        block='        if(AHC056_TRACE)cerr<<"WILD "'
        assert text.count(block)==1
        text=text.replace(block,(p/'extra.part').read_text()+'\n'+block,1)
        if name in ('fixed','fixed2'):
            text=text.rsplit('int main(){return solve056(Clock::now());}',1)[0]+(p/'fixed.part').read_text()
    if name in ('compact','rejoin','rejoinPaint','deplete','joinUnit'):
        marker='static int solve056(Clock::time_point begin) {'
        assert marker in text
        text=text.replace(marker,(p/'rejoin.part').read_text()+'\n'+marker,1)
        marker='    if(AHC056_TRACE){\n        auto f=exercised(p,best,false);'
        apply='2'if name=='rejoinPaint'else'1'if name=='rejoin'else'0'
        body='    join56::repair(p,best,dist,min(Clock::now()+chrono::milliseconds(80),begin+chrono::milliseconds(1740)),'+apply+');\n'
        if name=='deplete':body='    join56::deplete(p,best,dist,min(Clock::now()+chrono::milliseconds(80),begin+chrono::milliseconds(1740)));\n'
        assert marker in text
        text=text.replace(marker,body+marker,1)
        if name=='joinUnit':text=text.rsplit('int main(){return solve056(Clock::now());}',1)[0]+(p/'join_unit.part').read_text()
    if name=='moreTiny':
        text=text.replace('#define WILD_MS 255','#define WILD_MS 335',1).replace('milliseconds(1660)','milliseconds(1740)')
        assert '#define WILD_MS 335' in text
    f=q/f'{name}.cpp';f.write_text(text)
    subprocess.run(['g++','-std=gnu++23',f,'-o',q/name],check=True)
with concurrent.futures.ThreadPoolExecutor(max_workers=2)as e:list(e.map(one,a.arms))
