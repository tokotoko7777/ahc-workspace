  struct ClusterStats {int pure=0, mixed=0, probes=0, gain=0, people=0;};
  vector<Move> cluster_construct(Clock::time_point end,uint32_t seed,ClusterStats& st)const{
     auto g=g0;
     mt19937 gen(seed);
     vector<Move> output;
     auto md=[&](int a,int b){return abs(a/n-b/n)+abs(a%n-b%n);};
     Stats stats;
     for(int z=0;z<n*n;++z){
        if(Clock::now()>=end)return {};
        const int head=first(g,gen,z%3==0);
        if(head<0)return output;
        const int c=g[head],ha=homes[c];
        auto base=g;vector<Move> pure;
        greedy_caravan(head,base,pure,7);
        vector<int> first_group;
        bitset<V> marked;
        for(auto m:pure)if(!m.k&&g[m.p]==c&&base[m.p]<0&&!marked[m.p]){
           marked[m.p]=true;first_group.push_back(m.p);
        }
        assert(!first_group.empty());
        struct Offer {int p,dist;};
        vector<Offer> candidates;
        for(int p=0;p<s;++p)if(g[p]>=0&&g[p]!=c){
           int q=20;
           for(int a:first_group)q=min(q,md(p,a));
           const int hc=homes[g[p]];
           // Prefer neighbors whose trip can share a prefix; distant goals are
           // allowed if the first is plausibly on the route to the second.
           const int co=max(0,md(ha,hc)-max(d0[c][head],d0[g[p]][p]));
           if(q>4||co>6)continue;
           candidates.push_back({p,q*8+co*3+(int)(gen()%9)});
        }
        sort(candidates.begin(),candidates.end(),[](auto a,auto b){return tie(a.dist,a.p)<tie(b.dist,b.p);});
        if(candidates.size()>4)candidates.resize(4);
        double val=0;vector<Move> best;Route final_nodes;
        bitset<12> used;
        for(const auto [p,dummy]:candidates){
           const int color=g[p];if(used[color])continue;used[color]=true;
           Route u=first_group;
           if(u.size()>5)u.resize(5);
           Route v{p};
           for(int count=0;count<2&&u.size()+v.size()<8;++count){
              int q=-1,cost=30;
              for(int r=0;r<s;++r)if(g[r]==color&&find(v.begin(),v.end(),r)==v.end()){
                 int wr=md(r,v.back())+d0[color][r]/4;
                 if(wr<cost){q=r;cost=wr;}
              }
              if(q<0||md(q,v.back())>4)break;
              v.push_back(q);
           }
           Route group=u;group.insert(group.end(),v.begin(),v.end());
           if(group.size()>7)continue;
           int bound=100000;
           for(int rev=0;rev<4;++rev){
              auto a0=u,b0=v;
              if(rev&2)reverse(a0.begin(),a0.end());
              if(rev&1)reverse(b0.begin(),b0.end());
              auto stock=g;vector<Move> t;
              if(packet_path(a0,stock,t)&&packet_path(b0,stock,t))bound=min(bound,int(t.size()));
              stock=g;t.clear();
              if(packet_path(b0,stock,t)&&packet_path(a0,stock,t))bound=min(bound,int(t.size()));
           }
           if(bound>1000||Clock::now()>=end)continue;
           ++st.probes;
           auto x=cargo_beam(group,g,bound,min(end,Clock::now()+chrono::microseconds(2700)),stats,12);
           if(x.empty())continue;
           const double model=double(bound-x.size())/(1.0+sqrt(double(group.size())));
           if(model<=val)continue;
           val=model;
           best=move(x);final_nodes=move(group);
           st.gain+=bound-best.size();
        }
        if(best.empty()){++st.pure;g=base;output.insert(output.end(),pure.begin(),pure.end());}
        else{
           auto after=g;for(int q:final_nodes)after[q]=-1;
           if(!boundary_ok(g,after,best))abort();
           ++st.mixed;st.people+=final_nodes.size();g=after;
           output.insert(output.end(),best.begin(),best.end());
        }
     }
     return {};
  }
