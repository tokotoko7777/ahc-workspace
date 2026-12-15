#!/usr/bin/env python3
from pathlib import Path
import sys
s=Path(sys.argv[1]).read_text()
def r(a,b):
 global s
 assert s.count(a)==1,a
 s=s.replace(a,b)
r('   const int m=nodes.size();if(m<3||m>8||bound<=m||Clock::now()>=end)return {};','   const int m=nodes.size();if(m<3||m>(repartition?10:8)||bound<=m||Clock::now()>=end)return {};')
r('Stats& st)const{\n     const int m=nodes.size();if(m<3||m>(repartition?', 'Stats& st,bool repartition=false)const{\n     const int m=nodes.size();if(m<3||m>(repartition?')
r('        const int cargo=popcount(unsigned(mask)),anchor=mask&-mask,t=mask^anchor;',
  '        const int cargo=popcount(unsigned(mask)),anchor=mask&-mask,t=mask^anchor;\n        if(cargo>8)continue;')
r('     if(dp[all*s+h]>=bound)return {};\n     ++st.tree_relaxed;', '''     vector<int> parts;
     if(repartition){
        vector<int> cost(all+1,inf),group(all+1);
        cost[0]=0;
        for(int i=1;i<=all;++i){
          const int bit=i&-i,t=i^bit;
          if((i&15)==0&&Clock::now()>=end)return {};
          for(int b=t;;b=(b-1)&t){
             const int j=b|bit;
             if(cost[i^j]+dp[j*s+h]<cost[i]){cost[i]=cost[i^j]+dp[j*s+h];group[i]=j;}
             if(!b)break;
          }
        }
        if(cost[all]>=bound)return {};
        for(int left=all;left;left^=group[left])parts.push_back(group[left]);
     }else{
        if(dp[all*s+h]>=bound)return {};
        parts.push_back(all);
     }
     ++st.tree_relaxed;''')
r('''        if(schedule(schedule,all,h)&&int(out.size())<bound && boundary_ok(before,after,out)){''','''        auto order=parts;
        if(reverse0)reverse(order.begin(),order.end());
        bool okay=true;for(int part:order)if(!schedule(schedule,part,h)){okay=false;break;}
        if(okay&&int(out.size())<bound && boundary_ok(before,after,out)){''')
r('''     sort(index.begin(),index.end(),[&](int i,int j){''',
'''     vector<bool> done(a.size());
     if constexpr(TREE_MODE==4)for(int i=0;i+1<int(a.size())&&Clock::now()<end;++i){
        if(done[i] || g0[a[i].nodes[0]]!=g0[a[i+1].nodes[0]])continue;
        Route nodes=a[i].nodes;nodes.insert(nodes.end(),a[i+1].nodes.begin(),a[i+1].nodes.end());
        if(nodes.size()>10||nodes.size()<3)continue;
        const int old=a[i].moves.size()+a[i+1].moves.size();
        auto cap=min(end,Clock::now()+chrono::microseconds(nodes.size()<=7?8000:17000));
        ++st.tree_trials;
        auto x=tree_packet(nodes,before[i],old,cap,st,true);
        if(x.empty())continue;
        st.tree_gain+=old-x.size();a[i].moves=move(x);a[i+1].moves.clear();done[i]=done[i+1]=true;
     }
     sort(index.begin(),index.end(),[&](int i,int j){''')
r('''     for(int i:index){
        if(Clock::now()>=end)break;''','''     for(int i:index){
        if(Clock::now()>=end)break;
        if(done[i])continue;''')
Path(sys.argv[2]).write_text(s)
