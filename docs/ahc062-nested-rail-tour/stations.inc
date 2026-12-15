  using Key=uint64_t;
  struct BeamState{Key p;long long score;uint16_t parent;};
  long long build_nodes=0;
  int chosen_lanes=2,chosen_flags=0;
  bool nb_ok(Key a,Key b,int L) const{
    for(int j=0;j<L;++j){
      int v=(a>>(4*j))&15;
      if((b>>(4*j)&15)==unsigned(v))continue;
      if(j+1==L || (a>>(4*(j+1))&15)!=(b>>(4*j)&15) || (b>>(4*(j+1))&15)!=unsigned(v))return false;
      ++j;
    }
    return true;
  }
  static Key apply(Key p,int mask){
    Key m=0;
    for(unsigned i=mask;i;i&=i-1)m|=Key(15)<<(4*__builtin_ctz(i));
    Key d=(p^(p>>4))&m;
    return p^d^(d<<4);
  }
  static vector<int> matchings(int L){
    vector<int> result;
    for(int m=0;m<(1<<(L-1));++m)if(!(m&(m>>1)))result.push_back(m);
    return result;
  }
  static int lane(Key k,int r){return k>>(4*r)&15;}
  static Key fixed(int L,bool reverse){
    Key x=0;
    for(int r=0;r<L;++r)x|=Key(reverse?L-1-r:r)<<(4*r);
    return x;
  }
  static long long colscore(Key key,const long long* c,int L){
    long long s=0;
    for(int r=0;r<L;++r){s+=c[(r<<4)|(key&15)];key>>=4;}
    return s;
  }
  Key order_phase(Key x,int parity,int L,bool rev){
    int m=0;
    for(int r=parity;r+1<L;r+=2)if((lane(x,r)>lane(x,r+1))!=rev)m|=1<<r;
    return apply(x,m);
  }
  pair<long long,vector<int>> station_path(int L,int flags,int width,Clock::time_point cutoff){
    if((n%L&&L!=6)||L>10||n<=3*L)return {-1,{}};
    const int bands=n/L,W=n-2*L,skip=n%L;
    vector<int> route;
    route.reserve(v);
    auto orient_raw=[&](int r,int c){
      if(flags&1)c=n-1-c;
      if(flags&2)r=n-1-r;
      if(flags&4)swap(r,c);
      return r*n+c;
    };
    auto orient=[&](int r,int c){return orient_raw(r+skip,c);};
    auto id=[&](int b,int j,int l){return (b*W+j)*L+l;};
    auto port=[&](bool right,int k){return right?n-L+k:L-1-k;};
    vector<vector<int>> tubes(L);
    auto physical=[&](int b,int l){return b&1?L-1-l:l;};
    for(int l=0;l<L;++l)for(int b=0;b<bands;++b){
      const bool right=b%2==0;
      int k=physical(b,l);
      for(int j=0;j<W;++j)tubes[l].push_back(-1-id(b,right?j:W-1-j,l));
      if(b+1<bands){
        const int a=b*L+k,z=(b+2)*L-1-k,r=L-1-k;
        for(int x=0;x<=r;++x)tubes[l].push_back(orient(a,port(right,x)));
        for(int y=a+1;y<=z;++y)tubes[l].push_back(orient(y,port(right,r)));
        for(int x=r-1;x>=0;--x)tubes[l].push_back(orient(z,port(right,x)));
      }
    }
    for(int r=0;r<skip;++r)for(int x=0;x<n;++x)route.push_back(orient_raw(r,((skip-r)&1)?n-1-x:x));
    for(int x=L-1;x>=0;--x)route.push_back(orient(0,port(false,x)));
    for(int l=0;l<L;++l){
      const bool forward=l%2==0;
      const int b=forward?bands-1:0;
      const bool side=forward&&(bands%2==1);
      if(forward)route.insert(route.end(),tubes[l].begin(),tubes[l].end());
      else route.insert(route.end(),tubes[l].rbegin(),tubes[l].rend());
      for(int x=0;x<L;++x)route.push_back(orient(b*L+physical(b,l),port(side,x)));
      if(l+1<L)
        for(int x=L-1;x>=0;--x)route.push_back(orient(b*L+physical(b,l+1),port(side,x)));
    }
    assert(int(route.size())==v);
    vector<int> days(bands*W*L),cell(bands*W*L);
    for(int i=0;i<v;++i)if(route[i]<0)days[-1-route[i]]=i;
    const auto moves=matchings(L);
    vector<Key> perm;
    vector<vector<int>> trans;
    const bool exact=L<=6;
    if(exact){
      std::array<int,10> a{};
      iota(a.begin(),a.end(),0);
      unordered_map<Key,int> index;
      do{
        Key k=0; for(int r=0;r<L;++r)k|=Key(a[r])<<(4*r);
        index[k]=perm.size();perm.push_back(k);
      }while(next_permutation(a.begin(),a.begin()+L));
      trans.resize(perm.size());
      for(size_t i=0;i<perm.size();++i)for(int move:moves)trans[i].push_back(index.at(apply(perm[i],move)));
    }
    int cap=1;while(cap<width*int(moves.size())*2)cap*=2;
    vector<uint64_t> code(cap);
    vector<int> index(cap,-1);
    vector<int> touched;
    vector<BeamState> gen;
    vector<vector<BeamState>> layer(W);
    vector<long long> weights(W*160);
    constexpr long long neg=-100000000000000000LL;
    for(int b=0;b<bands;++b){
      if(Clock::now()>=cutoff)return {-1,{}};
      bool rev=b&1;
      Key anchor=fixed(L,rev);
      for(int j=0;j<W;++j)for(int r=0;r<L;++r)
        for(int l=0;l<L;++l)weights[j*160+r*16+l]=1LL*days[id(b,j,l)]*w[orient(b*L+r,L+j)];
      vector<Key> solution(W);
      if(exact){
        const int P=perm.size();
        vector<long long> old(P,neg),now(P);
        vector<uint16_t> pre(W*P);
        for(int i=0;i<P;++i)if(nb_ok(anchor,perm[i],L))old[i]=colscore(perm[i],weights.data(),L);
        for(int j=1;j<W;++j){
          for(int i=0;i<P;++i){
            int best=trans[i][0];
            for(int k:trans[i])if(old[k]>old[best])best=k;
            now[i]=old[best]+colscore(perm[i],weights.data()+160*j,L);
            pre[j*P+i]=best;
          }
          old.swap(now);build_nodes+=P;
        }
        int k=-1;
        for(int i=0;i<P;++i)if(nb_ok(perm[i],anchor,L)&&(k<0||old[i]>old[k]))k=i;
        for(int j=W-1;j>=0;--j)solution[j]=perm[k],k=pre[j*P+k];
      }else{
        const int until=W-L;
        for(auto& l:layer)l.clear();
        for(int step:moves){
          auto k=apply(anchor,step);
          layer[0].push_back({k,colscore(k,weights.data(),L),0});
        }
        auto better=[](const BeamState& a,const BeamState& b){return a.score==b.score?a.p<b.p:a.score>b.score;};
        if(int(layer[0].size())>width){
          nth_element(layer[0].begin(),layer[0].begin()+width,layer[0].end(),better);
          layer[0].resize(width);
        }
        for(int j=1;j<until;++j){
          if(!(j&15)&&Clock::now()>=cutoff)return {-1,{}};
          gen.clear();touched.clear();
          const auto& prev=layer[j-1];
          const auto* c=weights.data()+160*j;
          for(int p=0;p<int(prev.size());++p)for(int step:moves){
            Key k=apply(prev[p].p,step);
            uint64_t x=k; x^=x>>23;x*=0x9e3779b97f4a7c15ULL;x^=x>>32;
            int h=x&(cap-1);
            while(index[h]>=0&&code[h]!=k)h=(h+1)&(cap-1);
            if(index[h]<0){
              long long s=prev[p].score+colscore(k,c,L);
              index[h]=gen.size();code[h]=k;touched.push_back(h);
              gen.push_back({k,s,uint16_t(p)});
            }else{
              BeamState& s=gen[index[h]];
              long long prior=prev[s.parent].score;
              if(prev[p].score>prior)s.score+=prev[p].score-prior,s.parent=p;
            }
          }
          for(int h:touched)index[h]=-1;
          build_nodes+=gen.size();
          if(int(gen.size())>width){
            nth_element(gen.begin(),gen.begin()+width,gen.end(),better);
            gen.resize(width);
          }
          layer[j].assign(gen.begin(),gen.end());
        }
        long long best=neg;int last=0;
        vector<Key> tail(L);
        for(int q=0;q<int(layer[until-1].size());++q){
          auto k=layer[until-1][q].p;long long s=layer[until-1][q].score;
          for(int j=0;j<L;++j){
            k=order_phase(k,j&1,L,rev);
            tail[j]=k;
            s+=colscore(k,weights.data()+160*(until+j),L);
          }
          assert(k==anchor);
          if(s>best){best=s;last=q;copy(tail.begin(),tail.end(),solution.begin()+until);}
        }
        for(int j=until-1;j>=0;--j)solution[j]=layer[j][last].p,last=layer[j][last].parent;
      }
      for(int j=0;j<W;++j)for(int r=0;r<L;++r)
        cell[id(b,j,lane(solution[j],r))]=orient(b*L+r,L+j);
    }
    long long score=0;
    for(int i=0;i<v;++i){
      if(route[i]<0)route[i]=cell[-1-route[i]];
      score+=1LL*i*w[route[i]];
      assert(!i||adjacent(route[i-1],route[i]));
    }
    return {score,move(route)};
  }
