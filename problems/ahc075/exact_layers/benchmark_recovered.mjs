import {readFileSync,readdirSync} from "node:fs";
import {resolve,join} from "node:path";
import {pathToFileURL} from "node:url";
import {execFileSync} from "node:child_process";
import {performance} from "node:perf_hooks";

const [js,wasm,dir,old,neu,counter,mode="all"]=process.argv.slice(2);
const {initSync,GenOption,VisOption,Visualizer,gen}=await import(pathToFileURL(resolve(js)).href);
initSync({module: readFileSync(wasm)});
const genOpt=new GenOption(),visOpt=new VisOption();
const score=(S,Z,k)=>{
  const d=S>=Z?S-Z:Z-S;
  const bits=x=>x===0n?0:x.toString(2).length;
  return d===0n ? 260000-bits(k**10000n-1n) : 60000-bits((d+1n)**1000n-1n);
};
const quota=readdirSync(dir).filter(x=>x.endsWith(".txt")).sort();
if(quota.length!==100) throw Error("expected 100 distributed cases");
let rows=quota.map((f,i)=>{
  const input=readFileSync(join(dir,f),"utf8");
  if(input.trim()!==gen(String(i),genOpt).trim())throw Error("distributed generator differs at "+i);
  return ["distributed",f.slice(0,-4),input];
});
for(let i=0;i<150;++i)rows.push(["official-fresh",String(75428000+i),gen(String(75428000+i),genOpt)]);
const full=1n<<60n, b=new Set([1n,2n,3n,60n,61n,62n,full-1n,full-2n,full-3n]);
for(const x of [1n<<19n,1n<<20n,1n<<29n,1n<<30n,1n<<39n,1n<<40n,1n<<59n])
 for (const off of [-2n,-1n,0n,1n,2n])
  for (const center of [x,full-x]) if(center+off>0n&&center+off<full) b.add(center+off);
if(mode==="fallback"||mode==="layouts"||mode==="stride")for(const x of [...b].sort((a,b)=>a<b?-1:1))rows.push(["boundary",String(x),"60 "+x+"\n"]);
if(mode==="layouts"||mode==="stride")for(let i=0;i<30;++i){
  const seed=String((mode==="layouts"?75814000:75815000)+i);
  rows.push(["new-frozen",seed,gen(seed,genOpt)]);
}
if(mode==="spot")rows=rows.filter(([s,id],i)=>i%21===0);
function check(bin,input){
  const start=performance.now();
  const out=execFileSync(resolve(bin),{input,encoding:"utf8",timeout:2000});
  const ms=performance.now()-start;
  const values=out.trim().split(/\s+/).map(BigInt);
  if(values.length!==61||values.some(v=>v<1n||v>1048576n))throw Error("invalid output range");
  const k=values[0],s=BigInt(input.trim().split(/\s+/)[1]);
  const z=BigInt(execFileSync(resolve(counter),{input:out,encoding:"utf8",timeout:10000}).trim());
  const vis=new Visualizer(input,out);
  visOpt.set_t(vis.max_turn(visOpt));
  const result=vis.render(visOpt);
  const svg=result.svg;result.free();vis.free();
  const m=svg.match(/<title>\s*Score:\s*([\d,]+)\s*<\/title>/);
  if(!m)throw Error("Missing official score; "+svg.slice(0,500));
  const official=Number(m[1].replaceAll(",",""));
  if(ms>=2000||official!==score(s,z,k))throw Error("time or score differs");
  const err=s>=z?s-z:z-s;
  return [official,err,k,ms.toFixed(3)];
}
console.log("set,case,base_score,new_score,base_error,new_error,base_k,new_k,base_ms,new_ms");
for(const [set,id,input] of rows){
  const x=check(old,input), y=old===neu?x:check(neu,input);
  if(x[1]!==0n||y[1]!==0n||y[2]>x[2])throw Error("not exact or regressed "+set+" "+id);
  console.log([set,id,...x.flatMap((v,i)=>[v,y[i]])].join(","));
}
visOpt.free();genOpt.free();
