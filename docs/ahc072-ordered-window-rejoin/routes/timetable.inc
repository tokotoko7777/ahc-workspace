  struct Timed {
     Unit u;
     bitset<V> needs,blocks,near,points;
     vector<uint8_t> pickup;
  };
  Timed dependencies(Unit x)const{
     Timed a;a.u=move(x);
     for(int p:a.u.nodes)a.points[p]=true;
     int carrying=0;bitset<V> got;
     for(auto m:a.u.ops){
        int to=take_step(m.p,m.d,m.z);
        bool pick=a.points[m.p]&&!got[m.p]&&m.k==0;
        a.pickup.push_back(pick);
        if(pick){got[m.p]=true;++carrying;}
        if(m.z>=2&&!a.points[m.p])a.needs[m.p]=true;
        if(carrying==8)a.blocks[to]=true;
        a.near[m.p]=a.near[to]=true;
        for(int d=0;d<4;++d)for(int p:{int(m.p),to})if(ray[p][d][0]>=0)a.near[ray[p][d][0]]=true;
     }
     assert(got==a.points);
     return a;
  }
  Timed adapt_timetable(const Timed& prior,Sheet& g)const{
     auto a=prior;
     for(int i=0;i<int(a.u.ops.size());++i){
        auto& m=a.u.ops[i];
        if(a.pickup[i]){
           assert(g[m.p]>=0);g[m.p]=-1;
        }
        m.k=uint8_t(g[m.p]>=0);
        if(m.z>m.k+1)abort();
     }
     return a;
  }
  vector<Move> support_timetable(const vector<Move>& input,Clock::time_point end,Stats& st,
                                 uint32_t seed,int attempts=-1,int kind=SCHEDULE_MODE)const{
     auto original=dissect(input);
     vector<Timed> schedule;
     for(auto& u:original)schedule.push_back(dependencies({move(u.nodes),move(u.moves)}));
     mt19937 gen(seed);
     auto rnd=[&](int q){return int(gen()%q);};
     bitset<V> original_live;for(int p=0;p<s;++p)if(g0[p]>=0)original_live[p]=true;
     vector<Sheet> prefix;
     vector<bitset<V>> alive;
     vector<int> order;
     int attempts_done=0;
     auto rebuild=[&](){
         prefix.clear();alive.clear();
         prefix.push_back(g0);alive.push_back(original_live);
         for(auto& a:schedule){
            auto n=prefix.back();for(int i:a.u.nodes)n[i]=-1;
            prefix.push_back(n);alive.push_back(alive.back()&~a.points);
         }
     };
     rebuild();
     for(int iter=0;Clock::now()<end&&(attempts<0||iter<attempts);++iter){
         if(schedule.size()<2)break;
         int n0=schedule.size(),i=rnd(n0),j=rnd(n0);
         if(iter%2==0){
            int a=rnd(n0);
            if(schedule[a].u.ops.size()>schedule[i].u.ops.size())i=a;
         }
         if(i==j)continue;
         const int lo=min(i,j),hi=max(i,j),len=hi-lo+1;
         order.resize(len);iota(order.begin(),order.end(),lo);
         const bool swap0=iter%4==0;
         if(swap0)swap(order.front(),order.back());
         else if(i<j)rotate(order.begin(),order.begin()+1,order.end());
         else rotate(order.begin(),order.end()-1,order.end());
         array<bool,V> ignored{};
         (void)ignored;
         auto g=prefix[lo];
         auto left=alive[lo];
         int before=0,after=0;
         for(int q=lo;q<=hi;++q)before+=schedule[q].u.ops.size();
         vector<optional<Timed>> changed(len);
         bool ok=true, any=false;
         ++attempts_done;++st.schedule_trials;
         for(int q=0;q<len;++q){
            if((q&7)==0&&Clock::now()>=end){ok=false;break;}
            const Timed& a=schedule[order[q]];
            const bool split=(a.needs&~left).any()||(a.blocks&left).any();
            const auto extra=left&~alive[order[q]];
            const auto absence=alive[order[q]]&~left;
            // Presence enables leaps. Absence can enable high-payload landings.
            const bool relevant=(extra&a.near).any()||(a.u.nodes.size()==8&&(absence&a.near).any());
            if(split||order[q]==i||(kind==2)||(kind!=3&&relevant)){
               auto work=g;
               Unit z{a.u.nodes,{}};
               ++st.schedule_rebuild;
               if(!packet_path(z.nodes,work,z.ops)){ok=false;break;}
               if(split||z.ops.size()<a.u.ops.size()){
                  const int net=int(a.u.ops.size())-int(z.ops.size());
                  st.schedule_routegain+=max(0,net);
                  changed[q]=dependencies(move(z));any=true;
               }
            }
            after+=int(changed[q]?changed[q]->u.ops.size():a.u.ops.size());
            for(int p:a.u.nodes)g[p]=-1;
            left&=~a.points;
         }
         if(!ok||!any||after>=before)continue;
         auto restore=prefix[lo];
         vector<Timed> out;out.reserve(len);
         vector<Move> proof;
         for(int q=0;q<len;++q){
            Timed u=adapt_timetable(changed[q]?*changed[q]:schedule[order[q]],restore);
            proof.insert(proof.end(),u.u.ops.begin(),u.u.ops.end());
            out.push_back(move(u));
         }
         assert(restore==prefix[hi+1]);
         if(!boundary_ok(prefix[lo],prefix[hi+1],proof))abort();
         ++st.schedule_accept;st.schedule_gain+=before-after;st.schedule_maxspan=max(st.schedule_maxspan,len);
         move(out.begin(),out.end(),schedule.begin()+lo);rebuild();
     }
     vector<Move> final;
     for(const auto& a:schedule)final.insert(final.end(),a.u.ops.begin(),a.u.ops.end());
     return final;
  }
