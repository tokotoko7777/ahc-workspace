#pragma GCC optimize("O3")
#define main internal_solver_entry
#include "candidate.cpp"
#undef main
static Board board_identity(){Board a;iota(a.begin(),a.end(),0);return a;}
static void slow_swap(Board& b,Op p){
 auto old=b;int delta=(p.d=='H'?p.w/2:p.h/2);
 for(int y=0;y<p.h;++y)for(int x=0;x<p.w;++x){
    int ny=y,nx=x;
    if(p.d=='H')nx=(x+delta)%p.w;else ny=(y+delta)%p.h;
    b[(p.r+y)*N+p.c+x]=old[(p.r+ny)*N+p.c+nx];
 }
}
int main(){
 Problem p;
 for(auto& s:p.east)s=string(N-1,'0');
 for(auto& s:p.south)s=string(N,'0');
 for(int i=0;i<V;++i)for(int j=0;j<V;++j)p.gd[i][j]=p.md[i][j]=abs(i/N-j/N)+abs(i%N-j%N);
 Plans g(p);
 vector<Op> pieces;
 for(auto e:g.rect)if(e.op.h<=4&&e.op.w<=4)pieces.push_back(e.op);
 mt19937 rng(68121241);
 int lr=0,right=0,left=0,deltas=0;
 for(int i=0;i<400;++i){
   vector<Op> t;
   for(int j=0;j<100;++j)t.push_back(pieces[rng()%pieces.size()]);
   auto q=t,u=t;Fusion f(g),x(g);
   f.compact(q,8,Clock::time_point::max());
   x.compact_both(u,24,Clock::time_point::max());
   Board a=board_identity(),b=a,c=a;
   for(Op o:t)slow_swap(a,o);
   for(Op o:q)slow_swap(b,o);
   for(Op o:u)slow_swap(c,o);
   assert(a==b&&a==c);
   right+=f.fused;left+=x.fused;lr+=x.canceled;
   Board s=board_identity();shuffle(s.begin(),s.end(),rng);
   int bonus=7+i%20;
   auto pre=g.compute(s,bonus,0);
   auto total=[&](Board const& a){
       int z=0;for(int x=0;x<V;++x)z+=10*p.gd[x][a[x]]+(x==a[x]?0:bonus);return z;
   };
   int before=total(s);
   for(int j=0;j<64;++j){
      auto a=s;const int k=rng()%g.rect.size();auto o=g.rect[k];
      slow_swap(a,o.op);const auto& p=pre[o.plane];
      assert(p[o.a]+p[o.b]-p[o.c]-p[o.d]==before-total(a));++deltas;
   }
 }
 cout<<"trace_checks=400 step_delta_checks="<<deltas<<" right_merge="<<right<<" both_merge="<<left<<" both_canceled_pairs="<<lr<<"\n";
}
