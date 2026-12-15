#pragma once
#include <bits/stdc++.h>
using namespace std;
struct Yard {
    int in[R][10]{},loc[100]{},pos[100]{};
    void read(){
       int r;if(!(cin>>r))exit(0);
       if(r!=R)throw runtime_error("expected ten tracks");
       for(int i=0;i<R;++i)for(int a=0;a<10;++a){
          cin>>in[i][a];int v=in[i][a];loc[v]=i;pos[v]=a;
       }
    }
    // Fixed trace sampler. The ten live bits replace repeated vector search.
    // For old orders an exposed block is fully restored before the next
    // extraction. The optional drain arm delivers other ready cars in between.
    vector<Move> build(int trial,int mode)const{
      mt19937 rng(649011+trial);
      vector<Move> v;v.reserve(280);
      unsigned live[R];int want[R]{},finished=0;
      for(int i=0;i<R;++i)v.push_back({0,i,i,10}),live[i]=1023;
      while(finished<100){
        int goal=-1,high=INT_MIN;
        for(int i=0;i<R;++i)if(want[i]<10){
          int key=trial>=0?(int)(rng()%109):-i;
          if(key>high)high=key,goal=i;
        }
        assert(goal>=0);
        const int anchor=10*goal+want[goal],j=loc[anchor],p=pos[anchor];
        const unsigned frontMask=(1U<<p)-1;
        assert((live[j]>>p)&1);
        unsigned remaining=live[j];
        int ni=0,bi[10],bk[10],tmp[R]{};
        auto eligible=[&](int a){
          int val=in[j][a],row=val/10;
          return tmp[row]==0&&val==10*row+want[row];
        };
        auto deliver=[&](int row) {
          int k=0;
          while(remaining&&want[row]<10){
             int h=countr_zero(remaining);
             if(in[j][h]!=10*row+want[row])break;
             remaining&=remaining-1;
             live[j]&=~(1U<<h);
             ++want[row];++finished;++k;
          }
          assert(k>0);
          v.push_back({1,row,j,k});
        };
        auto hide=[&](int num){
          for(int b=0;b<R&&num>0;++b){
            int i=(b+j)%R;if(i==goal)continue;
            int k=min(num,15-want[i]-tmp[i]);if(!k)continue;
            assert(k>0 && ni<10);
            bi[ni]=i;bk[ni++]=k;tmp[i]+=k;num-=k;
            v.push_back({1,i,j,k});
          }
          assert(!num);
        };
        if(!mode){
          const int cnt=popcount(remaining&frontMask);
          hide(cnt);remaining&=~frontMask;
        }else{
          while(remaining&frontMask){
            int a=countr_zero(remaining),row=in[j][a]/10;
            if(eligible(a)){deliver(row);continue;}
            // Current blockers not needed by any unblocked destination.
            int k=0;
            do{
              ++k;remaining&=remaining-1;
            }while((remaining&frontMask)&&!eligible(countr_zero(remaining)));
            hide(k);
          }
        }
        assert(remaining&&(remaining&(1U<<p))&&countr_zero(remaining)==p);
        deliver(goal);
        if(mode==2){
          while(remaining&&eligible(countr_zero(remaining)))deliver(in[j][countr_zero(remaining)]/10);
        }
        while(ni>0){--ni;v.push_back({0,bi[ni],j,bk[ni]});}
      }
      return v;
    }
};
