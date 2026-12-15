#define main solver_main
#include "candidate.cpp"
#undef main
int main(){
  int count1=0,count2=0,count3=0,count4=0;
  for(int n=1;n<=12;++n){
    for(int a=0;a<n;++a)for(int b=0;b<n;++b)for(int c=0;c<n;++c){
      int best=100000;
      auto f=leg(c,n);
      for(int u=f.lo;u<=f.hi;++u){
        auto g=leg(u,n);int z=100000;
        for(int v=g.lo;v<=g.hi;++v)z=min(z,abs(2*c-u-v)+abs(2*u-v-b));
        assert(z==abs(2*c+b-3*u));
        auto hit=reuse_v(u,c,b,n);
        for(int v=g.lo;v<=g.hi;++v)
          assert((hit.lo<=v&&v<=hit.hi)==(abs(2*c-u-v)+abs(2*u-v-b)==z));
        best=min(best,z+abs(a-u));++count1;
      }
      assert(best==reuse_axis(a,b,c,n));
      for(int v=0;v<n;++v){
        int target=Problem::INF_COORD;
        for(int u=f.lo;u<=f.hi;++u){
          if(2*u-v<0||2*u-v>=n)continue;
          target=min(target,abs(a-u)+abs(2*c-u-v)+abs(2*u-v-b));
        }
        assert(Problem::reuse_pinned(a,b,c,v,n).first==target);
        ++count2;
      }
    }
  }
  for(int n=1;n<=9;++n)for(int a=0;a<n;++a)for(int b=0;b<n;++b)
    for(int c=0;c<n;++c)for(int d=0;d<n;++d){
      int best=100000;
      auto f=leg(c,n),g=leg(d,n);
      for(int u=f.lo;u<=f.hi;++u){
        auto hi=diff_v(u,c,d,b,n);
        for(int v=g.lo;v<=g.hi;++v){
          const int margin=abs(2*c-u-v)+abs(2*d-v-b);
          assert((hi.lo<=v&&v<=hi.hi)==(margin==abs(2*c-2*d+b-u)));
          best=min(best,abs(a-u)+margin);
        }
      }
      assert(best==diff_axis(a,b,c,d,n));
      ++count3;
    }
  mt19937 rng(733167);
  for(int trial=0;trial<6000;++trial){
    int a=rng()%N,b=rng()%N,c=rng()%N,j=2+rng()%4;
    auto f=chain_u(c,j);
    int best=100000;
    for(int u=0;u<N;++u){
      int center=c,at=u;
      bool yes=true;
      for(int k=0;k<j;++k){
        int next=2*center-at;center=at;at=next;
        if(at<0||at>=N){yes=false;break;}
      }
      assert(yes==(f.lo<=u&&u<=f.hi));
      if(yes){
        assert(at==c+factor(j)*(u-c));
        best=min(best,abs(a-u)+abs(at-b));
      }
    }
    auto [l,h]=chain_opts(c,b,j);
    assert(best==min(abs(a-l)+chain_axis(b,l,c,j),abs(a-h)+chain_axis(b,h,c,j)));
    ++count4;
  }
  for(int trial=0;trial<4000;++trial){
    int a=rng()%N,b=rng()%N;
    array<int,N> old{},out;
    array<uint8_t,N> traceback;
    for(auto& d:old)d=rng()%4?int(rng()%180):Problem::INF_COORD;
    Problem::one_sweep(old,out,traceback,a,b);
    for(int v=0;v<N;++v){
      int best=Problem::INF_COORD;
      for(int c=0;c<N;++c)if(2*c-v>=0&&2*c-v<N)
        best=min(best,old[c]+abs(2*c-v-b)+abs(a-v));
      assert(best==out[v]);
      if(best<Problem::INF_COORD){
        int c=traceback[v];
        assert(2*c-v>=0&&2*c-v<N&&old[c]+abs(2*c-v-b)+abs(a-v)==best);
      }
    }
  }
  cout<<"reuse_axis_launches="<<count1<<" pinned="<<count2<<" distinct_with_walk="<<count3
      <<" chains="<<count4<<" matched_sweep_states="<<4000*N<<'\n';
}

