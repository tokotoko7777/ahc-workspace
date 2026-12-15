  // A station with 5 rows but 4 tracks: one track uses a vertical pair.
  // A fixed schedule says which track is doubled, but not its row or direction.
  pair<long long,vector<int>> buffer_path(int flags,int schedule,Clock::time_point cutoff){
    constexpr int L=4,H=5,S=48;
    if(n%H||n<20)return {-1,{}};
    const int B=n/H,W=n-2*L;
    auto orient=[&](int r,int c){
      if(flags&1)c=n-1-c;
      if(flags&2)r=n-1-r;
      if(flags&4)swap(r,c);
      return r*n+c;
    };
    auto port=[&](bool side,int k){return side?n-L+k:L-1-k;};
    auto which=[&](int b,int j){return (j+(schedule==0?b:schedule*b/4)+schedule)&3;};
    auto id=[&](int b,int j,int l,int f){return (b*W+j)*8+2*l+f;};
    auto rport=[](int b,int l){return (b&1)?L-1-l:l;};
    vector<vector<int>> tubes(L);
    for(int l=0;l<L;++l)for(int b=0;b<B;++b){
      const bool side=(b&1)==0;
      for(int p=0;p<W;++p){
        const int j=side?p:W-1-p;
        if(!side&&which(b,j)==l)tubes[l].push_back(-1-id(b,j,l,1));
        tubes[l].push_back(-1-id(b,j,l,0));
        if(side&&which(b,j)==l)tubes[l].push_back(-1-id(b,j,l,1));
      }
      if(b+1<B){
        int k=rport(b,l),a=b*H+k,z=(b+2)*H-1-k,last=L-1-k;
        for(int x=0;x<=last;++x)tubes[l].push_back(orient(a,port(side,x)));
        for(int y=a+1;y<=z;++y)tubes[l].push_back(orient(y,port(side,last)));
        for(int x=last-1;x>=0;--x)tubes[l].push_back(orient(z,port(side,x)));
      }
    }
    vector<int> route;route.reserve(v);
    // A hook normally gives one row per port. The last row can use its
    // adjacent padding row; an even number of columns returns to the port row.
    auto hook=[&](int b,int r,bool side,bool near_to_far){
      vector<int> q;
      for(int x=0;x<L;++x){
        if(r<L-1)q.push_back(orient(b*H+r,port(side,x)));
        else{
          q.push_back(orient(b*H+r+(x&1),port(side,x)));
          q.push_back(orient(b*H+r+1-(x&1),port(side,x)));
        }
      }
      if(near_to_far)route.insert(route.end(),q.begin(),q.end());
      else route.insert(route.end(),q.rbegin(),q.rend());
    };
    hook(0,0,false,false);
    for(int l=0;l<L;++l){
      bool forward=l%2==0;
      int b=forward?B-1:0;bool side=forward&&(B%2==1);
      if(forward)route.insert(route.end(),tubes[l].begin(),tubes[l].end());
      else route.insert(route.end(),tubes[l].rbegin(),tubes[l].rend());
      hook(b,rport(b,l),side,true);
      if(l+1<L)hook(b,rport(b,l+1),side,false);
    }
    assert(int(route.size())==v);
    vector<int> days(B*W*8,-1),cell(B*W*8,-1);
    for(int i=0;i<v;++i)if(route[i]<0)days[-1-route[i]]=i;
    struct State{array<int,4> start,end;};
    State states[4][S];
    int k=0;
    array<int,L> perm{0,1,2,3};
    do{
      for(int q=0;q<L;++q)for(int v2=0;v2<2;++v2){
        auto& z=states[q][k+v2];int r=0;
        for(int l:perm){
          z.start[l]=r+(l==q?v2:0);
          z.end[l]=r+(l==q?1-v2:0);r+=1+(l==q);
        }
      }
      k+=2;
    }while(next_permutation(perm.begin(),perm.end()));
    array<vector<int>,S> connect[4][4];
    auto legal_conn=[](const array<int,L>& a,const array<int,L>& b){
      for(int l=0;l<L;++l)if(abs(a[l]-b[l])>1)return false;
      return true;
    };
    for(int a=0;a<L;++a)for(int b=0;b<L;++b)for(int j=0;j<S;++j)for(int i=0;i<S;++i)
      if(legal_conn(states[a][i].end,states[b][j].start))connect[a][b][j].push_back(i);
    constexpr long long none=-100000000000000000LL;
    for(int b=0;b<B;++b){
      if(Clock::now()>=cutoff)return {-1,{}};
      // DP columns are always left to right, even if the tube is traversed
      // in the opposite direction. Incoming U-shell ports are mirrored.
      array<int,L> left,right;
      for(int l=0;l<L;++l){
        int r=rport(b,l),in=H-L+r;
        left[l]=(b&1)?r:(b==0?r:in);
        right[l]=(b&1)?in:r;
      }
      vector<uint8_t> pre(W*S);
      array<long long,S> old,now;
      old.fill(none);
      for(int j=0;j<W;++j){
        const int q=which(b,j),oldq=j?which(b,j-1):q;
        for(int a=0;a<S;++a){
          auto& z=states[q][a];
          long long best=none;
          if(!j){if(legal_conn(left,z.start))best=0;}
          else for(int e:connect[oldq][q][a])if(old[e]>best)best=old[e],pre[j*S+a]=e;
          if(best==none){now[a]=none;continue;}
          for(int l=0;l<L;++l){
            best+=1LL*w[orient(b*H+z.start[l],L+j)]*days[id(b,j,l,0)];
            if(l==q)best+=1LL*w[orient(b*H+z.end[l],L+j)]*days[id(b,j,l,1)];
          }
          now[a]=best;
        }
        old.swap(now);build_nodes+=S;
      }
      int a=-1,q=which(b,W-1);
      for(int i=0;i<S;++i)if(old[i]!=none&&legal_conn(states[q][i].end,right)&&(a<0||old[i]>old[a]))a=i;
      if(a<0)return {-1,{}};
      for(int j=W-1;j>=0;--j){
        q=which(b,j);auto& z=states[q][a];
        for(int l=0;l<L;++l){
          cell[id(b,j,l,0)]=orient(b*H+z.start[l],L+j);
          if(l==q)cell[id(b,j,l,1)]=orient(b*H+z.end[l],L+j);
        }
        a=pre[j*S+a];
      }
    }
    long long raw=0;
    for(int i=0;i<v;++i){
      if(route[i]<0)route[i]=cell[-1-route[i]];
      assert(route[i]>=0&&(!i||adjacent(route[i-1],route[i])));
      raw+=1LL*i*w[route[i]];
    }
    return {raw,move(route)};
  }
