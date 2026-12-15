// Independent bounded tests for exact-strip, chain and brick-set crossover,
// plus a fixed-work check of the beam and the all-column sensitivity kernel.
#define main solver_entry_point
#include "candidate.cpp"
#undef main
using M=Mask;
static mt19937 r(71330718);
static Solver make_problem(int w,int h){
  Solver s;s.W=w;s.H=h;s.full=(M(1)<<w)-1;s.holes.assign(h,0);
  for(int i=0;i<5;++i)s.costs[i]=i?4*i+1+r()%6:5;
  s.started=chrono::steady_clock::now();return s;
}
static vector<Row> random_plan(const Solver& s){
  vector<Row> rows(s.H);
  for(int y=0;y<s.H;++y){
    M support=y?rows[y-1].covered():s.full;
    for(int x=0;x<s.W;){
      vector<int> cand;
      for(int t=0;t<5&&x+2*t<s.W;++t)if(support>>(x+t)&1)cand.push_back(t);
      if(cand.empty()||r()%5==0){++x;continue;}
      int t=cand[r()%cand.size()];s.install(rows[y],x,t,s.costs[t]);x+=2*t+1;
    }
  }
  return rows;
}
static bool legal(const Solver& s,const vector<Row>& rows){
  M below=s.full;
  for(int y=0;y<s.H;++y){
    M cov=0,centers=0;
    int price=0;
    for(int t=0;t<5;++t)for(M v=rows[y].starts[t];v;v&=v-1){
      int x=countr_zero(v);M m=Solver::brick_mask(x,t);
      if((cov&m)||(m&~s.full)||!(below>>(x+t)&1))return false;
      cov|=m;centers|=M(1)<<(x+t);price+=s.costs[t];
    }
    if((s.holes[y]&~cov)||centers!=rows[y].centers||price!=rows[y].cost)return false;
    below=cov;
  }
  return true;
}
static void mark(Solver& s,const vector<Row>& a,const vector<Row>* b=nullptr){
  for(int y=0;y<s.H;++y){
    M cells=a[y].covered();
    if(b)cells&=(*b)[y].covered();
    s.holes[y]=cells&r();
  }
}
struct Opt{M mask,mid;int value;};
static int brute_strip(const Solver& s,const vector<Row>& a,int lo,int hi,int w,
                       const vector<int>& start,int ban_row=-1,int bx=0,int bt=0){
  vector<vector<Opt>> ops(hi-lo+1);
  for(int y=lo;y<=hi;++y){
    M fixed=0,mid=0;int price=0,x0=start[y-lo];
    for(int ty=0;ty<5;++ty)for(M it=a[y].starts[ty];it;it&=it-1){
      int x=countr_zero(it);
      if(x>=x0&&x+2*ty<x0+w)continue;
      fixed|=Solver::brick_mask(x,ty);mid|=M(1)<<(x+ty);price+=s.costs[ty];
    }
    auto f=[&](auto&& self,int x,M mask,M mid,int value)->void{
      if(x==x0+w){
        if((mask&s.holes[y])==s.holes[y])ops[y-lo].push_back({mask,mid,value});
        return;
      }
      self(self,x+1,mask,mid,value);
      for(int t=0;t<5&&x+2*t<x0+w;++t){
        if(y-lo==ban_row&&x-x0==bx&&t==bt)continue;
        M b=Solver::brick_mask(x,t);
        if(!(mask&b))self(self,x+2*t+1,mask|b,mid|(M(1)<<(x+t)),value+s.costs[t]);
      }
    };
    f(f,x0,fixed,mid,price);
  }
  constexpr int BIG=100000;
  vector<vector<int>> memo(hi-lo+1,vector<int>(1<<s.W,-1));
  const auto bound=lo?a[lo-1].covered():s.full;
  auto f=[&](auto&& self,int y,M need)->int{
    int& z=memo[y-lo][need];if(z>=0)return z;z=BIG;
    for(auto o:ops[y-lo])if((o.mask&need)==need){
      if(y==lo){if((o.mid&~bound)==0)z=min(z,o.value);}
      else z=min(z,o.value+self(self,y-1,o.mid));
    }
    return z;
  };
  int out=f(f,hi,hi+1<s.H?a[hi+1].centers:0);
  if(out>=BIG)return BIG;
  for(int y=0;y<s.H;++y)if(y<lo||y>hi)out+=a[y].cost;
  return out;
}
static int brute_chain(const Solver& s,vector<Row> a,const vector<Solver::ChainBrick>& rm){
  auto top=rm.front();
  M must=(s.holes[top.y]|(top.y+1<s.H?a[top.y+1].centers:0))&Solver::brick_mask(top.x,top.ty);
  for(auto p:rm)s.uninstall(a[p.y],p.x,p.ty,s.costs[p.ty]);
  if(!must)return s.total_cost(a);
  vector<vector<int>> costs(s.H,vector<int>(s.W,-1));
  const int BIG=100000;
  auto f=[&](auto&& self,int y,int req)->int{
    if(y<0||((a[y].covered()>>req)&1))return 0;
    int& z=costs[y][req];if(z>=0)return z;
    z=BIG;
    for(int t=0;t<5;++t)for(int x=0;x+2*t<s.W;++x){
      M mask=Solver::brick_mask(x,t);
      if((mask>>req&1)&&!(mask&a[y].covered()))z=min(z,s.costs[t]+self(self,y-1,x+t));
    }
    return z;
  };
  int best=BIG;
  for(int t=0;t<5;++t)for(int x=0;x+2*t<s.W;++x){
    M mask=Solver::brick_mask(x,t);
    if((must&mask)==must&&!(mask&a[top.y].covered()))best=min(best,s.costs[t]+f(f,top.y-1,x+t));
  }
  return s.total_cost(a)+best;
}
static void diff(){
  int ns=0,nc=0,nm=0,nminus=0,nforced=0,nfail=0;
  for(int z=0;z<600;++z){
    Solver s=make_problem(3+r()%5,2+r()%5);
    auto a=random_plan(s),b=random_plan(s);
    mark(s,a);
    assert(legal(s,a));
    int lo=r()%s.H,hi=lo+r()%(s.H-lo),w=1+r()%s.W;
    vector<int> xs(hi-lo+1);
    for(int& x:xs)x=r()%(s.W-w+1);
    int ban_row=-1,bx=0,bt=0;
    if(z%3==0){
      int i=r()%xs.size();
      for(int t=0;t<5;++t)if(2*t<w){
        M opt=a[lo+i].starts[t]&(((M(1)<<(w-2*t))-1)<<xs[i]);
        if(opt){ban_row=i;bx=countr_zero(opt)-xs[i];bt=t;}
      }
    }
    int best=brute_strip(s,a,lo,hi,w,xs,ban_row,bx,bt);
    auto out=a;
    auto run=s.strip_rebuild(out,lo,hi,w,xs,100,true,ban_row,bx,bt);
    assert(run.done==(best<100000));
    if(!run.done)++nfail;
    else{
      assert(legal(s,out)&&s.total_cost(out)==best);++ns;
      if(ban_row>=0){
        ++nforced;
        assert(!(out[lo+ban_row].starts[bt]>>(xs[ban_row]+bx)&1));
      }
    }
    for(int y=s.H-1;y>=0;--y)if(a[y].covered()){
      auto pick=s.covering(a[y],y,countr_zero(a[y].covered()));
      auto chain=s.exclusive(a,pick);
      auto out=a;
      assert(s.replace_chain(out,chain,100,r()%3));
      assert(legal(s,out)&&s.total_cost(out)==brute_chain(s,a,chain));++nc;
      break;
    }
    mark(s,a,&b);
    vector<array<int,3>> differing;
    vector<Row> fixed(s.H);
    for(int y=0;y<s.H;++y)for(int t=0;t<5;++t){
      for(M x=a[y].starts[t]&b[y].starts[t];x;x&=x-1)s.install(fixed[y],countr_zero(x),t,s.costs[t]);
      for(M x=a[y].starts[t]^b[y].starts[t];x;x&=x-1)differing.push_back({y,int(countr_zero(x)),t});
    }
    if(differing.size()<=13){
      auto [m,mc]=s.merge_routes(a,b,100,36);
      assert(legal(s,m));
      int optimum=min(s.total_cost(a),s.total_cost(b));
      for(M bits=0;bits<(M(1)<<differing.size());++bits){
        auto cand=fixed;
        for(M it=bits;it;it&=it-1){auto q=differing[countr_zero(it)];s.install(cand[q[0]],q[1],q[2],s.costs[q[2]]);}
        if(legal(s,cand))optimum=min(optimum,s.total_cost(cand));
      }
      assert(mc==optimum);
      if(mc<min(s.total_cost(a),s.total_cost(b)))++nminus;
      ++nm;
    }
  }
  cout<<"strip_feasible="<<ns<<" forced_different="<<nforced<<" strip_infeasible="<<nfail
      <<" chain_exact="<<nc<<" crossover_exact="<<nm<<" crossover_strict="<<nminus<<'\n';
}
static void check_stack(){
  for(int z=0;z<300;++z){
    Solver s=make_problem(3+r()%5,3+r()%3);
    auto rows=random_plan(s);mark(s,rows);
    int y=2+r()%(s.H-2);
    const int ans=brute_strip(s,rows,y-2,y,s.W,{0,0,0});
    Solver::StackKernel kernel(s.costs);
    s.stack_patch(rows,y,kernel);
    assert(legal(s,rows)&&s.total_cost(rows)==ans);
  }
  cout<<"three_row_exact=300\n";
}
static void marginal(){
  struct I{M needs,base;array<float,60> weights;};
  Solver s=make_problem(60,1);vector<I> ex;
  for(int i=0;i<4000;++i){
    uint64_t data=(M(r())<<32)|r(),data2=(M(r())<<32)|r();
    ex.push_back({data&data2&s.full,((M(r())<<32)|r())&s.full,{}});
    if(i%3==0)ex.back().base=s.full;
    for(float& w:ex.back().weights)w=float(r()%600)/100;
  }
  vector<array<float,60>> naive(ex.size());
  const auto start=chrono::steady_clock::now();
  for(size_t i=0;i<ex.size();++i)for(int j=0;j<s.W;++j){
    auto& a=ex[i];naive[i][j]=s.row_dp(a.needs|(M(1)<<j),a.weights,a.base);
  }
  const auto init=chrono::steady_clock::now();
  vector<Solver::Sensitivity> actual;actual.reserve(ex.size());
  for(const auto& a:ex)actual.push_back(s.row_sensitivity(a.needs,a.weights,a.base,true));
  const auto end=chrono::steady_clock::now();
  float maxerr=0;
  for(size_t i=0;i<ex.size();++i)for(int j=0;j<s.W;++j){
    float a=naive[i][j],b=actual[i].forced[j];
    assert((a>=INF/4)==(b>=INF/4));
    if(a<INF/4){maxerr=max(maxerr,abs(a-b));assert(abs(a-b)<.002);}
    auto& in=ex[i];float old=s.row_dp(in.needs&~(M(1)<<j),in.weights,in.base);
    float now=min(actual[i].base,actual[i].skip[j]);
    assert((old>=INF/4)==(now>=INF/4));
    if(old<INF/4){maxerr=max(maxerr,abs(old-now));assert(abs(old-now)<.002);}
  }
  cout<<"marginal_add_remove="<<2*ex.size()*s.W<<" float_max_error="<<maxerr
      <<" repeated_seconds="<<chrono::duration<double>(init-start).count()
      <<" batched_seconds="<<chrono::duration<double>(end-init).count()<<'\n';
}
// Provide each fixed workload beam with the same guide and no adaptive wall cutoff.
static void beam(){
  Solver s;s.read_input();s.started=chrono::steady_clock::now();s.build_potential();
  auto start=chrono::steady_clock::now();
  uint64_t hash=0;
  constexpr int seeds=12;
  for(int i=0;i<seeds;++i){
    int lo=4+i%3,hi=lo+14;
    auto a=s.search_rows(lo,hi,32,8,12000,1,.25,0,s.full,s.potential,nullptr,100);
    assert(a);
    for(auto& row:*a){
      hash=hash*0x9e3779b97f4a7c15ull+row.cost;
      for(M starts:row.starts)hash=hash*0x9e3779b97f4a7c15ull+starts;
    }
  }
  cout<<"beams="<<seeds<<" output_hash="<<hash<<" rank_hit="<<s.rank_hit<<" rank_miss="<<s.rank_miss
      <<" seconds="<<chrono::duration<double>(chrono::steady_clock::now()-start).count()<<'\n';
}
int main(int argc,char** argv){
  if(argc>1&&string_view(argv[1])=="beam")beam();
  else {diff();check_stack();marginal();}
}

