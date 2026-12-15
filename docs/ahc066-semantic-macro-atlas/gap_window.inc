static Block multiply(const Block& a,const Block& b){
    Block out{};
    for(int i=0;i<4;++i)out[i]=forward4(a[i],b);
    return out;
}
C gap_exact(const vector<int>& seq,const array<int,6>& slot,vector<int>* winning=nullptr)const{
    constexpr int k=6,all=(1<<k)-1;
    const int begin=slot[0],end=1+slot[k-1],m=seq.size();
    array<Row,40> pre,suf;
    if(begin){
      for(int h=0;h<4;++h)pre[0][h]=initial_delivery(seq[0],h);
      for(int j=1;j<begin;++j)pre[j]=forward4(pre[j-1],block(seq[j-1],seq[j]));
    }
    if(end<m){
      suf[m-1].fill(0);
      for(int j=m-2;j>=end;--j)suf[j]=backward4(suf[j+1],block(seq[j],seq[j+1]));
    }
    std::array<std::array<Block,k*k>,k> extension;
    std::array<int,k> middle{};
    for(int z=1;z<k;++z){
      const int x=slot[z-1]+1,y=slot[z]-1;
      if(x>y)continue;
      middle[z]=1;
      Block identity;
      for(int h=0;h<4;++h){identity[h].fill(BIG);identity[h][h]=0;}
      Block trans=identity;
      for(int i=x+1;i<=y;++i)trans=multiply(trans,block(seq[i-1],seq[i]));
      for(int i=0;i<k;++i){
          const Block left=multiply(block(seq[slot[i]],seq[x]),trans);
          for(int j=0;j<k;++j)if(i!=j)
            extension[z][i*k+j]=multiply(left,block(seq[y],seq[slot[j]]));
      }
    }
    array<array<Row,k>,1<<k> dp;
    array<array<array<int8_t,4>,k>,1<<k> prev;
    for(int u=1;u<=all;++u)for(int i=0;i<k;++i)if(u>>i&1)dp[u][i].fill(BIG);
    for(int i=0;i<k;++i){
      if(begin)dp[1<<i][i]=forward4(pre[begin-1],block(seq[begin-1],seq[slot[i]]));
      else for(int h=0;h<4;++h)dp[1<<i][i][h]=initial_delivery(seq[slot[i]],h);
    }
    for(int set=1;set<all;++set){
      const int l=popcount((unsigned)set);
      for(int rem=set;rem;rem&=rem-1){
        const int i=countr_zero((unsigned)rem);
        for(int b=all^set;b;b&=b-1){
          const int j=countr_zero((unsigned)b),part=set|(1<<j);
          const auto& link=middle[l]?extension[l][i*k+j]:block(seq[slot[i]],seq[slot[j]]);
          const auto& here=dp[set][i];
          auto& next=dp[part][j];
          for(int a=0;a<4;++a)for(int v=0;v<4;++v)if(here[a]+link[a][v]<next[v]){
              next[v]=here[a]+link[a][v];
              if(winning)prev[part][j][v]=4*i+a;
          }
        }
      }
    }
    C best=BIG;int bi=0,bh=0;
    for(int i=0;i<k;++i){
      Row goal{};if(end<m)goal=backward4(suf[end],block(seq[slot[i]],seq[end]));
      for(int h=0;h<4;++h)if(dp[all][i][h]+goal[h]<best)best=dp[all][i][h]+goal[h],bi=i,bh=h;
    }
    if(winning){
      *winning=seq;int mask=all;
      for(int j=k-1;j>=0;--j){
         (*winning)[slot[j]]=seq[slot[bi]];
         const int a=j?prev[mask][bi][bh]:0;
         mask^=1<<bi;bi=a/4;bh=a%4;
      }
    }
    return best;
}
