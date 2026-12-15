import {readFileSync,writeFileSync,existsSync,mkdirSync} from 'node:fs';
import {join,resolve} from 'node:path';
import {pathToFileURL} from 'node:url';
import {createHash} from 'node:crypto';
import {spawnSync} from 'node:child_process';
import {performance} from 'node:perf_hooks';
const [stage,asset,work,counter,key,cohort,rawArms,start0,end0]=process.argv.slice(2);
const {initSync,GenOption,VisOption,Visualizer,gen}=await import(pathToFileURL(resolve(asset,'TfcMFUKQ.js')).href);
initSync({module:readFileSync(join(asset,'TfcMFUKQ_bg.wasm'))});
const go=new GenOption(),vo=new VisOption();
const sha=x=>createHash('sha256').update(x).digest('hex');
const digest=x=>createHash('sha256').update(x).digest();
const counts={dev:14,hold:36,standalone:12,reference150:150,fixed:12,spare:40};
const data=join(work,'cases.json');
if(stage==='generate'){
 const known=new Set(Array.from({length:100},(_,i)=>String(i)));
 for(const [a,b] of [[75719101,75719113],[75814000,75814030],[75428000,75428150]])for(let i=a;i<b;i++)known.add(String(i));
 let rows=[];
 for(let i=0;i<100;i++){
  let f=join(asset,'tools/in',String(i).padStart(4,'0')+'.txt');
  let inp=readFileSync(f,'utf8');
  if(inp.trim()!==gen(String(i),go).trim())throw Error('official release vs gen differ');
  rows.push({cohort:'distributed',index:i,seed:String(i),input:inp.trim()+'\n',input_sha:sha(inp.trim()+'\n')});
 }
 for(const [grp,n] of Object.entries(counts))for(let i=0;i<n;i++){
  const seed=String(digest('dot-ahc075-objective-lattice-research3/'+grp+'/'+i).readBigUInt64BE());
  if(known.has(seed))throw Error('seed collision');known.add(seed);
  const input=gen(seed,go).trim()+'\n';
  rows.push({cohort:grp,index:i,seed,input,input_sha:sha(input)});
 }
 for(let j=0;j<rows.length;j++)rows[j].case=String(j).padStart(4,'0');
 if(new Set(rows.map(r=>r.input_sha)).size!==rows.length)throw Error('input collision');
 writeFileSync(data,JSON.stringify(rows,null,2)+'\n');
 console.log(rows.length,'cases (100 distributed verified)');
}else{
 const rows=JSON.parse(readFileSync(data,'utf8')).filter(q=>q.cohort===cohort);
 const chosen=rows.slice(start0?Number(start0):0,end0?Number(end0):rows.length);
 const arms=JSON.parse(rawArms),names=Object.keys(arms);
 const dir=join(work,'ledger-'+key);mkdirSync(dir,{recursive:true});
 let manifest={};
 for(const [name,[exe,...args]] of Object.entries(arms))manifest[name]={exe_sha:sha(readFileSync(exe)),args};
 let man=join(dir,'manifest.json');
 if(existsSync(man)&&JSON.stringify(JSON.parse(readFileSync(man)))!==JSON.stringify(manifest))throw Error('checkpoint mismatch');
 if(!existsSync(man))writeFileSync(man,JSON.stringify(manifest)+'\n');
 function run(r,name){
  const f=join(dir,r.case+'.'+name+'.json');
  if(existsSync(f))return JSON.parse(readFileSync(f));
  const [exe,...args]=arms[name];
  const start=performance.now();
  const p=spawnSync(resolve(exe),args,{input:r.input,encoding:'utf8',timeout:2000});
  const ms=performance.now()-start;
  if(p.status || p.error || p.signal || ms>=2000)
   throw Error(name+' / '+r.case+' failed or exceeded 2s: status='+p.status+' signal='+p.signal+' '+ms+' '+String(p.stderr).slice(0,200));
  const raw=p.stdout.trim().split(/\s+/);
  if(raw.length!==61||raw.some(x=>!/^\d+$/.test(x)||Number(x)<1||Number(x)>1048576))throw Error('invalid answer '+name);
  const g=spawnSync(resolve(counter),[],{input:p.stdout,encoding:'utf8',timeout:12000});
  if(g.status||g.error)throw Error('independent counter');
  const z=BigInt(g.stdout.trim()),T=BigInt(r.input.trim().split(/\s+/)[1]),K=BigInt(raw[0]);
  const floorScore=(b,c,e)=>b-(!c||c===1n?0:(c**e-1n).toString(2).length);
  const err=z>=T?z-T:T-z;
  const evalScore=err===0n?floorScore(260000,K,10000n):floorScore(60000,err+1n,1000n);
  const vis=new Visualizer(r.input,p.stdout);
  vo.set_t(vis.max_turn(vo));let v=vis.render(vo);
  const m=v.svg.match(/<title>\s*Score:\s*([\d,]+)\s*<\/title>/);
  v.free();vis.free();
  if(!m||Number(m[1].replaceAll(',',''))!==evalScore)throw Error('Wasm score disagreement '+name);
  if(z!==T)throw Error('exact count not reached: '+name+' '+r.case);
  const diag={};for(const q of (p.stderr||'').matchAll(/(\w+)=([\d]+)/g))diag[q[1]]=parseInt(q[2]);
  const row={cohort:r.cohort,index:r.index,case:r.case,seed:r.seed,card_target:String(T),arm:name,
         score:evalScore,count:String(z),k:Number(K),ms:Math.round(ms*1000)/1000,input_sha:r.input_sha,
         output_sha:sha(p.stdout),small_min:Math.min(...raw.slice(1).map(Number)),small_max:Math.max(...raw.slice(1).map(Number)),...diag};
  writeFileSync(f,JSON.stringify(row)+'\n');
  writeFileSync(join(dir,r.case+'.'+name+'.out'),p.stdout);
  return row;
 }
 const ledger=[];
 for(const r of chosen){
  const j=r.index%names.length;
  const current=names.slice(j).concat(names.slice(0,j));
  for(const name of current)ledger.push(run(r,name));
  console.log(r.case,JSON.stringify(Object.fromEntries(ledger.slice(-current.length).map(z=>[z.arm,z.k]))));
 }
 const base=names[0];
 const compare={};
 for(const n of names){
  const a=ledger.filter(z=>z.arm===n);
  const diff=a.map(z=>z.score-ledger.find(w=>w.case===z.case&&w.arm===base).score);
  compare[n]={score:a.reduce((s,z)=>s+z.score,0),medianK:a.map(x=>x.k).sort((a,b)=>a-b)[Math.floor(a.length/2)],delta:diff.reduce((s,d)=>s+d,0),
   wtl:[diff.filter(x=>x>0).length,diff.filter(x=>x===0).length,diff.filter(x=>x<0).length],
   maxMs:Math.max(...a.map(z=>z.ms)),worst:Math.min(...diff),best:Math.max(...diff),core:a.reduce((s,z)=>s+(z.core||0),0),
   duplicate:a.reduce((s,z)=>s+(z.duplicate||0),0),accepted:a.reduce((s,z)=>s+(z.accepted||0),0)};
 }
 const suffix=(start0!==undefined||end0!==undefined)?'-'+(start0||'')+'-'+(end0||''):'';
 const csvKey=[...new Set(ledger.flatMap(r=>Object.keys(r)))];
 writeFileSync(join(work,key+suffix+'.csv'),[csvKey.join(','),...ledger.map(r=>csvKey.map(k=>r[k]===undefined?'':r[k]).join(','))].join('\n')+'\n');
 writeFileSync(join(work,key+suffix+'.json'),JSON.stringify(compare,null,2)+'\n');
 console.log(JSON.stringify(compare));
}
vo.free();go.free();
