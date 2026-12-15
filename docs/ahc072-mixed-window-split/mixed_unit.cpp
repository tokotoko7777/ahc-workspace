
#define main normal_solution
#include "candidate.cpp"
#undef main
static uint32_t seed=647827;
static uint32_t rng(){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
Problem board_problem(vector<string>& f){
   ostringstream q;q<<f.size()<<" 4\n";
   for(const auto& a:f)q<<a<<'\n';
   istringstream in(q.str());
   auto old=cin.rdbuf(in.rdbuf());
   Problem p;p.read();cin.rdbuf(old);return p;
}
int main(){
    {
      vector<string> f(12,string(12,'.'));
      f[5][5]='A';f[5][8]='B';f[0][0]='C';f[11][0]='D';
      f[5][2]=f[5][3]='a';f[5][4]='b';
      auto p=board_problem(f);
      auto g=p.g0,after=g;
      Problem::Route ab{62,63,64};
      for(int u:ab)after[u]=-1;
      auto a=p.mixed_order(ab,g,0,1,true,Clock::now()+chrono::seconds(1));
      assert(a.split==1&&a.ops.size()==4&&p.boundary_ok(g,after,a.ops));
      auto last=a.ops.back();assert(last.p==65&&last.k==2&&last.z==3);
      vector<Move> grouped;
      assert(p.packet_path({62,63},g,grouped)&&p.packet_path({64},g,grouped));
      assert(p.boundary_ok(p.g0,after,grouped)&&grouped.size()==7);
      auto no=p.mixed_order(ab,p.g0,0,1,false,Clock::now()+chrono::seconds(1));
      assert(no.ops.empty()||no.ops.size()>a.ops.size());
      cout<<"Two same-color packets 7 vs mixed/split 4; k=2, distance=3; exact exit\n";
    }
    int cases=0,valid=0,split=0,subset=0;
    for(int i=0;i<800;++i){
       vector<string> f(12,string(12,'.'));
       const int a=rng()%144,b=(a+1+rng()%143)%144;
       f[a/12][a%12]='A';f[b/12][b%12]='B';
       for(char c:{'C','D'})for(;;){
          int u=rng()%144;if(f[u/12][u%12]!='.')continue;
          f[u/12][u%12]=c;break;
       }
       vector<int> picked;
       const int n=2+rng()%7;
       for(int j=0;j<n;++j)for(;;){
          int u=rng()%144;if(f[u/12][u%12]!='.')continue;
          f[u/12][u%12]=j==0?'a':j==1?'b':char('a'+rng()%2);
          picked.push_back(u);break;
       }
       for(int j=0;j<int(i%42);++j){
          int u=rng()%144;
          if(f[u/12][u%12]=='.')f[u/12][u%12]=rng()&1?'#':'c';
       }
       auto p=board_problem(f);
       auto post=p.g0;
       for(int q:picked)post[q]=-1;
       if(i<180&&n<=5){
          auto perm=picked;
          sort(perm.begin(),perm.end());
          int brute=100000;
          do{
             auto z=p.mixed_order(perm,p.g0,0,1,true,Clock::time_point::max());
             if(!z.ops.empty())brute=min(brute,int(z.ops.size()));
          }while(next_permutation(perm.begin(),perm.end()));
          auto fast=p.exact_pickup_order(picked,p.g0,0,1,100000,Clock::time_point::max());
          assert((fast.ops.empty()?100000:int(fast.ops.size()))==brute);
          if(!fast.ops.empty())assert(p.boundary_ok(p.g0,post,fast.ops));
          ++subset;
       }
       for(int t=0;t<3;++t){
          auto v=p.mixed_order(picked,p.g0,0,1,true,Clock::now()+chrono::seconds(1));++cases;
          if(!v.ops.empty()){
             assert(p.boundary_ok(p.g0,post,v.ops));
             ++valid; split+=v.split;
          }
          if(t==0)reverse(picked.begin(),picked.end());
          else swap(picked[rng()%n],picked[rng()%n]);
       }
    }
    cout<<"Ordered routes "<<cases<<", exact full-window legality and boundary "<<valid<<", split-at-nest "<<split<<", exhaustive pickup order fixtures "<<subset<<"\n";
}

