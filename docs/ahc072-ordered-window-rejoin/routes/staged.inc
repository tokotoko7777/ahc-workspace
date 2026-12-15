  // Reverse distance, not allowing the still-loaded color to arrive at its
  // home before the remaining designated pickups.
  Sheet staged_back(int h,const Sheet& g,int forbidden)const{
     Sheet dist;dist.fill(-1);dist[h]=0;
     short q[V];q[0]=h;int end=1;
     for(int i=0;i<end;++i){
        int u=q[i];
        for(int d=0;d<4;++d)for(int z=0;z<2;++z){
           int v=ray[u][d][z];
           if(v<0||v==forbidden||dist[v]>=0||(z&&g[v]<0))continue;
           dist[v]=dist[u]+1;q[end++]=v;
        }
     }
     return dist;
  }
  MixedResult staged_order(const Route& prefix,const Route& suffix,const Sheet& before,
                           int first,int last,int bound,Clock::time_point end)const{
     const int ha=homes[first],hb=homes[last];
     if(prefix.size()<2 || suffix.empty() || prefix.size()>8)return {};
     int at=prefix.front(),n=1,cntA=before[at]==first,cntB=1-cntA;
     auto g=before;g[at]=-1;
     struct Payload{int pattern=-1;vector<Move> ops;};
     array<Payload,2> path;path[cntB].pattern=cntB;
     auto reversed=[](int p,int len){
        int out=0;for(int j=0;j<len;++j)out=(out<<1)|(p>>j&1);
        return out;
     };
     for(int i=1;i<int(prefix.size());++i){
        if(Clock::now()>=end)return {};
        const int v=prefix[i],k=g[v]==last;
        if(g[v]!=first&&g[v]!=last)return {};
        int required=-1;
        if(cntA&&cntB)required=k!=(path[0].pattern>=0?0:1);
        const auto a=parity_search(at,v,ha,hb,n,g,required);
        array<Payload,2> next;
        for(int parity=0;parity<2;++parity)if(a.dist[2*v+parity]>=0){
           auto leg=parity_route(at,2*v+parity,a,g);
           for(const auto& opt:path)if(opt.pattern>=0){
              const int p=k+2*(parity?reversed(opt.pattern,n):opt.pattern);
              if(popcount(unsigned(p^(p>>1))&((1u<<n)-1u))>1)continue;
              auto& dst=next[p&1];
              if(dst.pattern<0||opt.ops.size()+leg.size()<dst.ops.size()){
                 dst=opt; dst.pattern=p;dst.ops.insert(dst.ops.end(),leg.begin(),leg.end());
              }
           }
        }
        if(next[0].pattern<0&&next[1].pattern<0)return {};
        path=move(next);g[v]=-1;at=v;++n;cntA+=k==0;cntB+=k==1;
     }
     if(!cntA||!cntB||cntB+suffix.size()>8)return {};
     // Suffix all starts at the identical state just after the first remaining
     // pickup. Thus price where the boosted split lands by reverse distance.
     const int join=suffix.front();
     if(g[join]!=last)return {};
     const auto to_join=staged_back(join,g,hb);
     const auto reach=parity_search(at,-1,ha,hb,n,g);
     int land=-1,tag=-1,bsplit=0,cost=INT_MAX/4;
     const Payload* use=nullptr;
     Move launch{};
     for(int p=0;p<2;++p)if(reach.dist[2*ha+p]>=0){
         for(const auto& z:path)if(z.pattern>=0){
            const bool need_split=(z.pattern>>(p?0:n-1))&1;
            const int base=z.ops.size()+reach.dist[2*ha+p];
            if(!need_split){
               if(to_join[ha]>=0&&base+to_join[ha]<cost){
                  land=ha;tag=2*ha+p;cost=base+to_join[ha];bsplit=0;use=&z;
               }
            }else{
               for(int d=0;d<4;++d)for(int l=1;l<=cntA+1;++l){
                  const int q=take_step(ha,d,l);if(q<0)break;
                  if(to_join[q]>=0&&base+1+to_join[q]<cost){
                     land=q;tag=2*ha+p;cost=base+1+to_join[q];bsplit=1;use=&z;
                     launch={short(ha),uint8_t(cntA),uint8_t(d),uint8_t(l)};
                  }
               }
            }
         }
     }
     if(land<0||cost+int(suffix.size())>=bound)return {};
     auto seq=use->ops;
     auto a=parity_route(at,tag,reach,g);
     seq.insert(seq.end(),a.begin(),a.end());
     if(bsplit)seq.push_back(launch);
     a=finish_block(land,join,g,to_join);
     seq.insert(seq.end(),a.begin(),a.end());assert(int(seq.size())==cost);
     int block=cntB+1;g[join]=-1;at=join;
     for(int j=1;j<int(suffix.size());++j){
        const int q=suffix[j];if(g[q]!=last||Clock::now()>=end)return {};
        auto rp=search(at,hb,g,true,q);
        if(rp.dist[q]<0||int(seq.size())+rp.dist[q]+int(suffix.size())-j>=bound)return {};
        follow(seq,at,q,rp,g);g[q]=-1;at=q;++block;
     }
     auto tail=search(at,hb,g,true,hb,block==8);
     if(tail.dist[hb]<0||int(seq.size())+tail.dist[hb]>=bound)return {};
     follow(seq,at,hb,tail,g);
     return {move(seq),bsplit};
  }
