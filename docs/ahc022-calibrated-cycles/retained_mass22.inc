// Add after cycle_mass22.inc. The user must supply a common MAP-normalized W.
// Floating point endpoints apply to the represented nonnegative input weights.
namespace cycle_mass22 {
struct Retained {
  bool valid=false;
  Real plain=0,corrected=0,enumerated_weight=0;
  int known=0;
};
static Retained retained(std::span<const Real> W,int n,
                         const std::vector<std::vector<int>>& relative){
  Retained r;
  if(n<=0||int(W.size())!=n*n||relative.empty())return r;
  auto d=det_endpoint(W,n,1.,true);
  if(!d)return r;
  auto down=[](Real x){return std::max<Real>(0,round_dir(x,false));};
  auto up=[](Real x){return round_dir(x,true);};
  std::set<std::vector<int>> seen,cycles;
  for(const auto& p:relative){
    if(int(p.size())!=n||!seen.insert(p).second)return {};
    std::vector<char> used(n);
    Real w=1;
    for(int i=0;i<n;++i){
      const int j=p[i];
      if(j<0||j>=n||used[j])return {};
      used[j]=1;
      if(i!=j)w=down(w*W[i*n+j]);
    }
    r.enumerated_weight=down(r.enumerated_weight+w);
    std::fill(used.begin(),used.end(),0);
    for(int i=0;i<n;++i)if(!used[i]){
      std::vector<int> c;
      for(int at=i;!used[at];at=p[at]){
        used[at]=1;
        c.push_back(at);
      }
      if(c.size()>1){
        std::rotate(c.begin(),std::min_element(c.begin(),c.end()),c.end());
        cycles.insert(std::move(c));
      }
    }
  }
  r.valid=true;
  r.plain=std::min<Real>(1,down(r.enumerated_weight* *d));
  r.corrected=r.plain;
  r.known=int(cycles.size());
  Real factor=1;
  for(const auto& c:cycles){
    Real w=1;
    const int m=int(c.size());
    for(int i=0;i<m;++i)w=down(w*W[c[i]*n+c[(i+1)%m]]);
    const Real f=up(1-down(w*w));
    if(!(f>0))return r;
    factor=up(factor*f);
  }
  if(factor>0)r.corrected=std::max(r.plain,
        std::min<Real>(1,down(r.enumerated_weight*down(*d/factor))));
  return r;
}
} // namespace cycle_mass22
