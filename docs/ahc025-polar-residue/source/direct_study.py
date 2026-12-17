from pathlib import Path
import hashlib,csv,shutil,json
root=Path('../high-transfer')
s=(root/'solver.cpp').read_text()
assert hashlib.sha256(s.encode()).hexdigest()=='266f1260eb064794f039601e4705f46d6ee9ef42ef66036950bc97d317c121df'
target='''    int low=0, high=p.size(); // low known heavy; high known light (or sentinel)'''
assert s.count(target)==1
s=s.replace(target,'''    if constexpr(D2_DIRECT_MID){
        int lo=0,hi=int(p.size())-1; bool fresh=true;
        while(lo<hi&&allowance>0){
            int i=allowance==1?lo:(lo+hi)/2;
            if(fresh&&D2_DIRECT_MID==2&&allowance>1)i=std::clamp(first-1,lo,hi-1);
            fresh=false;const auto a=p[i].a,b=p[i+1].a;
            const auto [v,cost]=ask(intersection(a,b),all.cut(a|b));
            if(v==unk)break;
            allowance-=cost;mids+=cost;
            if(!v)return i;
            if(v>0)lo=i+1;else hi=i;
        }
        return lo;
    }
'''+target)
Path('direct.cpp').write_text('#define AHC025_CHAIN_DIAGNOSTICS 1\n'+s)
dest=Path('dev/direct')
dest.mkdir()
rows=[]
for name in ('dev-d2-natural','dev-d2-B'):
 path=Path('dev',name)
 for row in csv.DictReader((path/'manifest.csv').open()):
  if row['band']!='high':continue
  old=row['file'];key=f'{len(rows):04}'
  row['file']=key;rows.append(row)
  shutil.copyfile(path/(old+'.txt'),dest/(key+'.txt'))
assert len(rows)==113
with (dest/'manifest.csv').open('x')as f:
 w=csv.DictWriter(f,fieldnames=rows[0],lineterminator='\n');w.writeheader();w.writerows(rows)
