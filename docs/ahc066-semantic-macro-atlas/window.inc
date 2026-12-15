using Row=array<C,4>;
static Row forward4(const Row& a,const Block& d){
    Row z;
    for(int i=0;i<4;++i)z[i]=min(min(a[0]+d[0][i],a[1]+d[1][i]),min(a[2]+d[2][i],a[3]+d[3][i]));
    return z;
}
static Row backward4(const Row& a,const Block& d){
    Row z;
    for(int i=0;i<4;++i)z[i]=min(min(a[0]+d[i][0],a[1]+d[i][1]),min(a[2]+d[i][2],a[3]+d[i][3]));
    return z;
}
C window_exact(const vector<int>& seq,int begin,int end,vector<int>* winning=nullptr)const{
    constexpr int K=6;
    const int k=end-begin,m=w.m;
    assert(0<=begin&&begin<end&&end<=m&&k<=K);
    array<Row,40> pre,suf;
    if(begin){
        for(int h=0;h<4;++h)pre[0][h]=initial_delivery(seq[0],h);
        for(int j=1;j<begin;++j)pre[j]=forward4(pre[j-1],block(seq[j-1],seq[j]));
    }
    if(end<m){
        suf[m-1].fill(0);
        for(int j=m-2;j>=end;--j)suf[j]=backward4(suf[j+1],block(seq[j],seq[j+1]));
    }
    array<array<Row,K>,1<<K> d;
    array<array<array<int8_t,4>,K>,1<<K> prev;
    for(int u=1;u<(1<<k);++u)for(int i=0;i<k;++i)if(u>>i&1)d[u][i].fill(BIG);
    for(int i=0;i<k;++i){
      if(begin)d[1<<i][i]=forward4(pre[begin-1],block(seq[begin-1],seq[begin+i]));
      else for(int h=0;h<4;++h)d[1<<i][i][h]=initial_delivery(seq[begin+i],h);
    }
    const int all=(1<<k)-1;
    for(int set=1;set<all;++set)for(int rem=set;rem;rem&=rem-1) {
      const int i=countr_zero(uint32_t(rem)),from=seq[begin+i];
      for(int b=all^set;b;b&=b-1){
        const int j=countr_zero(uint32_t(b)),part=set|(1<<j);
        const auto& link=block(from,seq[begin+j]);
        const auto& here=d[set][i];
        auto& next=d[part][j];
        for(int a=0;a<4;++a){
            const C src=here[a];
            for(int v=0;v<4;++v)if(src+link[a][v]<next[v]){
                next[v]=src+link[a][v];
                if(winning)prev[part][j][v]=4*i+a;
            }
        }
      }
    }
    C best=BIG;int bi=-1,bh=-1;
    for(int i=0;i<k;++i){
        Row goal{};if(end<m)goal=backward4(suf[end],block(seq[begin+i],seq[end]));
        for(int h=0;h<4;++h)if(d[all][i][h]+goal[h]<best)best=d[all][i][h]+goal[h],bi=i,bh=h;
    }
    if(winning){
        *winning=seq;int mask=all;
        for(int j=end-1;j>=begin;--j){
            (*winning)[j]=seq[begin+bi];
            int a=0;
            if(j>begin)a=prev[mask][bi][bh];
            mask^=1<<bi;bi=a/4;bh=a%4;
        }
    }
    return best;
}
int window_hill(int iterations,uint32_t& seed,Clock::time_point stop){
    const int m=order.size();
    const int len=min(6,m);
    if(len<3)return 0;
    int wins=0;
    vector<int> candidates(m-len+1);
    iota(candidates.begin(),candidates.end(),0);
    for(int j=0;j<iterations&&Clock::now()<stop;++j){
       const int a=rn(seed)%candidates.size(),begin=candidates[a];
       vector<int> change;
       const C now=window_exact(order,begin,begin+len,&change);
       if(pair{int((now&EXMASK)>C(w.T)),now}<pair{int((best&EXMASK)>C(w.T)),best}){
           assert(eval(change)==now);
           best=now;order=move(change);++wins;
       }
       if(j+1==iterations/2&&wins==0&&m>14)break;
    }
    return wins;
}
