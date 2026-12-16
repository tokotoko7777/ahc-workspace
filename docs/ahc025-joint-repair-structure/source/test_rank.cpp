#include <bits/stdc++.h>
using namespace std;
struct Set {
    uint64_t low=0,high=0;
    auto operator<=>(const Set&)const=default;
    explicit operator bool()const{return low||high;}
    int size()const{return popcount(low)+popcount(high);}
    Set cut(Set x)const{return {low&~x.low,high&~x.high};}
    Set operator|(Set x)const{return {low|x.low,high|x.high};}
    bool contains(Set x)const{return x.cut(*this)==Set{};}
    void add(int i){if(i<64)low|=UINT64_C(1)<<i;else high|=UINT64_C(1)<<(i-64);}
    template<class F> void each(F f)const{
        for(auto m=low;m;m&=m-1)f(countr_zero(m));
        for(auto m=high;m;m&=m-1)f(64+countr_zero(m));
    }
    vector<int> items()const {
        vector<int> x;
        each([&](int i){x.push_back(i);});
        return x;
    }
    static Set one(int i){Set a;a.add(i);return a;}
    static Set from(span<const int> x){Set a;for(int i:x)a.add(i);return a;}
};


// https://github.com/tokotoko7777/ahc-workspace
#include <array>
#include <cassert>
// A bitset must offer .low, .high, .cut(), .contains(), .one() and .each().
// ge[a] represents a >= b; strict[a] removes equal items in either direction.
namespace ahc_two_rank {
template<class Bitset,int N=100> struct Index{
    std::array<Bitset,N> strict{},higher{};
    const std::array<Bitset,N>* weak=nullptr;
    void build(const std::array<Bitset,N>& ge,int n){
        weak=&ge;strict.fill(Bitset{});higher.fill(Bitset{});
        for(int a=0;a<n;++a)ge[a].each([&](int b){
            if(!ge[b].contains(Bitset::one(a))){strict[a].add(b);higher[b].add(a);}
        });
    }
    static bool any(Bitset a,Bitset b){return (a.low&b.low)||(a.high&b.high);}
    int infer(Bitset x,Bitset y,int nx,int ny)const{
        assert(weak&&nx>=1&&nx<=2&&ny>=1&&ny<=2);
        int a[2],b[2],i=0,j=0;
        x.each([&](int v){a[i++]=v;});y.each([&](int v){b[j++]=v;});
        if(ny==1&&any(higher[b[0]],x))return 1;
        if(nx==1&&any(higher[a[0]],y))return -1;
        if(nx==2&&ny==2){
            const auto& u=strict[a[0]]; const auto& v=strict[a[1]];
            if(any(u,y)&&any(v,y)&&(u|v).contains(y))return 1;
            const auto& p=strict[b[0]]; const auto& q=strict[b[1]];
            if(any(p,x)&&any(q,x)&&(p|q).contains(x))return -1;
        }
        if(nx==1&&ny==1&&(*weak)[a[0]].contains(y)&&(*weak)[b[0]].contains(x))return 0;
        return 2;
    }
};
}

int main(){
 mt19937 r(74876116);
 int cnt=0;
 for(int g=0;g<1100;++g){
  array<Set,100> ge;
  int n=80+r()%21;
  int cls[100];for(int i=0;i<n;++i)cls[i]=r()%40;
  int R[40];for(int i=0;i<40;++i)R[i]=i;
  int ord[40];iota(ord,ord+40,0);shuffle(ord,ord+40,r);
  for(int i=0;i<n;++i)for(int j=0;j<n;++j)
   if(cls[i]==cls[j]||(ord[cls[i]]>ord[cls[j]]&&r()%6==0))ge[i].add(j);
  for(int j=0;j<n;++j)for(int i=0;i<n;++i)if(ge[i].contains(Set::one(j)))ge[i]=ge[i]|ge[j];
  ahc_two_rank::Index<Set,100> f;f.build(ge,n);
  for(int t=0;t<430;++t){
   int a[2],b[2],nx=1+r()%2,ny=1+r()%2;
   Set x,y,all;
   for(int i=0;i<nx;++i){int j;do{j=r()%n;}while(all.contains(Set::one(j)));x.add(j);all.add(j);a[i]=j;}
   for(int i=0;i<ny;++i){int j;do{j=r()%n;}while(all.contains(Set::one(j)));y.add(j);all.add(j);b[i]=j;}
   auto weak=[&](int a,int c){return ge[a].contains(Set::one(c));};
   auto gt=[&](int a,int c){return weak(a,c)&&!weak(c,a);};
   auto yes=[&](int* l,int i,int* r,int j){
      if(i<j)return false;
      if(j==1){for(int k=0;k<i;++k)if(gt(l[k],r[0]))return true;return false;}
      return (gt(l[0],r[0])&&gt(l[1],r[1]))||(gt(l[1],r[0])&&gt(l[0],r[1]));
   };
   int want=yes(a,nx,b,ny)?1:yes(b,ny,a,nx)?-1:nx==1&&ny==1&&weak(a[0],b[0])&&weak(b[0],a[0])?0:2;
   assert(f.infer(x,y,nx,ny)==want);++cnt;
  }
 }
 cout<<cnt<<" exact ordinal bipartite matching queries\n";
}
