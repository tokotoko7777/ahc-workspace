#pragma GCC optimize("O3")
#define main ahc069_original_entry
#include "candidate.cpp"
#undef main
#include "library-proposal/two-label-moments.hpp"
int main(){
 mt19937 r(69151201);
 int tested=0,count_num=0,modes=0;
 for(int i=0;i<300;++i){
   Pro p;p.N=A;
   vector<int> choices;
   for(int j=0;j<1+i%11;++j)choices.push_back(r()%1000);
   for(int j=0;j<2500;++j)p.owner[j]=(r()%4==0?-1:choices[r()%choices.size()]);
   auto pre=p.moments();
   for(int j=0;j<100;++j){
      Region t;
      t.orientation=r()%2;t.h=1+r()%12;t.w=1+r()%12;
      t.row=r()%(51-t.h);t.col=r()%(51-t.w);t.tail=1+r()%t.w;
      t.top=r()%2;t.right=r()%2;t.length=2*(t.h+t.w);
      set<int> seen;array<int64_t,5> want{};
      for(int x:p.cells(t))if(p.owner[x]>=0){
         int h=p.owner[x];seen.insert(h);
         int64_t k=1;
         for(auto& v:want)v+=k,k*=h;
      }
      for(int k=0;k<5;++k)assert(want[k]==p.sig(pre,t,k));
      array<int,2> s{-1,-1},u{-1,-1};
      int n=p.blockers(pre,t,2,150,s),n2=ahc::two_label_moments(want,u);
      int q=seen.size()>2?-1:seen.size();
      assert(q==n&&q==n2);
      if(n>0){assert(s[0]==*seen.begin()&&u[0]==s[0]);++count_num;}
      if(n==2){assert(s[1]==*seen.rbegin()&&u[1]==s[1]);++modes;}
      if(q>1)assert(p.blockers(pre,t,1,150,u)<0);
      ++tested;
   }
 }
 cout<<"exact_prefix_and_owner_signature="<<tested<<" recognized_nonempty="<<count_num
     <<" recognized_pairs="<<modes<<"\n";
}
