#define AHC018_NO_MAIN
#include "conditional_power.cpp"

int main(){
  mt19937 rng(87442439U);
  int optimized=0,concrete=0;
  conditional_power::Optimizer opt;
  auto check=[&](int hi,int low,int c){
    vector<int64_t> ref(hi+1);
    vector<int> action(hi+1);
    for(int a=hi-1;a>=low;--a){
      ref[a]=LLONG_MAX;
      for(int b=a+1;b<=hi;++b){
        int64_t v=int64_t(opt.survival[a])*(c+b-a)+ref[b];
        if(v<ref[a])ref[a]=v,action[a]=b;
      }
    }
    opt.optimize(hi,low,c);
    for(int a=low;a<hi;++a){
      assert(opt.F[a]==ref[a] && opt.next[a]==action[a]);
      ++optimized;
    }
    int64_t replay=0;
    for(int h=low+1;h<=hi;++h){
      int previous=low,spent=0;
      while(previous<h){
        int b=opt.next[previous];
        assert(b>previous && b<=hi);
        spent+=c+b-previous; previous=b;
      }
      replay += int64_t(opt.survival[h-1]-opt.survival[h])*spent;
      ++concrete;
    }
    assert(replay==ref[low]);
  };
  for(int t=0;t<2400;++t){
    int n=2+rng()%100, low=rng()%n, mass=0;
    opt.survival[n]=0;
    for(int i=n-1;i>=0;--i){
      mass+=(rng()%3==0 ? rng()%1000 : rng()%2);
      opt.survival[i]=mass;
    }
    check(n,low,1<<(rng()%8));
  }
  for(int i=0;i<60;++i){
    int c=(1<<(rng()%8)),side=4+rng()%4;
    vector<conditional_power::Bracket> b(side*side);
    for(auto& x:b){
      int p=int(rng()%5100)-50,w=1+rng()%340;
      if(p>9&&p+w<=5000&&rng()%3!=0)x={p,p+w};
    }
    auto f=conditional_power::feature(b,int(rng()%b.size()),[&](int p,int l,int d){
      int y=p/side+l*Ys[d],x=p%side+l*Xs[d];
      return (0<=y&&y<side&&0<=x&&x<side)?y*side+x:-1;
    });
    int low=i<2?0:rng()%5000;
    opt.distribution(c,f,low);
    for(int a=low;a<5000;++a)assert(opt.survival[a]>=opt.survival[a+1]);
    assert(opt.survival[5000]==0);
    check(5000,low,c);
  }
  // H=80 certainly, of which an earlier paid amount of 37 is already sunk: one shot 43.
  for(int i=0;i<80;++i)opt.survival[i]=10000;
  opt.survival[80]=0; opt.optimize(80,37,16);
  assert(opt.next[37]==80 && opt.F[37]==590000);
  cout<<"PASS: "<<optimized<<" hull/naive states and "<<concrete
      <<" true-hardness policy outcomes; randomized flat survival regions and paid starts"<<endl;
}
