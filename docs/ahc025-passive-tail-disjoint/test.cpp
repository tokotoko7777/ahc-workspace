#define main shadow_exec_main
#include "shadow.cpp"
#undef main
int main(){
 mt19937 r(1954334);
 for(int it=0;it<5000;++it){
   int d=2+r()%7;
   vector<Cand> C;vector<int> E(d*d,-1);
   for(int a=0;a<d;++a)for(int b=a+1;b<d;++b)if(r()%3){
      E[a*d+b]=C.size();C.push_back({a,b,{},{},1.+(r()%300)});
   }
   double best=0.;
   auto brute=[&](auto&& self,int day,unsigned used,double score)->void{
     if(day==d){best=max(best,score);return;}
     self(self,day+1,used,score);
     if(used>>day&1)return;
     for(int j=day+1;j<d;++j)if(!(used>>j&1)&&E[day*d+j]>=0)
       self(self,day+1,used|(1u<<day)|(1u<<j),score+C[E[day*d+j]].rank);
   };
   brute(brute,0,0u,0.);
   auto s=matching(d,C,E);assert(best==s.merit);
   int m=0;double t=0.;
   for(int i:s.used){
     const auto& c=C[i];int u=(1<<c.a)|(1<<c.b);assert(!(m&u));m|=u;t+=c.rank;
   }
   assert(t==best);
 }
 int proved=0;
 for(int q=0;q<52000;++q){
  int n=4+r()%20; vector<int> w(n);for(int& x:w)x=1+r()%9;forest025::RankGraph rg(n);
  Set a,b;int Sa=0,Sb=0;
  for(int k=0;k<n;++k){
   int side=r()%4;
   if(side==0)a.add(k),Sa+=w[k];
   if(side==1)b.add(k),Sb+=w[k];
   for(int j=0;j<n;++j)if(r()%4==0){
     if(w[k]>=w[j])rg.edge(k,j);
     if(w[k]<=w[j])rg.edge(j,k);
   }
  }
  if(!a||!b)continue;
  int s=matched(a,b,rg);
  if(s!=U){++proved;assert(s==((Sa>Sb)-(Sa<Sb)));}
 }
 std::cout<<"5000 exact matching controls, 52000 rank graphs, "<<proved<<" proven eligible signs\n";
}
