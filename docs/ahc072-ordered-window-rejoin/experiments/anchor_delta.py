#!/usr/bin/env python3
from pathlib import Path
import sys
s=Path(sys.argv[1]).read_text()
def r(a,b):
 global s
 assert s.count(a)==1,a
 s=s.replace(a,b)
r('struct AnchorStats{int valued=0, tried=0, wins=0, gain=0, predicted=0, real_riding=0;};',
  'struct AnchorStats{int valued=0, tried=0, wins=0, gain=0, predicted=0, real_riding=0,reuse=0,repairs=0;};')
r('''              auto order=a; // no write to surviving plan until exact replay passes
              auto& initial=order[l].nodes;''',
'''              vector<Packet> order(a.begin()+l,a.begin()+min(n,r+1));
              auto& initial=order[0].nodes;''')
r('auto& v=order[r].nodes;int sel=0,cost=INT_MAX;','auto& v=order[r-l].nodes;int sel=0,cost=INT_MAX;')
r('''                 auto& u=order[q];u.moves.clear();
                 if(!packet_path(u.nodes,g,u.moves)){ok=false;break;}
                 next+=u.moves.size();proof.insert(proof.end(),u.moves.begin(),u.moves.end());''',
'''                 auto& u=order[q-l];
                 bool reprice=q==l||q==r;
                 if(!reprice){
                    // Only p is newly occupied in every intermediate packet.
                    // Non-full unchanged paths never become illegal from it.
                    reprice=(benefits[p][q]>benefits[p][q-1]);
                    if(!reprice&&u.nodes.size()==8){
                       for(auto m:u.moves)if(take_step(m.p,m.d,m.z)==p){reprice=true;break;}
                    }
                 }
                 if(reprice){
                    ++st.repairs;u.moves.clear();
                    if(!packet_path(u.nodes,g,u.moves)){ok=false;break;}
                 }else{
                    for(auto& m:u.moves)if(m.p==p){
                       assert(g[p]>=0&&m.k==0&&m.z==1);m.k=1;
                    }
                    for(int v:u.nodes)g[v]=-1;
                    ++st.reuse;
                 }
                 next+=u.moves.size();proof.insert(proof.end(),u.moves.begin(),u.moves.end());''')
r('''        best.erase(remove_if(best.begin(),best.end(),[](const Packet& q){return q.nodes.empty();}),best.end());
        a=move(best);''',
'''        best.erase(remove_if(best.begin(),best.end(),[](const Packet& q){return q.nodes.empty();}),best.end());
        auto at=a.erase(a.begin()+begin,a.begin()+min(int(a.size()),end+1));
        a.insert(at,make_move_iterator(best.begin()),make_move_iterator(best.end()));''')
r('<<" anchor_gain="<<anchor.gain','<<" anchor_gain="<<anchor.gain<<" anchor_reused="<<anchor.reuse<<" anchor_repairs="<<anchor.repairs')
Path(sys.argv[2]).write_text(s)
