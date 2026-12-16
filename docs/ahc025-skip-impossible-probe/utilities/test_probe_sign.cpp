#define AHC025_CERT_TEST
#include "engine.cpp"
using namespace forest025;
int main(){
  std::mt19937 rng(120627);
  int compared=0,certified=0;
  for(int i=0;i<60000;++i){
    const int n=2+rng()%99;
    std::vector<int> w(n);
    Set h,l,x,y;
    for(int j=0;j<n;++j){
      w[j]=1+rng()%1000;
      if(rng()&1){h.add(j);if(rng()&1)x.add(j);}
      else {l.add(j);if(rng()&1)y.add(j);}
    }
    auto mass=[&](Set s){long long k=0;s.each([&](int j){k+=w[j];});return k;};
    auto sign=[](long long x){return (x>0)-(x<0);};
    const probe25::Expr r=probe25::form(x,y);
    const Set a=h.cut(x),b=l.cut(y);
    const probe25::Expr s=probe25::form(a,b),o=probe25::form(h,l);
    auto test=[&](auto p,Set x,Set y){assert(p.dir*sign(mass(p.edge.l)-mass(p.edge.r))==sign(mass(x)-mass(y)));++compared;};
    test(r,x,y);test(s,a,b);test(o,h,l);
    const auto t=mass(x)-mass(y),c=mass(a)-mass(b);
    if(sign(t)&&sign(t)==sign(c)){
        auto old=mass(h)-mass(l),now=mass(a|y)-mass(b|x);
        assert(abs(now)<abs(old));++certified;
    }
  }
  std::cout<<compared<<" expression sign matches, "<<certified<<" strict improvements\n";
}
