#pragma once
#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <span>
#include <vector>
namespace cycle_mass22 {
using Real=long double;
struct Bounds { bool valid=false; Real any_error=1,score_factor_loss=1; };
static Real round_dir(Real x,bool greater){
  const Real inf=std::numeric_limits<Real>::infinity();
  return std::nextafter(x,greater?inf:-inf);
}
static std::optional<Real> det_endpoint(std::span<const Real> W,int n,Real t,bool upW){
  if(n<=0 || W.size()!=std::size_t(n)*n || !(t>=0 && t<=1))return std::nullopt;
  std::vector<Real> a(W.begin(),W.end());
  for(int i=0;i<n;++i)for(int j=0;j<n;++j){
    Real& v=a[i*n+j];
    if(!std::isfinite(v) || v<0 || (i==j && v!=0))return std::nullopt;
    if(v!=0 && t!=1)v=std::max<Real>(0,round_dir(v*t,upW));
  }
  Real product=1;
  for(int k=0;k<n;++k){
    const Real pivot=round_dir(1-a[k*n+k],!upW);
    if(!(pivot>1e-9L))return std::nullopt;
    product=std::max<Real>(0,round_dir(product*pivot,!upW));
    for(int i=k+1;i<n;++i){
      if(a[i*n+k]==0)continue;
      for(int j=k+1;j<n;++j)if(a[k*n+j]!=0){
        Real v=std::max<Real>(0,round_dir(a[i*n+k]*a[k*n+j],upW));
        v=std::max<Real>(0,round_dir(v/pivot,upW));
        a[i*n+j]=std::max<Real>(0,round_dir(a[i*n+j]+v,upW));
      }
    }
  }
  if(!std::isfinite(product))return std::nullopt;
  return product;
}
static Bounds upper(std::span<const Real> W,int n){
  const auto a=det_endpoint(W,n,1,true);
  if(!a)return {};
  const auto b=det_endpoint(W,n,round_dir(4.L/5.L,false),false);
  if(!b || !(*b>0))return {};
  Real any=round_dir(1-*a,true);
  Real loss=round_dir(1-round_dir(*a/ *b,false),true);
  return {true,std::clamp<Real>(any,0,1),std::clamp<Real>(loss,0,1)};
}
static std::optional<Real> logdet_fast(std::span<const Real> W,int n,Real t){
  if(n<=0 || W.size()!=std::size_t(n)*n)return {};
  std::vector<Real> a(W.begin(),W.end());
  for(auto& x:a)x*=t;
  for(auto v:a)if(!(v>=0 && std::isfinite(v)))return {};
  Real ans=0;
  for(int k=0;k<n;++k){
    const Real z=a[k*n+k],p=1-z;
    if(!(p>1e-9L))return std::nullopt;
    ans+=std::log1p(-z);
    for(int i=k+1;i<n;++i){
      const Real q=a[i*n+k]/p;
      if(q!=0)for(int j=k+1;j<n;++j)a[i*n+j]+=q*a[k*n+j];
    }
  }
  return ans;
}
static Bounds fast_for_diagnostic(std::span<const Real> W,int n){
  if(n<=0 || W.size()!=std::size_t(n)*n)return {};
  for(int i=0;i<n;++i)if(W[i*n+i]!=0)return {};
  const auto l=logdet_fast(W,n,1);
  if(!l)return {};
  const auto t=logdet_fast(W,n,4.L/5.L);
  if(!t)return {};
  return {true,std::clamp<Real>(-std::expm1(*l),0,1),std::clamp<Real>(-std::expm1(*l-*t),0,1)};
}
}
