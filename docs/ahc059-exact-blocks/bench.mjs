import {readFileSync} from "node:fs";
import {spawnSync} from "node:child_process";
import {performance} from "node:perf_hooks";
import {resolve} from "node:path";
import {pathToFileURL} from "node:url";
const [js,wasm,...bins]=process.argv.slice(2);
if(bins.length!==3)throw Error("need baseline, pair, DP");
const {initSync,GenOption,VisOption,vis,get_max_turn,gen}=await import(pathToFileURL(resolve(js)).href);
initSync({module:readFileSync(wasm)});
const g=new GenOption(), v=new VisOption();
function replay(input,out) {
  const [n,...grid]=input.trim().split(/\s+/).map(Number);
  const stack=[], pickup=[];
  let y=0,x=0,moves=0,picks=0;
  const ops=out.trim().split(/\s+/);
  if(ops.length>2*n**3)throw Error("limit");
  for(const o of ops) {
    if(o==="Z"){
      const i=y*n+x,id=grid[i];
      if(id===-1)throw Error("duplicate pick");
      grid[i]=-1;
      if(stack.at(-1)===id)stack.pop();else stack.push(id);
      picks++;pickup.push(i);
    } else {
      if(o==="U")--y;else if(o==="D")++y;else if(o==="L")--x;else if(o==="R")++x;else throw Error(o);
      if(y<0||y>=n||x<0||x>=n)throw Error("outside");
      moves++;
    }
  }
  if(stack.length||picks!==n*n||grid.some(x=>x!==-1))throw Error("unfinished");
  return [moves,n*n+2*n**3-moves,pickup];
}
console.log("set,seed,base_moves,pair_moves,dp_moves,base_score,pair_score,dp_score,base_ms,pair_ms,dp_ms,pair_trials,dp_trials,pair_accepts,dp_accepts");
for(let i=0;i<76;i++) {
  const seed=String(59011800+i), input=gen(seed,g);
  const rows=[];
  let frozen="";
  for(const a of (i%2===0?[0,1,2]:[0,2,1])) {
    const start=performance.now();
    const run=spawnSync(resolve(bins[a]),[],{input:a===0?input:input.trim()+"\n"+frozen+"\n",encoding:"utf8",timeout:2000});
    const ms=performance.now()-start;
    if(run.status!==0||ms>=2000)throw Error(JSON.stringify({a,seed,run}));
    const [moves,expected,pickup]=replay(input,run.stdout);
    if(a===0)frozen=pickup.join(" ");
    const scored=vis(input,run.stdout,get_max_turn(input,run.stdout),v);
    const score=Number(scored.score),error=scored.error;
    scored.free();
    if(error||score!==expected)throw Error(JSON.stringify({seed,a,score,expected,error}));
    const m=run.stderr.match(/polish (\d+) (\d+)/);
    if(a&&!m)throw Error("missing budget log");
    rows[a]=[moves,score,ms.toFixed(3),...(m?[m[1],m[2]]:[0,0])];
  }
  if(rows[1][0]>rows[0][0]||rows[2][0]>rows[0][0])throw Error("regressed baseline: "+seed);
  const [a,b,c]=rows;
  console.log([i<28?"dev":"fresh",seed,a[0],b[0],c[0],a[1],b[1],c[1],a[2],b[2],c[2],b[3],c[3],b[4],c[4]].join(","));
}
g.free();v.free();
