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
const [files,solver,limit='384']=process.argv.slice(3);
const lines=readFileSync(files,'utf8').trim().split('\n').slice(1);
function run(s,mode) {
 const before=performance.now();
 const row=execFileSync(resolve(solver),[mode,limit],{input:'60 '+s+'\n',encoding:'utf8',timeout:1500}).trim().split(',');
 const ms=performance.now()-before;
 const ans=check(s,row.pop());
 const [base_k,proposals,hits,hash,kept,installed,joins,internal,search]=row;
 if(ans.k>+base_k)throw Error('did not retain fallback');
 return {base_k,proposals,hits,hash,kept,installed,joins,internal,search,ms:ms.toFixed(3),...ans};
}
console.log(['group','id','S',...['minsum','front'].flatMap(p=>['base_k','proposals','hits','hash','kept','installed','joins','internal','search','ms','k','score'].map(k=>p+'_'+k)),'equal_proposals'].join(','));
for(const [i,line] of lines.entries()) {
 const [group,id,z]=line.split(' ');
 const s=BigInt(z);
 let a,b;
 if(i%2){b=run(s,'front');a=run(s,'minsum');}
 else {a=run(s,'minsum');b=run(s,'front');}
 if(a.base_k!==b.base_k)throw Error('different original selection');
 let equal=a.hash===b.hash&&a.proposals===b.proposals&&a.hits===b.hits;
 if(equal&&a.k<b.k)throw Error('no proof of safe dominance');
 console.log([group,id,z,...Object.values(a),...Object.values(b),+equal].join(','));
}
opt.free();
