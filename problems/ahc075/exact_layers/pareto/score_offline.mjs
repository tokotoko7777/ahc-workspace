import {readFileSync} from 'node:fs';
import {resolve,join} from 'node:path';
import {pathToFileURL} from 'node:url';
import {execFileSync} from 'node:child_process';
import {performance} from 'node:perf_hooks';

const [root]=process.argv.slice(2);
const {initSync,VisOption,Visualizer}=await import(pathToFileURL(resolve(root,'official.mjs')).href);
initSync({module:readFileSync(join(root,'official.wasm'))});
const opt=new VisOption();
function check(s,sol) {
 const value=sol.trim().split(/\s+/).map(BigInt);
 if(value.length!==61||!value.every(w=>1n<=w&&w<=1048576n))throw Error('illegal');
 const exact=BigInt(execFileSync(resolve(root,'count'),{input:sol+'\n',encoding:'utf8',timeout:5000}).trim());
 if(s!==exact)throw Error('non-exact: '+s);
 const v=new Visualizer('60 '+s+'\n',value[0]+'\n'+value.slice(1).join(' ')+'\n');
 opt.set_t(v.max_turn(opt));
 const r=v.render(opt);
 const m=r.svg.match(/<title>\s*Score:\s*([\d,]+)\s*<\/title>/);
 r.free();v.free();
 if(!m)throw Error('score parse');
 const score=+m[1].replaceAll(',','');
 const bits=(b)=>b===0n?0:b.toString(2).length;
 if(score!==260000-bits(value[0]**10000n-1n))throw Error('score mismatch');
 return {k:Number(value[0]),score};
}
const [file]=process.argv.slice(3);
const columns=readFileSync(file,'utf8').trim().split('\n').slice(1);
console.log("group,id,S,base_ms,compose_calls,pareto_mask,base_k,base_score,minW_k,minW_score,pareto_k,pareto_score");
for(const line of columns) {
 const [a,b,c,d,e,f,g,h,j]=line.split(',');
 const p=[g,h,j].flatMap(sol=>Object.values(check(BigInt(c),sol)));
 console.log([a,b,c,d,e,f,...p].join(','));
}
opt.free();
