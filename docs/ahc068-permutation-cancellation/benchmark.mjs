import {readFileSync,readdirSync} from "node:fs";
import {resolve,join} from "node:path";
import {pathToFileURL} from "node:url";
import {execFileSync} from "node:child_process";
import {performance} from "node:perf_hooks";

const [js,wasm,dir,solver,cancel]=process.argv.slice(2);
const {initSync,GenOption,VisOption,vis,get_max_turn,gen} =
  await import(pathToFileURL(resolve(js)).href);
initSync({module:readFileSync(wasm)});
const genopt=new GenOption(), visopt=new VisOption();
function run(bin,args,input) {
  const start=performance.now();
  const output=execFileSync(resolve(bin),args,{input,encoding:"utf8",stdio:["pipe","pipe","pipe"],timeout:2000});
  return [output,(performance.now()-start).toFixed(3)];
}
const chunk=(arr,n)=>Array.from({length:Math.ceil(arr.length/n)},(_,i)=>arr.slice(i*n,(i+1)*n));
function replay(n,board,east,south,out) {
  const b=board.slice();
  const ops=out.trim()?out.trim().split("\n"):[];
  for(const l of ops) {
    const [d,...p]=l.trim().split(/\s+/);
    const [r,c,h,w]=p.map(Number);
    if(p.length!==4||!p.map(Number).every(Number.isInteger)||
       r<0||c<0||h<1||w<1||r+h>n||c+w>n||
       !(d==="V"&&h%2===0||d==="H"&&w%2===0)) throw Error("invalid move "+l);
    for(let y=r;y<r+h;y++)for(let x=c;x<c+w;x++) {
      if(x+1<c+w&&east[y][x]!=="0"||y+1<r+h&&south[y][x]!=="0") throw Error("internal wall");
    }
    for(let y=r;y<r+(d==="V"?h/2:h);y++)for(let x=c;x<c+(d==="H"?w/2:w);x++) {
      const a=y*n+x, z=a+(d==="V"?n*h/2:w/2);
      [b[a],b[z]]=[b[z],b[a]];
    }
  }
  return [ops.length,b];
}
let synthetic=Array.from({length:16},(_,i)=>i);
let rectangles=[];
for(let r=0;r<4;r++)for(let c=0;c<4;c++)for(let h=1;h<=4-r;h++)for(let w=1;w<=4-c;w++) {
  if(h%2===0)rectangles.push(`V ${r} ${c} ${h} ${w}`);
  if(w%2===0)rectangles.push(`H ${r} ${c} ${h} ${w}`);
}
if(rectangles.length!==80)throw Error("synthetic rectangle enumeration");
const empty=Array(4).fill("0000");
let seed=20261214, sums=[0,0,0], win=[0,0,0];
for(let t=0;t<600;t++) {
  const original=Array.from({length:100},()=>{
    seed=(Math.imul(1664525,seed)+1013904223)>>>0;
    return rectangles[(seed>>>8)%80];
  }).join("\n")+"\n";
  const [,board]=replay(4,synthetic,empty,empty,original);
  const arms=["equal","full"].map(mode=>{
    const [out]=run(cancel,["4",mode],original);
    const [num,end]=replay(4,synthetic,empty,empty,out);
    if(String(board)!==String(end))throw Error("synthetic changed");
    return num;
  });
  for(let i=0;i<2;i++)sums[i]+=arms[i];
  sums[2]+=Math.min(...arms);
  win[Math.sign(arms[0]-arms[1])+1]++;
}
console.error(JSON.stringify({synthetic:600,totals:sums,fullWorseTieBetter:win}));
function verify(input,out) {
  const a=input.trim().split(/\s+/), n=Number(a.shift()), board=a.splice(0,n*n).map(Number);
  const [k,end]=replay(n,board,a.slice(0,n),a.slice(n),out);
  if(board.length!==n*n||a.length!==2*n-1||end.some((v,i)=>v!==i)||k===0)throw Error("not sorted");
  const res=vis(input,out,get_max_turn(input,out),visopt);
  const {score,error}=res;
  res.free();
  const expected=n*n+Math.round(1_000_000*Math.log2(100_000/k));
  if(error||Number(score)!==expected)throw Error(`official mismatch ${score} ${expected}: ${error}`);
  return [k,score];
}
const distributed=readdirSync(dir).filter(f=>f.endsWith(".txt")).sort();
if(distributed.length!==100)throw Error("expected 100 official cases");
const rows=distributed.map(f=>["distributed",f.slice(0,-4),readFileSync(join(dir,f),"utf8")]);
for(let i=0;i<100;i++) {
  const s=String(68791600+i);
  rows.push(["fresh",s,gen(s,genopt)]);
}
console.log("set,case,base_ops,equal_ops,full_ops,best_ops,base_score,equal_score,full_score,best_score,base_ms,equal_pass_ms,full_pass_ms");
for(const [set,id,input] of rows) {
  const [base,bt]=run(solver,[],input);
  const [equal,et]=run(cancel,["20","equal"],base);
  const [full,ft]=run(cancel,["20","full"],base);
  const [b,e,f]=[base,equal,full].map(x=>verify(input,x));
  if(e[0]>b[0]||f[0]>b[0])throw Error("moves increased");
  const best=e[0]<=f[0]?e:f;
  console.log([set,id,b[0],e[0],f[0],best[0],b[1],e[1],f[1],best[1],bt,et,ft].join(","));
}
visopt.free();genopt.free();
