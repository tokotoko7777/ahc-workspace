#pragma GCC optimize("O3")
#include "packing.hpp"
int brute(const vector<Move>& v) {
 int n=v.size(),all=(1<<n)-1;
 vector<unsigned> pre(n),cross(n), good(1<<n);
 for(int p=0;p<n;++p)for(int q=0;q<n;++q)if(p!=q){
   if(q<p&&(v[p].i==v[q].i||v[p].j==v[q].j))pre[p]|=1U<<q;
   if((v[p].i-v[q].i)*(v[p].j-v[q].j)<=0)cross[p]|=1U<<q;
 }
 good[0]=1;
 for(unsigned m=1;m<=unsigned(all);++m){
   int p=countr_zero(m);unsigned r=m&(m-1);
   good[m]=good[r]&&!(cross[p]&r);
 }
 vector<int> dp(1<<n,n+1);dp[0]=0;
 for(unsigned m=0;m<unsigned(all);++m){
   if(dp[m]>n)continue;
   unsigned ready=0;
   for(int p=0;p<n;++p)if(!(m>>p&1)&&!(pre[p]&~m))ready|=1U<<p;
   for(unsigned b=ready;b;b=(b-1)&ready)if(good[b])dp[m|b]=min(dp[m|b],dp[m]+1);
 }
 return dp[all];
}
void check(const vector<Move>& v,const Layer& s){
 vector<int> time(v.size(),-1);
 for(int t=0;t<int(s.size());++t){
   const auto& a=s[t];assert(!a.empty());
   for(int p:a){assert(p>=0&&size_t(p)<v.size());assert(time[p]<0);time[p]=t;}
   for(int p:a)for(int q:a)if(p<q)assert((v[p].i-v[q].i)*(v[p].j-v[q].j)>0);
 }
 for(int p=0;p<int(v.size());++p){
   assert(time[p]>=0);
   for(int q=0;q<p;++q)if(v[p].i==v[q].i||v[p].j==v[q].j)assert(time[q]<time[p]);
 }
}
int main(){
 mt19937 rng(641215300);
 int gain=0,falsepos=0,wit=0,stronger=0,nTest=0;
 for(int t=0;t<2500;++t){
   int n=1+rng()%14,r=2+rng()%7;
   vector<Move> v;
   for(int p=0;p<n;++p)v.push_back({int(rng()%2),int(rng()%r),int(rng()%r),1});
   DAG d(v);int opt=brute(v);Layer g;int old=d.paired(&g);check(v,g);gain+=(old>opt);
   int lb=d.window_lb(old),plain=d.plain_lb();
   assert(plain<=opt&&plain<=lb&&lb<=opt&&opt<=old);
   stronger+=(lb>plain);
   vector<int> ids(n);iota(ids.begin(),ids.end(),0);
   for(int h=max(1,opt-1);h<=min(n,opt+1);++h){
     LocalExact q(d,ids,h,1000000);bool exact=q.solve(d,ids);
     assert(!q.cutoff&&exact==(h>=opt));
     falsepos+=(!exact&&d.feasible_window_bound(h));++nTest;
     if(exact){
       Layer s;
       for(auto u:q.ans|views::reverse){s.emplace_back();for(;u;u&=u-1)s.back().push_back(countr_zero(u));}
       assert(int(s.size())<=h);check(v,s);
     }
   }
   PackLog p;auto next=repair(d,g,100,3000,p);
   assert(next.size()<=g.size());check(v,next);
   wit+=opt>plain&&!d.feasible_window_bound(opt-1);
 }
 cout<<"tests=2500 horizons="<<nTest<<" greedy_suboptimal="<<gain<<" window_stronger="
     <<stronger<<" gave_sharp_rejections="<<wit<<" bound_false_positives="<<falsepos<<"\n";
}
