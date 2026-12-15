// Optional smooth toroidal field (independent placement ablation).
struct FieldOutcome {
  bool selected=false;
  long long before=0,after=0;
  double queries_before=0,queries_after=0;
  int id=-1;
};
FieldOutcome spectral_field(int l,const vector<vector<int>>& loc,const vector<pair<int,int>>& offsets,
      const Levels& lv,vector<int>& grid,Clock::time_point limit){
  // All case-dependent quantities below are public (positions, noise level / amplitude).
  const int n=loc.size(),d=offsets.size();
  auto energy=[&](const vector<int>& x){
    long long s=0;
    for(int i=0;i<l;++i)for(int j=0;j<l;++j){
      const long long a=x[i*l+j]-x[((i+1)%l)*l+j],b=x[i*l+j]-x[i*l+(j+1)%l];
      s+=a*a+b*b;
    }
    return s;
  };
  vector<int> old(l*l),candidate(l*l),level(l*l);
  for(int q=0;q<l*l;++q)old[q]=grid[q]<500?0:lv.k-1;
  vector<double> penalty(d);
  for(int b=0;b<d;++b)penalty[b]=11.0/(10+abs(offsets[b].first)+abs(offsets[b].second));
  auto evaluate=[&](const vector<int>& x){
    vector<double> near(n,1e99),near_max(n,1e99);
    for(int i=0;i<n;++i)for(int j=0;j<i;++j){
      double sum=0,high=0;
      for(int b=0;b<d;++b){
        const double v=lv.distance[x[loc[i][b]]][x[loc[j][b]]]*penalty[b];
        sum+=v;high=max(high,v);
      }
      near[i]=min(near[i],sum);near[j]=min(near[j],sum);
      near_max[i]=min(near_max[i],high);near_max[j]=min(near_max[j],high);
    }
    double debt=0;
    for(int i=0;i<n;++i)debt+=5/max(1e-8,.55*near[i]/d+.45*near_max[i]);
    return pair(debt,*min_element(near.begin(),near.end()));
  };
  const auto [base_pred,base_margin]=evaluate(old);
  FieldOutcome out;
  out.before=out.after=energy(grid);
  out.queries_before=out.queries_after=base_pred;
  double best=out.before+1180*base_pred;
  Rng rng{0xc8ba23954a730a5eULL};
  array<array<double,50>,50> trig{};
  for(int u=0;u<l;++u)for(int x=0;x<l;++x)
    trig[u][x]=sin((u+x)*2*numbers::pi/l);
  const int band=max(1,l/7);
  for(int t=0;t<48&&Clock::now()<limit;++t){
    constexpr int P=4;
    array<int,P> fy{},fx{},phase{};
    const int spread=max(2,band+t%3);
    for(int h=0;h<P;++h){
      do{
        fy[h]=int(rng.next()%(2*spread+1))-spread;
        fx[h]=int(rng.next()%(2*spread+1))-spread;
      }while(!fy[h]&&!fx[h]);
      phase[h]=rng.next()%l;
    }
    for(int q=0;q<l*l;++q){
      const int y=q/l,x=q%l;
      double v=0;
      for(int h=0;h<P;++h){
        const int k=((y*fy[h]+x*fx[h])%l+l)%l;
        v+=trig[k][phase[h]]*(h==0?.31:h==1?.27:h==2?.23:.19);
      }
      double adjust=t%6<3?1.35:t%6<5?1.65:2.0;
      const int u=clamp(int(lround((v*adjust+1)*(lv.k-1)*.5)),0,lv.k-1);
      level[q]=u;
      candidate[q]=lv.t[u];
    }
    const long long e=energy(candidate);
    if(e>out.before*.78)continue;
    const auto [est,margin]=evaluate(level);
    if(est>min(1.55*base_pred,6700.)||margin<.50*base_margin)continue;
    if(e+1180*est<best){
      best=e+1180*est;grid=candidate;
      out.selected=true;out.after=e;out.queries_after=est;out.id=t;
    }
  }
  return out;
}
