  // Exact shortest in the subspace with one moving stack. Every other stack
  // is stationary; it may be borrowed as support, but never picked up.
  // Home returns can only delete end-runs of the original word, so at most
  // O(height²) distinct words (up to reversal) can be encountered per cell.
  vector<Move> solitary_bridge(const Packed& root,const Packed& target,int cap,
                               const PatchMap& ar,const array<int8_t,V>& home,
                               Clock::time_point end,Stats& st)const{
     array<int,2> diff{};int m=0;
     for(int p=0;p<s;++p)if(root[p]!=target[p]){
        if(m==2)return {};diff[m++]=p;
     }
     if(m==0)return {};
     vector<Move> best;
     for(int j=0;j<m;++j){
        int source=diff[j],dest=m==1?-1:diff[1-j];
        const int len=level(root[source]);
        for(int k=0;k<len;++k){
           if(Clock::now()>=end)break;
           if(unwrap(root[source]&((1u<<(4*k))-1),home[source])!=target[source])continue;
           Packed ground=root;ground[source]=target[source];
           const uint32_t carried=root[source]>>(4*k);
           if(dest>=0&&level(target[dest])<level(ground[dest]))continue;
           struct Node{int p,step,prev;uint32_t word;Move m;};
           vector<Node> q;q.reserve(256);q.push_back({source,0,-1,carried,{}});
           StampSet seen(256);
           // The original source's k may include an exposed home run that
           // will disappear on the first action. Do not mark it as visited.
           ++st.single_trials;
           bool found=false;
           for(int i=0;i<int(q.size());++i){
              const auto a=q[i];const int n=level(a.word);
              if(a.step>=cap)break;
              if((i&63)==0&&Clock::now()>=end)break;
              const int maxk=i==0?k:level(ground[a.p]);
              int expose=0;
              if(i&&home[a.p])for(uint32_t x=a.word;x&&int(x&15)==home[a.p];x>>=4)++expose;
              for(int leave=0;leave<=min(expose,n-1)&&!found;++leave){
                 const int k2=maxk+leave;
                 const uint32_t active=reversed_stack(a.word>>(4*leave),n-leave);
                 for(int d=0;d<4&&!found;++d)for(int z=0;z<=k2&&!found;++z){
                    int p=ar[a.p][d][z];if(p<0)break;
                    const int u=level(ground[p]);if(u+n-leave>8)continue;
                    const uint32_t after=unwrap(active,home[p]);
                    const Move op{short(a.p),uint8_t(k2),uint8_t(d),uint8_t(z+1)};
                    bool okay=dest<0?!after:dest==p&&((ground[p]|(after<<(4*u)))==target[p]);
                    if(okay){
                       vector<Move> z0{op};
                       for(int a0=i;a0>0;a0=q[a0].prev)z0.push_back(q[a0].m);
                       reverse(z0.begin(),z0.end());
                       assert(int(z0.size())==a.step+1);
                       best=move(z0);cap=best.size()-1;found=true;break;
                    }
                    if(!after||a.step+1>=cap)continue;
                    uint64_t key=uint64_t(after)<<9|p;
                    // StampSet uses low bits; use statically mixed keys to
                    // avoid clustering the many orientations at one cell.
                    key=(key^(key>>30))*0xbf58476d1ce4e5b9ull;
                    key=(key^(key>>27))*0x94d049bb133111ebull;key^=key>>31;
                    if(seen.insert(key))q.push_back({p,a.step+1,i,after,op});
                 }
              }
           }
        }
     }
     if(!best.empty()){++st.single_accept;}
     return best;
  }
