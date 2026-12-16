namespace multi025{
using namespace std;
using cert::Set;
#ifndef MULTI025_SHARE
#define MULTI025_SHARE 20
#endif
#ifndef MULTI025_STYLE
#define MULTI025_STYLE 0
#endif
#ifndef MULTI025_LOG
#define MULTI025_LOG 0
#endif
struct Proposal{
 array<int,3> g;
 array<Set,3> before,after;
};
void run(Balancer& b,Scale& sc,cert::Book& book,mt19937& rng,cert::Clock::time_point stop){
 if(b.d<3)return;
 vector<Proposal> pool;
 vector<Set> sets(b.d);
 for(int i=0;i<b.d;++i)sets[i]=Set::from(b.group[i]);
 auto sum=[&](Set x){double z=0;x.each([&](int i){z+=max(.0001,sc.model->mean[i]);});return z;};
 auto cmp=[&](Set x,Set y){
   int v=book.infer(x,y);
   if(v!=cert::unknown)return v;
   if(!sc.queries||cert::Clock::now()>=stop)return cert::unknown;
   return sc.cmp(x.cut(y).items(),y.cut(x).items());
 };
 auto same=[&](const Proposal&p){for(int i=0;i<3;++i)if(p.before[i]!=sets[p.g[i]])return false;return true;};
 auto cost=[&](const Proposal&p){
   double z=0;
   for(int i=0;i<3;++i){const double x=sum(p.before[i]),y=sum(p.after[i]);z+=x*x-y*y;}
   if constexpr(MULTI025_STYLE==1){
     array<double,3> a{},h{};
     for(int j=0;j<3;++j){a[j]=sum(p.before[j]);h[j]=sum(p.after[j]);}
     const int lo=min_element(a.begin(),a.end())-a.begin(),hi=max_element(a.begin(),a.end())-a.begin();
     double prob=1.;
     for(int j=0;j<3;++j)for(int k:{lo,hi}){
       double gap=k==lo?h[j]-a[k]:a[k]-h[j];
       Set l=p.after[j].cut(p.before[k]),r=p.before[k].cut(p.after[j]);
       double vv=1.e-6;
       l.each([&](int x){l.each([&](int y){vv+=sc.model->C[x][y];});r.each([&](int y){vv-=2*sc.model->C[x][y];});});
       r.each([&](int x){r.each([&](int y){vv+=sc.model->C[x][y];});});
       prob*=.5*erfc(-gap/sqrt(2*max(vv,1.e-6)));
     }
     z*=prob;
   }
   return z;
 };
 int generated=0,attempt=0,accepted=0,start=sc.queries;
 for(int iter=0;iter<start+15&&sc.queries>0&&cert::Clock::now()<stop;++iter){
   erase_if(pool,[&](const auto&p){return !same(p);});
   if constexpr(MULTI025_STYLE==2)pool.clear();
   vector<int> ord(b.d);iota(ord.begin(),ord.end(),0);
   vector<double> loads(b.d);
   for(int i=0;i<b.d;++i)loads[i]=sum(sets[i]);
   sort(ord.begin(),ord.end(),[&](int a,int d){return loads[a]<loads[d];});
   for(int gen=0;gen<18;++gen){
     if((gen&3)==0&&cert::Clock::now()>=stop)break;
     array<int,3> gs{ord[rng()%min(4,b.d)],ord[b.d-1-rng()%min(4,b.d)],int(rng()%b.d)};
     if(gen%4==3)for(int&i:gs)i=rng()%b.d;
     sort(gs.begin(),gs.end());
     if(gs[0]==gs[1]||gs[1]==gs[2])continue;
     Proposal p{};p.g=gs;
     array<Set,3> fix;
     array<double,3> z{};
     array<int,6> items{};int m=0;
     for(int j=0;j<3;++j){
       p.before[j]=fix[j]=sets[gs[j]];z[j]=loads[gs[j]];
       auto a=b.group[gs[j]];int n=min<int>(2,a.size());
       for(int k=0;k<n;++k){
         int at=rng()%a.size(),x=a[at]; a[at]=a.back();a.pop_back();
         items[m++]=x;fix[j]=fix[j].cut(Set::one(x));z[j]-=max(.0001,sc.model->mean[x]);
       }
     }
     array<double,6>w;
     for(int j=0;j<m;++j)w[j]=max(.0001,sc.model->mean[items[j]]);
     double best=0;for(int j:gs)best+=loads[j]*loads[j];
     bool found=false;
     auto recurse=[&](auto&& self,int at,array<Set,3>& S)->void{
       if(at==m){
         if(!S[0]||!S[1]||!S[2])return;
         for(int i=0;i<3;++i)for(int j=0;j<3;++j)if(S[i]==p.before[j])return;
         double val=z[0]*z[0]+z[1]*z[1]+z[2]*z[2];
         if(val<best){best=val;p.after=S;found=true;}return;
       }
       for(int j=0;j<3;++j){auto q=S[j];double old=z[j]; S[j].add(items[at]);z[j]+=w[at];
         self(self,at+1,S);S[j]=q;z[j]=old;}
     };
     recurse(recurse,0,fix);
     if(found&&!any_of(pool.begin(),pool.end(),[&](const auto&e){return e.g==p.g&&e.after==p.after;})){
       pool.push_back(p);++generated;
     }
   }
   vector<pair<double,int>> by;for(int j=0;j<int(pool.size());++j)by.emplace_back(cost(pool[j]),j);
   if(by.empty())continue;
   auto [pred,j]=*max_element(by.begin(),by.end());
   auto p=pool[j];swap(pool[j],pool.back());pool.pop_back();
   if(pool.size()>120)pool.erase(pool.begin(),pool.begin()+pool.size()-120);
   if(pred<=0)continue;
   ++attempt;
   array<int,3> idx{0,1,2};
   bool pass=true;
   for(int k=1;k<3&&pass;++k)for(int j=k;j>0;--j){
     int s=cmp(p.before[idx[j]],p.before[idx[j-1]]);
     if(s==cert::unknown){pass=false;break;}
     if(s>=0)break;
     swap(idx[j],idx[j-1]);
   }
   if(!pass)continue;
   auto [lo,mid,hi]=idx;
   vector<tuple<double,int,int>> checks;
   for(int j=0;j<3;++j){
      checks.emplace_back(sum(p.after[j])-sum(p.before[hi]),j,1);
      checks.emplace_back(sum(p.before[lo])-sum(p.after[j]),j,-1);
   }
   sort(checks.rbegin(),checks.rend());
   int heavy_equal=0,light_equal=0;
   for(auto [gap,j,sgn]:checks){
     int s=sgn>0?cmp(p.before[hi],p.after[j]):cmp(p.after[j],p.before[lo]);
     if(s==cert::unknown||s<0){pass=false;break;}
     if(!s){heavy_equal+=sgn>0;light_equal+=sgn<0;}
   }
   if(!pass||(heavy_equal&&light_equal))continue;
   ++accepted;
   if(MULTI025_LOG){
     cerr<<"MAJOR";
     for(Set x:p.before)cerr<<' '<<x.low<<' '<<x.high;
     for(Set x:p.after)cerr<<' '<<x.low<<' '<<x.high;
     cerr<<'\n';
   }
   for(int i=0;i<3;++i){
     const int g=p.g[i];
     sets[g]=p.after[i];b.group[g]=sets[g].items();b.load[g]=sum(sets[g]);++b.version[g];
     sets[g].each([&](int j){b.where[j]=g;});
   }
 }
 for(int i=0;i<b.n;++i)b.w[i]=max(.0001,sc.model->mean[i]);
 for(int i=0;i<b.d;++i)b.load[i]=sum(sets[i]);
 if(MULTI025_LOG)cerr<<"MULTI "<<generated<<' '<<attempt<<' '<<accepted<<' '<<start-sc.queries<<'\n';
}
}
