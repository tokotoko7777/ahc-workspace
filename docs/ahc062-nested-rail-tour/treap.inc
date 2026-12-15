  struct Summary{
    int size=0;std::int64_t mass=0,moment=0;
  };
  static Summary combine(Summary a,Summary b){
    return {a.size+b.size,a.mass+b.mass,a.moment+b.moment+a.size*b.mass};
  }
  Summary range(int t,int l,int r){
    if(l==r)return {};
    if(l==0&&r==count(t))return {count(t),sum(t),moment(t)};
    push(t);
    auto& x=nodes[t];int k=count(x.child[0]);
    if(r<=k)return range(x.child[0],l,r);
    if(l>k)return range(x.child[1],l-k-1,r-k-1);
    Summary a=l<k?range(x.child[0],l,k):Summary{};
    a=combine(a,{1,x.weight,0});
    if(r>k+1)a=combine(a,range(x.child[1],0,r-k-1));
    return a;
  }
  bool reverse_positive(int l,int r){
    if(r-l<=1)return false;
    const auto x=range(root,l,r);
    if((x.size-1)*x.mass<=2*x.moment)return false;
    return try_reverse(l,r,[](auto d){return d>0;});
  }
  struct Exchange{int l,m,r;bool rx,ry;};
  bool replace_positive(Exchange cut){
    const auto [l,m,r,rx,ry]=cut;
    const auto x=range(root,l,m),y=range(root,m,r);
    const auto flip=[](const Summary& a,bool yes){return yes?(a.size-1)*a.mass-a.moment:a.moment;};
    const auto before=x.moment+y.moment+x.size*y.mass;
    const auto after=flip(y,ry)+flip(x,rx)+y.size*x.mass;
    if(after<=before)return false;
    int a,b,c,d;
    split(root,l,a,b);
    split(b,m-l,b,c);
    split(c,r-m,c,d);
    if(rx)reverse_subtree(b);
    if(ry)reverse_subtree(c);
    root=join(join(a,c),join(b,d));
    return true;
  }
