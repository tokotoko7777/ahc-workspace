from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('source',type=Path);p.add_argument('output',type=Path)
p.add_argument('--style',type=int,choices=(1,2,3),default=1)
a=p.parse_args();s=f'#define AHC068_SIDE {a.style}\n'+a.source.read_text()
def put(x,y):
 global s
 assert s.count(x)==1,x
 s=s.replace(x,y)
put('''     onside=0,same_rider=0,native_budget=0,look_cost=0,peel_wrap=0;''','''     onside=0,same_rider=0,native_budget=0,look_cost=0,peel_wrap=0,
        two_switches=0,two_right=0,two_shorter=0,two_trials=0,two_ties=0;''')
put('''    vector<Op> out;
    array<array<int,2>,V> lo,hi;''','''    vector<Op> out,right;
    bool backward=false;
    const bool both=novel&&wide>=3&&(AHC068_SIDE==3?(ordering_seed%3!=1):true);
    array<array<int,2>,V> lo,hi;''')
put('''      const int source=pos[target];
      array<int,V> parent,queue,layer;''','''      int source=pos[target],dual_source=at[target];
      array<int,V> parent,queue,layer;''')
put('''      for(int head=0;head<count&&parent[source]<0;++head){''','''      for(int head=0;head<count&&parent[source]<0&&(!both||parent[dual_source]<0);++head){''')
put('''      assert(parent[source]>=0);
      int move_number=0,''','''      assert(parent[source]>=0||(both&&parent[dual_source]>=0));
      auto flip_side=[&]{
          swap(at,pos);backward=!backward;
          source=pos[target];dual_source=at[target];
      };
      bool even_choice=false;
      if(both){
          ++two_trials;
          if(parent[source]<0||(parent[dual_source]>=0&&layer[dual_source]<layer[source])){
             flip_side();++two_shorter;++two_switches;
          }else if(AHC068_SIDE>=2&&parent[dual_source]>=0&&layer[dual_source]==layer[source]&&dual_source!=source){
             even_choice=true;++two_ties;
          }
      }
      int move_number=0,''')
put('''      for(int p0=source;p0!=target;){
        const bool check=AHC068_LOOK''','''      if(even_choice){
          const int value=frontier(source,false)[0].merit;
          flip_side();
          const int alternate=frontier(source,false)[0].merit;
          if(alternate<=value+(AHC068_SIDE==3?2:0))flip_side();else ++two_switches;
      }
      for(int p0=source;p0!=target;){
        const bool check=AHC068_LOOK''')
put('''        assert(q_final>=0);out.push_back(op);++moves;''','''        assert(q_final>=0);
        if(backward){right.push_back(op);++two_right;}else out.push_back(op);
        ++moves;''')
put('''    for(int i=0;i<V;++i)assert(at[i]==i);
    assert(out.size()<=100000);''','''    for(int i=0;i<V;++i)assert(at[i]==i&&pos[i]==i);
    out.insert(out.end(),right.rbegin(),right.rend());
    assert(out.size()<=100000);''')
put('''<<" stripes="<<p.work''','''<<" two_sides="<<p.two_trials<<" side_flips="<<p.two_switches
      <<" side_short="<<p.two_shorter<<" side_ties="<<p.two_ties<<" side_right="<<p.two_right<<" stripes="<<p.work''')
a.output.write_text(s)
