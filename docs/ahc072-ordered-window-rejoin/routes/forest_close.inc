  vector<Move> finish_packets(const Packed& board,const vector<int>& starts,const PatchMap& ar,
                              const array<int8_t,V>& home,Clock::time_point deadline)const{
     vector<Move> best;
     int best_value=0,attempts=0;
     for(int src:starts){
        const int height=level(board[src]);
        for(int k:{0,height-1}){
           if(k!=0&&height==1)continue;
           if(k==0&&height==1&&best_value>0&&attempts>20)continue;
           const uint32_t cargo=board[src]>>(4*k);
           const int cap=height-k;
           const uint32_t words[2]={cargo,reversed_stack(cargo,cap)};
           const int goalc[2]={int(words[0]>>(4*(cap-1)))-1,int(words[1]>>(4*(cap-1)))-1};
           int matched[2]={};
           for(int t=0;t<2;++t)for(int j=cap-1;j>=0&&int((words[t]>>(4*j))&15)==goalc[t]+1;--j)++matched[t];
           int destinations[2]={homes[goalc[0]],homes[goalc[1]]};
           if(level(board[destinations[0]])+cap>8&&level(board[destinations[1]])+cap>8)continue;
           ++attempts;
           array<int16_t,2*V> dist,pre;
           array<uint8_t,2*V> direction,length;
           dist.fill(-1);
           short q[2*V]; q[0]=2*src;dist[q[0]]=0;
           int last=1,reach=0;
           for(int i=0;i<last;++i){
              const int code=q[i],p=code/2,step=dist[code],parity=code&1;
              if(step&&p==destinations[parity]){
                 // Exact retained count; all other vertices are just supports.
                 const int v=(1024*matched[parity]+32*cap)/(step+1);
                 if(v>best_value){
                    best_value=v;best.clear();
                    for(int a=code;a!=2*src;a=pre[a]){
                       int b=pre[a]/2;
                       best.push_back({short(b),uint8_t(b==src?k:level(board[b])),direction[a],length[a]});
                    }
                    reverse(best.begin(),best.end());
                 }
                 if(++reach==2)break;
                 continue;
              }
              if(step&&best_value>0&&1024*max(matched[0],matched[1])+32*cap<=best_value*(step+1))break;
              int max_jump=1+(p==src?k:level(board[p]));
              for(int d=0;d<4;++d)for(int z=0;z<max_jump;++z){
                 int v=ar[p][d][z];if(v<0)break;
                 if(v==src||level(board[v])+cap>8)continue;
                 const int at=2*v+(parity^1);if(dist[at]>=0)continue;
                 dist[at]=step+1;pre[at]=code;direction[at]=d;length[at]=z+1;q[last++]=at;
              }
           }
        }
        if((attempts>=22&&best_value>0)||Clock::now()>=deadline)break;
     }
     return best;
  }
