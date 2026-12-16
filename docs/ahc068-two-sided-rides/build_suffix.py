from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('source',type=Path);p.add_argument('output',type=Path)
p.add_argument('--style',type=int,choices=(1,2),default=1)
p.add_argument('--reuse',type=int,choices=(0,1),default=1)
p.add_argument('--audit',type=int,choices=(0,1),default=0)
a=p.parse_args();h=Path(__file__).resolve().parent;s=a.source.read_text()
def put(x,y):
 global s
 assert s.count(x)==1,x
 s=s.replace(x,y)
put('''  vector<Op> solve(bool strip,Clock::time_point deadline,int wide=0)const{''','''  vector<Op> solve(bool strip,Clock::time_point deadline,int wide=0,int cut_from=0,
      const vector<Op>* old_route=nullptr,const vector<int>* old_cuts=nullptr,vector<int>* cuts=nullptr)const{''')
put('''    vector<Op> out;
    array<array<int,2>,V> lo,hi;''','''    vector<Op> out;
    if(cuts)cuts->assign(V+1,0);
    if(cut_from){
      assert(!adaptive&&old_route&&old_cuts&&cuts);
      const int last=(*old_cuts)[cut_from];
      out.assign(old_route->begin(),old_route->begin()+last);
      for(const auto& o:out)visit_pairs(o,[&](int a,int b){swap(at[a],at[b]);});
      for(int i=0;i<V;++i)pos[at[i]]=i;
      for(int i=0;i<cut_from;++i){
        const int q=order[i];assert(at[q]==q);active[q]=false;(*cuts)[i]=(*old_cuts)[i];
      }
    }
    array<array<int,2>,V> lo,hi;''')
put('''    live_row.fill((1u<<N)-1);live_col.fill((1u<<N)-1);
    auto freeze=''','''    live_row.fill((1u<<N)-1);live_col.fill((1u<<N)-1);
    for(int i=0;i<cut_from;++i){
       int p=order[i];live_row[p/N]&=~(1u<<(p%N));live_col[p%N]&=~(1u<<(p/N));
    }
    auto freeze=''')
put('''    for(int ii=0;ii<V;++ii){
      int target=order[ii];''','''    for(int ii=cut_from;ii<V;++ii){
      if(cuts)(*cuts)[ii]=out.size();
      int target=order[ii];''')
put('''    for(int i=0;i<V;++i)assert(at[i]==i);
    assert(out.size()<=100000);''','''    for(int i=0;i<V;++i)assert(at[i]==i);
    if(cuts)(*cuts)[V]=out.size();
    assert(out.size()<=100000);''')
i=s.index('int main(){')
assert i>0;s=s[:i]+(h/'suffix68.inc').read_text()+'\n'+s[i:]
i=s.index('  if constexpr(AHC068_ARM==0||')
j=s.index('  int nf=0,nc=0;',i)
s=s[:i]+'''  suffix68::SearchStats reuse_stats;
  suffix68::search(p,initial,stop,r,best,m,reuse_stats);
'''+s[j:]
put('''<<" stripes="<<p.work''','''<<" restarts="<<reuse_stats.full<<" suffix_attempt="<<reuse_stats.attempt
      <<" suffix_reused="<<reuse_stats.reused<<" suffix_ops="<<reuse_stats.loaded_ops<<" suffix_kept="<<reuse_stats.kept
      <<" suffix_audited="<<reuse_stats.retied<<" stripes="<<p.work''')
s=f'#define AHC068_SUFFIX_STYLE {a.style}\n#define AHC068_SUFFIX_REUSE {a.reuse}\n#define AHC068_SUFFIX_AUDIT {a.audit}\n'+s
a.output.write_text(s)
