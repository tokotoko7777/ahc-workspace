import {readFileSync,readdirSync} from 'node:fs';
import {resolve,join} from 'node:path';
import {pathToFileURL} from 'node:url';
import {execFileSync} from 'node:child_process';
import {performance} from 'node:perf_hooks';
const [root,baseline,candidate,counter,dc='12',fc='12',start='75719101']=process.argv.slice(2);
const {initSync,GenOption,VisOption,Visualizer,gen}=await import(pathToFileURL(resolve(root,'TfcMFUKQ.js')).href);
initSync({module:readFileSync(join(root,'TfcMFUKQ_bg.wasm'))});
const go=new GenOption(),o=new VisOption();
let rows=[],tot=[0,0,0,0,0,0,0];
for(let i=0;i<+dc;i++){let s=readFileSync(join(root,'tools/in',String(i).padStart(4,'0')+'.txt'),'utf8');if(s.trim()!==gen(String(i),go).trim())throw Error('generator mismatch'); rows.push(['dist',i,s]);}
for(let i=0;i<+fc;i++) rows.push(['gen',+start+i,gen(String(+start+i),go)]);
function check(bin,input){
 const t=performance.now();const out=execFileSync(resolve(bin),{input,encoding:'utf8',timeout:2000});
 const ms=performance.now()-t; if(ms>=2000)throw Error("local wall time exceeds 2 seconds");
 const z=BigInt(execFileSync(resolve(counter),{input:out,encoding:'utf8',timeout:10000}).trim());
 const s=BigInt(input.trim().split(/\s+/)[1]);
 if(z!==s)throw Error('not exact');
 const k=BigInt(out.trim().split(/\s+/)[0]);
 const vis=new Visualizer(input,out);
 o.set_t(vis.max_turn(o));let r=vis.render(o);const m=r.svg.match(/<title>\s*Score:\s*([\d,]+)\s*<\/title>/);r.free();vis.free();
 if(!m) throw Error('visualizer');
 const score=Number(m[1].replaceAll(',',''));
 if(score!==260000-(k===1n?0:(k**10000n-1n).toString(2).length))throw Error('score mismatch');
 return [score,Number(k),Number(ms.toFixed(1))];
}
console.log('source,seed,old_score,old_k,old_ms,new_score,new_k,new_ms,diff');
for (const [i,[type,id,inp]] of rows.entries()){
 let a,b;
 if(i%2){b=check(candidate,inp);a=check(baseline,inp);}
 else{a=check(baseline,inp);b=check(candidate,inp);}
 const d=b[0]-a[0];tot[0]+=a[0];tot[1]+=b[0];tot[2]+=d>0;tot[3]+=d==0;tot[4]+=d<0;tot[5]=Math.max(tot[5],a[2]);tot[6]=Math.max(tot[6],b[2]);
 console.log([type,id,...a,...b,d].join(','));
}
console.error(tot);
go.free();o.free();
