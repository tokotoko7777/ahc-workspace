let seed=170164677;
const rng=n=>{seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed%n};
let contacts=0, treeVertices=0,tight=0,openCases=0,noMargin=0,connected=0;
for(let k=0;k<900;k++){
  const n=7+rng(15), g=[];
  function add(u,v,w){
    if(u!==v&&!g.some(e=>(e.u===u&&e.v===v)||(e.u===v&&e.v===u)))g.push({u,v,w});
  }
  for(let i=0;i<n;i++)add(i,(i+1)%n,1+rng(35));
  for(let i=0;i<n*2;i++)add(rng(n),rng(n),1+rng(50));
  const s=rng(n), INF=1e9;
  function sp(no=-1,more=null){
    let d=Array(n).fill(INF), par=Array(n).fill(-1), pv=Array(n).fill(-1), done=Array(n).fill(false);
    d[s]=0;
    const edges=more?[...g,more]:g;
    for(let q=0;q<n;q++){
      let u=-1;for(let v=0;v<n;v++)if(!done[v]&&(u<0||d[v]<d[u]))u=v;
      if(u<0||d[u]===INF)break;
      done[u]=true;
      for(let i=0;i<edges.length;i++){
        if(i===no)continue;
        const e=edges[i];
        let v=e.u===u?e.v:e.v===u?e.u:-1;
        if(v>=0&&d[u]+e.w<d[v]){d[v]=d[u]+e.w;par[v]=i;pv[v]=u}
      }
    }
    return [d,par,pv];
  }
  const [d,pa,pv]=sp();
  const subtree=root=>Array.from({length:n},(_,i)=>{
    for(let v=i;v>=0;v=pv[v])if(v===root)return true;
    return false;
  });
  for(let i=0;i<n;i++)if(pa[i]>=0){
    const inside=subtree(i);let slack=INF;
    for(let q=0;q<g.length;q++){
      if(q===pa[i])continue;
      const {u,v,w}=g[q];
      if(inside[u]===inside[v])continue;
      const c=inside[v]?w+d[u]-d[v]:w+d[v]-d[u];
      if(c<0)throw Error("negative reduced cost");
      slack=Math.min(slack,c);
    }
    const [after]=sp(pa[i]);++contacts;
    let sum=0,count=0;
    for(let v=0;v<n;v++)if(inside[v]){
      ++count;sum+=after[v]-d[v];
      if(after[v]-d[v]<slack)throw Error("cut bound failed");
    }
    treeVertices+=count;tight+=sum===slack*count;noMargin+=slack===0;connected+=after.every(x=>x<INF);
  }
  for(let j=0;j<10;j++){
    let u=rng(n),v=rng(n),w=1+rng(20);
    if(u===v)continue;
    if(d[u]>d[v])[u,v]=[v,u];
    const slack=d[v]-d[u]-w;if(slack<=0)continue;
    const [after]=sp(-1,{u,v,w});const b=subtree(v);
    for(let k=0;k<n;k++)if(b[k]&&d[k]-after[k]<slack)throw Error("open bound failed");
    ++openCases;
  }
}
console.log(JSON.stringify({graphs:900,closing_edges:contacts,affected_vertex_tests:treeVertices,
  tight_sums:tight,zero_margin_cases:noMargin,connected_removals:connected,open_endpoint_bound_tests:openCases}));
