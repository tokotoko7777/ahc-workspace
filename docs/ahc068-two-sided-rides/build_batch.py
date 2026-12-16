from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('output',type=Path)
p.add_argument('--style',type=int,choices=(1,2),default=1);a=p.parse_args()
s=a.source.read_text()
def put(x,y):
 global s
 assert s.count(x)==1,x
 s=s.replace(x,y)
s=f'#define AHC068_BATCH {a.style}\n'+s
put('''     onside=0,same_rider=0,native_budget=0,look_cost=0,peel_wrap=0;''','''     onside=0,same_rider=0,native_budget=0,look_cost=0,peel_wrap=0,batch_probes=0,batches=0,placed_together=0;''')
put('''      int target=order[ii];''','''      int target=order[ii];bool batch_mode=AHC068_BATCH&&novel&&adaptive&&wide>=3;''')
put('''        const int p=tree_parent[target];if(p>=0)--children[p];
      }
      if(pos[target]==target){active[target]=false;continue;}''','''      }
      auto update_tree=[&]{if(adaptive){const int p=tree_parent[target];if(p>=0)--children[p];}};
      if(pos[target]==target){update_tree();active[target]=false;continue;}''')
put('''      const int source=pos[target];
      array<int,V> parent,queue,layer;''','''      Op joint{};int joint_marks=0;
      if(batch_mode&&(AHC068_BATCH==2?ii%4==0:ii%2==0)){
        ++batch_probes;int high=INT_MIN,choice=-1;
        for(int goal:order)if(active[goal]&&!children[goal]&&pos[goal]!=goal){
           const int src=pos[goal];
           if((src/N!=goal/N)&&(src%N!=goal%N))continue;
           const int d=src/N!=goal/N,x=d?src/N:src%N,y=d?goal/N:goal%N;
           const int orth=d?src%N:src/N,len=abs(x-y),offset=d?N*len:len;
           const auto room=half_swap_interval_starts(lo[src][d],hi[src][d],x,y);
           if(!room)continue;
           for(int t=room->first;t<=room->second;++t){
             int gains[5]{},marks[5]{},reach[5]{};
             for(int j=orth-2;j<=orth+2;++j){
                 if(j<0||j>=N)continue;
                 const int slot=j-orth+2,head=d?t*N+j:j*N+t;
                 if(!active[head]||lo[head][d]>t||hi[head][d]<t+2*len)continue;
                 reach[slot]=1;
                 for(int k=0;k<len;++k){
                     const int a=head+k*(d?N:1),b=a+offset;
                     int x=at[a],y=at[b];
                     gains[slot]+=gd[a][x]+gd[b][y]-gd[b][x]-gd[a][y];
                     marks[slot]+=(x==b&&!children[b])+(y==a&&!children[a]);
                 }
             }
             for(int first=2;first>=0;--first){
               const int left=orth+first-2;
               if(!reach[first]||left<0)break;
               if(first<2&&((orth_walls[d][left]>>t)&((1u<<(2*len))-1u)))break;
               int gain=0,count=0;
               for(int last=first;last<=4;++last){
                 const int right=orth+last-2;
                 if(!reach[last]||right>=N)break;
                 if(last>first&&((orth_walls[d][right-1]>>t)&((1u<<(2*len))-1u)))break;
                 gain+=gains[last];count+=marks[last];
                 if(last<2||count<2||gain<0)continue;
                 const int key=gain+20*count+gd[home][goal]/3;
                 if(key>high){
                   high=key;choice=goal;joint_marks=count;
                   joint={d?'V':'H',d?t:left,d?left:t,d?2*len:last-first+1,d?last-first+1:2*len};
                 }
               }
             }
           }
        }
        if(choice>=0){target=choice;++batches;placed_together+=joint_marks;}
      }
      update_tree();
      const int source=pos[target];
      array<int,V> parent,queue,layer;''')
put('''        auto first=frontier(p0,check);
        int selected=0;''','''        auto first=joint_marks?std::array<MoveEval,3>{MoveEval{target,0,joint},{},{}}:frontier(p0,check);
        int selected=0;''')
put('''    p.novel=AHC068_PEEL?round%2==1:AHC068_LOOK!=0;
    if(round==0&&!adapt)p.make_order(210,12,false);
    else p.make_order(round==0?210:r.next()%V,r.next(),adapt);''','''    p.novel=AHC068_BATCH||AHC068_PEEL?round%2==1:AHC068_LOOK!=0;
    const bool batch=AHC068_BATCH&&p.novel;
    if(round==0&&!adapt)p.make_order(210,12,batch);
    else p.make_order(round==0?210:r.next()%V,r.next(),adapt||batch);''')
put('''<<" wide="<<p.widened<<" peels="<<p.peel_wrap''','''<<" wide="<<p.widened<<" peels="<<p.peel_wrap<<" batch_probe="<<p.batch_probes<<" batches="<<p.batches<<" joint_arrivals="<<p.placed_together''')
a.output.write_text(s)
