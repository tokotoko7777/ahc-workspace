    if(stage){
       if(u.size()+v.size()>=3){
          vector<Route> pure;for(int i=lo+1;i<hi;++i)pure.push_back(a[i].nodes);
          for(int order=0;order<2 && Clock::now()<end;++order){
             const auto &done=order?v:u,&cont=order?u:v;
             const int c0=order?cb:ca,c1=order?ca:cb;
             const int bmax=min(8-int(done.size()),int(cont.size())-1);
             if(bmax<=0)continue;
             // Change which pickup belongs before/after first home, rather than
             // setting leftover slimes aside as an independent same-color trip.
             for(int late=0;late<2&&Clock::now()<end;++late){
                Sheet g=before;vector<Unit> rest;int rs=0;bool ok=true;
                if(late)for(const auto& x:pure){
                   Unit q{x,{}};
                   if(!packet_path(x,g,q.ops)){ok=false;break;}
                   rs+=q.ops.size();rest.push_back(move(q));
                }
                if(!ok)continue;
                for(int var=0;var<4&&Clock::now()<end;++var){
                   Route seq=cont;
                   if(var&2)reverse(seq.begin(),seq.end());
                   int nt=(var&1)?min(3,bmax):1;
                   if(nt==1&&(var&1))continue;
                   Route first0(seq.begin(),seq.begin()+nt),last(seq.begin()+nt,seq.end());
                   first0.insert(first0.end(),done.begin(),done.end());
                   ++st.stage_trials;
                   auto x=staged_order(first0,last,g,c0,c1,old-rs-best.gain,end);
                   if(x.ops.empty()&&var==0&&Clock::now()<end){
                      rotate(first0.begin(),first0.begin()+nt,first0.end());
                      ++st.stage_trials;
                      x=staged_order(first0,last,g,c0,c1,old-rs-best.gain,end);
                   }
                   if(x.ops.empty())continue;
                   ++st.stage_completions;
                   Route all=first0;all.insert(all.end(),last.begin(),last.end());
                   vector<Unit> kept=rest;
                   int total=rs+x.ops.size();
                   kept.push_back({all,move(x.ops),true,x.split});
                   if(!late){
                      Sheet a0=g;
                      for(int t:all)a0[t]=-1;
                      for(const auto& p:pure){
                         Unit q{p,{}};if(!packet_path(p,a0,q.ops)){total=old+1;break;}
                         total+=q.ops.size();kept.push_back(move(q));
                      }
                   }
                   if(old-total<=best.gain)continue;
                   vector<Move> out;
                   for(const auto& w:kept)out.insert(out.end(),w.ops.begin(),w.ops.end());
                   if(!boundary_ok(before,after,out))abort();
                   best={move(kept),old-total,x.split,2};
                }
             }
          }
       }
    }
