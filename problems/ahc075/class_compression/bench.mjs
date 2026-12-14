import {readFileSync,readdirSync} from "node:fs";
import {resolve,join} from "node:path";
import {pathToFileURL} from "node:url";
import {execFileSync} from "node:child_process";
import {performance} from "node:perf_hooks";
const [js,wasm,indir,outdir,compressor,counter]=process.argv.slice(2);
const {initSync,Visualizer,VisOption}=await import(pathToFileURL(resolve(js)).href);
initSync({module:readFileSync(wasm)});
const opt=new VisOption();
const files=readdirSync(indir).filter(x=>x.endsWith(".txt")).sort();
const outFiles=readdirSync(outdir).filter(x=>x.endsWith(".txt")).sort();
if(files.length===0||files.toString()!==outFiles.toString())throw Error("input and output filenames differ");
function check(input,out) {
  const z=BigInt(execFileSync(resolve(counter),{input:out,encoding:"utf8",timeout:10000}).trim());
  const target=BigInt(input.trim().split(/\s+/)[1]);
  if(z!==target)throw Error("not exact");
  const k=BigInt(out.trim().split(/\s+/)[0]);
  const vis=new Visualizer(input,out);
  opt.set_t(vis.max_turn(opt));
  const result=vis.render(opt);
  const svg=result.svg;result.free();vis.free();
  const m=svg.match(/<title>\s*Score:\s*([\d,]+)\s*<\/title>/);
  if(!m)throw Error("missing official score");
  const expected=260000-(k===1n?0:(k**10000n-1n).toString(2).length);
  const score=Number(m[1].replaceAll(",",""));
  if(score!==expected)throw Error("scoring disagreement");
  return [k,score];
}
function run(mode,out) {
  const start=performance.now();
  const next=execFileSync(resolve(compressor),[mode],{input:out,encoding:"utf8",timeout:2000});
  return [next,(performance.now()-start).toFixed(3)];
}
console.log("case,base_k,norm_k,class_k,neutral_k,base_score,norm_score,class_score,neutral_score,norm_ms,class_ms,neutral_ms");
for(const file of files) {
  const input=readFileSync(join(indir,file),"utf8"),out=readFileSync(join(outdir,file),"utf8");
  const [n,nt]=run("normalize",out), [c,ct]=run("class",out);
  const [q,qt]=run("neutral",out);
  const a=check(input,out),b=check(input,n),d=check(input,c),e=check(input,q);
  if(a[0]<b[0]||b[0]<d[0]||b[0]<e[0])throw Error("worse answer");
  console.log([file.slice(0,-4),a[0],b[0],d[0],e[0],a[1],b[1],d[1],e[1],nt,ct,qt].join(","));
}
opt.free();
