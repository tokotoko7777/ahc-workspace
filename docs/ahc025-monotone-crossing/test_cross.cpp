#define AHC025_CERT_TEST
#include "candidate.cpp"
using namespace std;
using namespace chain025;
int main(){
 mt19937 r(25252026);
 int pairs=0,stairs_n=0,compound_n=0,steps=0,limited=0;
 for(int t=0;t<25000;++t){
   const int n=3+r()%25;
   vector<int> w(n);for(auto& x:w)x=1+r()%80;
   auto we=[&](Set a){long long v=0;a.each([&](int i){v+=w[i];});return v;};
   Set all,a,b;
   for(int i=0;i<n;++i){all.add(i);if(r()%2)a.add(i);if(r()%2)b.add(i);}
   const long long v=we(all),x=we(a),y=we(b);
   assert(x+y-v==we(intersection(a,b))-we(all.cut(a|b)));
   assert((2*x-v)*(2*x-v)-(2*y-v)*(2*y-v)==4*(x-y)*(x+y-v));
   ++pairs;
 }
 for(int t=0;t<2600;++t){
   const int n=3+r()%33;
   Balancer b(n,2);
   vector<int> w(n);for(auto& x:w)x=1+r()%1000;
   auto we=[&](Set a){long long v=0;a.each([&](int i){v+=w[i];});return v;};
   Set all,a,c;for(int i=0;i<n;++i){all.add(i);(i<2||r()%2?a:c).add(i);}
   if(!c)continue;
   if(we(a)<we(c))swap(a,c);
   if(we(a)==we(c))continue;
   b.group[0]=a.items();b.group[1]=c.items();
   for(int i=0;i<n;++i)b.rank[i]=w[i],b.w[i]=w[i]/500.0;
   for(int k:{0,1}){
     auto p=k==0?stairs(b,0,1,a,0.34,r,3):compound(b,0,1,a,0.34,r);
     if(p.size()<2)continue;
     if(k==0)++stairs_n;else ++compound_n;
     for(int i=1;i<int(p.size());++i){
       assert(p[i].a&&all.cut(p[i].a)&&we(p[i-1].a)>we(p[i].a));
       assert(abs((we(a)-we(p[i].a))/500.0-p[i].transfer)<1e-10);
       ++steps;
     }
     auto cost=[&](int i){return llabs(2*we(p[i].a)-we(all));};
     auto ask=[&](Set s,Set t){assert(!intersection(s,t));long long u=we(s),v=we(t);return pair{(u>v)-(u<v),int(bool(s)&&bool(t))};};
     int best=0;
     for(int i=1;i<int(p.size());++i)if(cost(i)<cost(best))best=i;
     for(int i=1;i<int(p.size());++i){
       int mid=0,end=0;
       int z=exact_along(p,all,1,ask,30,i,mid,end);
       assert(cost(z)==cost(best));
       for(int budget:{1,2,4}){
          mid=end=0;
          auto k0=exact_along(p,all,1,ask,budget,i,mid,end);
          assert(mid+end<=budget && (k0==0||cost(k0)<cost(0)));
          ++limited;
       }
     }
   }
 }
 int proof=0,lookups=0;
 for(int c=0;c<1400;++c){
   const int n=5+r()%29;
   vector<int> w(n),rank(n);
   long long total=0;
   for(int i=0;i<n;++i)w[i]=1+r()%1000,rank[i]=w[i]/80,total+=w[i];
   Bounds cache;
   for(int j=0;j<90;++j){
     Set x;long long wx=0;
     for(int i=0;i<n;++i)if(r()%2)x.add(i),wx+=w[i];
     int sg=(2*wx>total)-(2*wx<total), e=cache.query(x,rank);
     ++lookups;
     if(e!=unk){assert(e==sg);++proof;}
     else if(r()%3)cache.add(x,sg,rank);
   }
 }
 cout<<"Exact rank-skyline sign certificates "<<proof<<" of "<<lookups<<" queries; false "<<0<<'\n';
 cout<<"Set identity "<<pairs<<"; exact stair fixtures "<<stairs_n<<"; compound fixtures "<<compound_n
     <<"; legal monotone steps "<<steps<<"; cutoffs "<<limited<<'\n';
}
