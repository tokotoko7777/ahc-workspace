import {readFileSync, readdirSync} from 'node:fs';
import {resolve,join} from 'node:path';
import {pathToFileURL} from 'node:url';

const [root,start='75864000',freshCases='100',distCases='100']=process.argv.slice(2);
const {initSync,GenOption,gen}=await import(pathToFileURL(resolve(root,'official.mjs')).href);
initSync({module:readFileSync(join(root,'official.wasm'))});
const files=readdirSync(join(root,'tools/in')).sort().filter(f=>f.endsWith('.txt')).slice(0,+distCases);
const g=new GenOption();
console.log(files.length + +freshCases);
for (const [i,file] of files.entries()) {
 const s=readFileSync(join(root,'tools/in',file),'utf8').trim();
 if(gen(String(i),g).trim()!==s) throw Error('distributed gen disagreement on '+i);
 console.log('dist',i,s.split(/\s+/)[1]);
}
for(let i=0;i<+freshCases;++i) {
 const id=+start+i;
 console.log('fresh',id,gen(String(id),g).trim().split(/\s+/)[1]);
}
g.free();

