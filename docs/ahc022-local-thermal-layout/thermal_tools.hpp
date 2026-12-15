// Included in the generated single-file AHC022 candidate.
// Exact integer observations from the rounded-and-clipped normal channel.
struct Levels {
  static constexpr int K=9;
  int k=2;
  array<int,K> t{};
  array<array<double,1001>,K> logp{},cdf{};
  array<array<double,K>,K> distance{};
  struct Roc { array<double,1001> ratio{},lo{},hi{}; };
  mutable array<array<unique_ptr<Roc>,K>,K> roc;
  void build(int delta,int s,bool multilevel){
    k=multilevel?9:2;
    for(auto& row:roc)for(auto& u:row)u.reset();
    for(int a=0;a<k;++a){
      t[a]=500+lround(delta*(2.0*a/(k-1)-1));
      for(int z=0;z<=1000;++z){
        logp[a][z]=rounded_clipped_normal_logmass(z,t[a],s,0,1000);
        cdf[a][z]=exp(logp[a][z])+(z?cdf[a][z-1]:0);
      }
      const double mass=cdf[a].back();
      for(double& v:cdf[a])v/=mass;
    }
    for(int a=0;a<k;++a)for(int b=0;b<a;++b){
      double bc=0;
      for(int z=0;z<=1000;++z)bc+=exp((logp[a][z]+logp[b][z])*.5);
      distance[a][b]=distance[b][a]=-log(clamp(bc,1e-240,1.0));
    }
  }
  // Sort the numerical likelihood ratios once. The 1e-280 floor in the
  // likelihood utility can make far-tail ratios tie or cease to be monotone.
  double wrong_one(int lo,int hi,double margin)const{
    const double p_hi=1/(1+exp(clamp(margin,-50.,50.))),p_lo=1-p_hi;
    if(!roc[lo][hi]){
      auto r=make_unique<Roc>();
      array<int,1001> idx;
      iota(idx.begin(),idx.end(),0);
      const auto lr=[&](int z){return logp[hi][z]-logp[lo][z];};
      sort(idx.begin(),idx.end(),[&](int a,int b){return pair(lr(a),a)<pair(lr(b),b);});
      double a=0,b=0;
      for(int i=0;i<=1000;++i){
        const int z=idx[i];
        a+=exp(logp[lo][z]);b+=exp(logp[hi][z]);
        r->ratio[i]=lr(z);r->lo[i]=a;r->hi[i]=b;
      }
      for(int i=0;i<=1000;++i)r->lo[i]/=a,r->hi[i]/=b;
      roc[lo][hi]=std::move(r);
    }
    const Roc& r=*roc[lo][hi];
    const int at=upper_bound(r.ratio.begin(),r.ratio.end(),margin)-r.ratio.begin()-1;
    return p_lo*(at<0?1:1-r.lo[at])+p_hi*(at<0?0:r.hi[at]);
  }
};
struct RepeatedChannel {
  static constexpr int R=96,W=8*R+1;
  using Hist=array<double,W>;
  struct Entry { array<Hist,3> lo{},hi{}; };
  array<array<unique_ptr<Entry>,Levels::K>,Levels::K> cache;
  const Levels& t;
  explicit RepeatedChannel(const Levels& levels):t(levels){}
  void build(int a,int b){
    auto& slot=cache[a][b];
    auto z=make_unique<Entry>();
    for(int x=0;x<=1000;++x){
      int bin=clamp(int(lround((t.logp[b][x]-t.logp[a][x])*8.)),-R,R)+4*R;
      z->lo[0][bin]+=exp(t.logp[a][x]);
      z->hi[0][bin]+=exp(t.logp[b][x]);
    }
    auto conv=[](const Hist& source,Hist& dest,int radius){
      const int m=4*R;
      for(int l=-radius;l<=radius;++l)if(source[l+m]>1e-16)
        for(int r=-radius;r<=radius;++r)if(source[r+m]>1e-16)
          dest[l+r+m]+=source[l+m]*source[r+m];
    };
    conv(z->lo[0],z->lo[1],R);conv(z->hi[0],z->hi[1],R);
    conv(z->lo[1],z->lo[2],2*R);conv(z->hi[1],z->hi[2],2*R);
    for(auto* v:{&z->lo,&z->hi})for(auto& h:*v){
      for(int i=1;i<W;++i)h[i]+=h[i-1];
      for(double& a:h)a/=h.back();
    }
    slot=std::move(z);
  }
  double wrong(int a,int b,double margin,int k){
    if(k==1)return t.wrong_one(a,b,margin);
    if(!cache[a][b])build(a,b);
    const auto& h=*cache[a][b];
    const double p=1/(1+exp(clamp(margin,-50.,50.)));
    const int bin=clamp(int(floor(margin*8+4*R)),0,W-1),index=k==2?1:2;
    return (1-p)*(1-h.lo[index][bin])+p*h.hi[index][bin];
  }
};
inline double two_assignment_score(long long denominator,double p_wrong) {
  // Within an isolated pair, the only wrong outcome has exactly 2
  // mismatched labels. The rest is provisionally fixed.
  const long long correct=(100000000000000LL+denominator-1)/denominator;
  const long long swapped=(64000000000000LL+denominator-1)/denominator;
  return correct-(correct-swapped)*p_wrong;
}
struct GeometryChange {
  int proposed=0,kept=0;
  long long local_delta=0;
  double old_nearest=0,new_nearest=0,similarity_debt=0;
};
GeometryChange shape_temperatures(int l,const vector<char>& fixed,
      const vector<vector<int>>& loc,const vector<pair<int,int>>& offset,
      const Levels& lv,vector<int>& temperature,Clock::time_point stop){
  const int n=loc.size(),d=offset.size(),m=l*l;
  vector<int> palette(m,-1),points;
  for(int p=0;p<m;++p)if(fixed[p]){
    palette[p]=temperature[p]<500?0:lv.k-1;
    points.push_back(p);
  }
  auto cell=[&](int y,int x){return ((y+l)%l)*l+((x+l)%l);};
  vector<array<int,4>> adjacent(m);
  for(int p=0;p<m;++p)
    adjacent[p]={cell(p/l+1,p%l),cell(p/l-1,p%l),cell(p/l,p%l+1),cell(p/l,p%l-1)};
  vector<vector<pair<int,int>>> rev(m);
  vector<double> price(d);
  for(int b=0;b<d;++b)price[b]=11.0/(10+abs(offset[b].first)+abs(offset[b].second));
  for(int i=0;i<n;++i)for(int b=0;b<d;++b)rev[loc[i][b]].emplace_back(i,b);
  vector<double> basis(n*n),curr(n*n),limit(n*n),weight(n*n),delta(n*n);
  vector<double> nearest(n,1e99);
  vector<int> mark(n*n),touched;
  const auto key=[&](int i,int j){return max(i,j)*n+min(i,j);};
  GeometryChange ret;
  for(int i=0;i<n;++i)for(int j=0;j<i;++j){
    const int e=key(i,j);
    for(int b=0;b<d;++b)basis[e]+=price[b]*lv.distance[palette[loc[i][b]]][palette[loc[j][b]]];
    nearest[i]=min(nearest[i],basis[e]);
    nearest[j]=min(nearest[j],basis[e]);
  }
  ret.old_nearest=*min_element(nearest.begin(),nearest.end());
  curr=basis;
  double debt=0;
  for(int i=0;i<n;++i)for(int j=0;j<i;++j){
    const int e=key(i,j);
    const double relative=basis[e]/max(1e-12,max(nearest[i],nearest[j]));
    weight[e]=exp(-3.5*max(0.0,relative-1));
    debt+=weight[e];
    limit[e]=basis[e]*(.58+.18*weight[e]);
  }
  const double debt0=debt;
  Rng rng{0x395ae728121dcfebULL};
  for(int round=1;round<=AHC022_LAYOUT_STEPS;++round){
    if((round&63)==0&&Clock::now()>=stop)break;
    const int p=points[rng.next()%points.size()], a=palette[p],t0=lv.t[a];
    int target=-1;long long dg=0;
    for(int b:{a-1,a+1}){
      if(b<0||b>=lv.k)continue;
      const long long t1=lv.t[b];
      long long diff=0;
      for(int q:adjacent[p]) {
        const long long u=temperature[q];
        diff+=(t1-u)*(t1-u)-(t0-u)*(t0-u);
      }
      if(diff<dg)dg=diff,target=b;
    }
    if(target<0)continue;
    ++ret.proposed;
    touched.clear();
    for(auto [i,b]:rev[p]){
      for(int j=0;j<n;++j)if(i!=j){
        const int e=key(i,j),u=palette[loc[j][b]];
        if(mark[e]!=round)mark[e]=round,delta[e]=0,touched.push_back(e);
        delta[e]+=price[b]*(lv.distance[target][u]-lv.distance[a][u]);
      }
    }
    double change=0;bool ok=true;
    for(int e:touched){
      const double newd=curr[e]+delta[e];
      if(newd+1e-12<limit[e]){ok=false;break;}
      const double ref=max(1e-12,basis[e]);
      change+=weight[e]*ref*(1/max(newd,1e-12)-1/max(curr[e],1e-12));
    }
    if(!ok||debt+change>1.20*debt0)continue;
    for(int e:touched)curr[e]+=delta[e];
    debt+=change;
    palette[p]=target;
    temperature[p]=lv.t[target];
    ret.local_delta+=dg;ret.kept++;
  }
  ret.new_nearest=1e99;
  for(int i=0;i<n;++i)for(int j=0;j<i;++j)ret.new_nearest=min(ret.new_nearest,curr[key(i,j)]);
  ret.similarity_debt=debt/max(debt0,1e-12);
  return ret;
}
