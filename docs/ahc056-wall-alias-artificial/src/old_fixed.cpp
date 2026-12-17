#define main archived_main_056
#include "frozen40.cpp"
#undef main
// Artificial fixed route only. No run of solve056, clock-based search or official files.
int main(){
 ios::sync_with_stdio(false);cin.tie(nullptr);
 Problem p;
 int E,X;
 if(!(cin>>p.n>>p.k>>p.t>>E>>X))return 2;
 assert(p.n==5&&p.k==6&&p.t==11&&X==10);
 p.adj.resize(p.n*p.n);
 for(int i=0;i<E;++i){int a,b;cin>>a>>b;p.adj[a].push_back(b);p.adj[b].push_back(a);}
 p.stops.resize(p.k);
 for(auto& z:p.stops)cin>>z;
 int cur=p.stops[0];
 constexpr int d[]{-5,5,-1,1};
 for(int i=0;i<X;++i){
   int z;cin>>z;assert(0<=z&&z<4);
   p.positions.push_back(cur);p.dirs.push_back(z);
   int v=cur+d[z];
   assert(find(p.adj[cur].begin(),p.adj[cur].end(),v)!=p.adj[cur].end());
   cur=v;
 }
 assert(cur==p.stops.back());
 FlatCompile f(X);WildCompile w(X);
 const int qmax=min(X,2+int(2*sqrt(double(X))));
 for(int q=1;q<=qmax;++q)for(int m=0;m<7;++m){
   const auto p0=m<6?f.compile(p,q,m):w.compile(p,q,2);
   cout<<"{\"mode\":"<<m<<",\"Q_arg\":"<<q<<",\"program\":{\"C\":"<<p0.C
       <<",\"Q\":"<<p0.Q<<",\"flat_init\":[";
   for(int i=0;i<int(p0.initial.size());++i){if(i)cout<<',';cout<<p0.initial[i];}
   cout<<"],\"rules\":[";
   for(int j=0;j<int(p0.rules.size());++j){
     if(j)cout<<',';
     auto r=p0.rules[j];
     cout<<'['<<r.c<<','<<r.q<<','<<r.a<<','<<r.s<<",\""<<letters[r.d]<<"\"]";
   }
   cout<<"]}}\n";
 }
}
