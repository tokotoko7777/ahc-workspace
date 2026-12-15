let s=0x17abc076;
function rnd(n){s^=s<<13;s^=s>>>17;s^=s<<5;return (s>>>0)%n}
let cases=0,vertices=0,refused=0,noncompetitive=0;
for(let i=0;i<1100;i++){
  const n=8+rnd(18), g=[], keys=new Set(), inf=1e8;
  function add(a,b,w){
    if(a>b)[a,b]=[b,a];
    const key=a*n+b;
    if(a===b||keys.has(key))return;
    keys.add(key);g.push({a,b,w});
  }
  for(let v=0;v<n;v++)add(v,(v+1)%n,1+rnd(45));
  for(let j=0;j<n*2;j++)add(rnd(n),rnd(n),1+rnd(90));
  const root=rnd(n);
  function solve(skip=-1,extra=null){
    const ds=Array(n).fill(inf),p=Array(n).fill(-1),pe=Array(n).fill(-1),mark=Array(n).fill(0);
    ds[root]=0;const gr=extra?[...g,extra]:g;
    for(let q=0;q<n;q++){
      let u=-1;
      for(let v=0;v<n;v++)if(!mark[v]&&(u<0||ds[v]<ds[u]))u=v;
      if(u<0||ds[u]===inf)break;
      mark[u]=1;
      for(let j=0;j<gr.length;j++)if(j!==skip){
        const e=gr[j],v=e.a===u?e.b:e.b===u?e.a:-1;
        if(v>=0&&ds[v]>ds[u]+e.w){ds[v]=ds[u]+e.w;p[v]=u;pe[v]=j}
      }
    }
    return [ds,p,pe];
  }
  const [d,par,pe]=solve();
  for(let j=0;j<12;j++){
    const a=rnd(n),b=rnd(n);if(a===b)continue;
    const o={a,b,w:1+rnd(65)};
    const v=(root+1+rnd(n-1))%n,close=pe[v];
    if(close<0)throw Error("bad tree");
    const U=Array.from({length:n},(_,x)=>{for(let z=x;z>=0;z=par[z])if(z===v)return true;return false});
    let min=inf;
    for(let id=0;id<g.length;id++){
      const x=g[id];
      if(id===close||U[x.a]===U[x.b])continue;
      const slack=U[x.a]?x.w+d[x.b]-d[x.a]:x.w+d[x.a]-d[x.b];
      if(slack<0)throw Error("negative existing edge");
      min=Math.min(min,slack);
    }
    const neg=Math.max(0,Math.abs(d[a]-d[b])-o.w);
    let bound=min-neg;
    if(U[a]!==U[b])bound=Math.min(bound,U[a]?o.w+d[b]-d[a]:o.w+d[a]-d[b]);
    const [after]=solve(close,o);
    let total=0,lower=0;
    for(let y=0;y<n;y++){
      const v=after[y]-d[y],w=U[y]?bound:-neg;
      if(v<w)throw Error(JSON.stringify({actual:v,bound:w,n,y}));
      total+=v;lower+=w;++vertices;
    }
    ++cases;noncompetitive+=total>0;refused+=lower>0;
  }
}
console.log(JSON.stringify({test_cases:cases,vertices,exact_score_worsening:noncompetitive,certified_worsening_from_bound:refused}));
