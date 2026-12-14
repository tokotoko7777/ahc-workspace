import {readFileSync,readdirSync} from "node:fs";
import {resolve,join} from "node:path";
import {pathToFileURL} from "node:url";
import {execFileSync} from "node:child_process";
import {performance} from "node:perf_hooks";

const [js,wasm,dir,old,neu,counter]=process.argv.slice(2);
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
function check(bin,input){
  const start=performance.now();
  const out=execFileSync(resolve(bin),{input,encoding:"utf8",timeout:2000});
  const ms=performance.now()-start;
  const k=BigInt(out.trim().split(/\s+/)[0]),s=BigInt(input.trim().split(/\s+/)[1]);
  const z=BigInt(execFileSync(resolve(counter),{input:out,encoding:"utf8",timeout:10000}).trim());
  const vis=new Visualizer(input,out);
  visOpt.set_t(vis.max_turn(visOpt));
  const result=vis.render(visOpt);
  const svg=result.svg;result.free();vis.free();
  const m=svg.match(/<title>\s*Score:\s*([\d,]+)\s*<\/title>/);
  if(!m)throw Error("Missing official score; "+svg.slice(0,500));
  const official=Number(m[1].replaceAll(",",""));
  if(official!==score(s,z,k))throw Error("score differs");
  const err=s>=z?s-z:z-s;
  return [official,err,k,ms.toFixed(3)];
}
console.log("set,case,base_score,new_score,base_error,new_error,base_k,new_k,base_ms,new_ms");
for(const [set,id,input] of rows){
  const x=check(old,input), y=check(neu,input);
  if(x[2]!==y[2]||x[1]<y[1])throw Error("non-preserving split");
  console.log([set,id,...x.flatMap((v,i)=>[v,y[i]])].join(","));
}
visOpt.free();genOpt.free();
