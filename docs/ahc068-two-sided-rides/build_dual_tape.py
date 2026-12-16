from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('output',type=Path)
p.add_argument('--reuse',type=int,choices=(0,1),default=1)
p.add_argument('--audit',type=int,choices=(0,1),default=0)
p.add_argument('--style',type=int,choices=(1,2),default=1)
a=p.parse_args();h=Path(__file__).resolve().parent;s=a.source.read_text()
s=f'#define AHC068_SUFFIX_STYLE {a.style}\n#define AHC068_SUFFIX_REUSE {a.reuse}\n#define AHC068_SUFFIX_AUDIT {a.audit}\n'+s
def put(x,y):
 global s
 assert s.count(x)==1,x
 s=s.replace(x,y)
put('''struct Op{char d;int r,c,h,w;};''','''struct Op{char d;int r,c,h,w;};
// At each common freeze frontier, the two chronological half-tapes and
// the active orientation. The real output stores left + reverse(right).
struct SideCuts{
    vector<int> left,right;
    vector<uint8_t> orientation;
};''')
put('''  vector<Op> solve(bool strip,Clock::time_point deadline,int wide=0)const{''','''  vector<Op> solve(bool strip,Clock::time_point deadline,int wide=0,int cut_from=0,
      const vector<Op>* old_route=nullptr,const SideCuts* old_cut=nullptr,SideCuts* record=nullptr)const{''')
put('''    vector<Op> out,right;
    bool backward=false;
    const bool both=''', '''    vector<Op> out,right;
    bool backward=false;
    if(record){
       record->left.assign(V+1,0);record->right.assign(V+1,0);record->orientation.assign(V+1,0);
    }
    if(cut_from){
       assert(old_route&&old_cut&&record&&!adaptive);
       const int l=old_cut->left[cut_from],r=old_cut->right[cut_from];
       out.assign(old_route->begin(),old_route->begin()+l);
       right.assign(old_route->rbegin(),old_route->rbegin()+r);
       // Apply ordinary position-side moves first; the position and label
       // compositions commute, so their original interleaving is irrelevant.
       for(const auto& o:out)visit_pairs(o,[&](int a,int b){swap(at[a],at[b]);});
       for(int i=0;i<V;++i)pos[at[i]]=i;
       for(const auto& o:right)visit_pairs(o,[&](int a,int b){
          swap(at[pos[a]],at[pos[b]]);swap(pos[a],pos[b]);
       });
       for(int i=0;i<cut_from;++i){
          const int u=order[i];assert(at[u]==u);active[u]=false;
          record->left[i]=old_cut->left[i];
          record->right[i]=old_cut->right[i];
          record->orientation[i]=old_cut->orientation[i];
       }
       backward=old_cut->orientation[cut_from];
       if(backward)swap(at,pos);
    }
    auto save_boundary=[&](int i){
        if(record){
           record->left[i]=out.size();record->right[i]=right.size();record->orientation[i]=backward;
        }
    };
    const bool both=''')
put('''    live_row.fill((1u<<N)-1);live_col.fill((1u<<N)-1);
    auto freeze=''','''    live_row.fill((1u<<N)-1);live_col.fill((1u<<N)-1);
    for(int i=0;i<cut_from;++i){
       int p=order[i];live_row[p/N]&=~(1u<<(p%N));live_col[p%N]&=~(1u<<(p/N));
    }
    auto freeze=''')
put('''    for(int ii=0;ii<V;++ii){
      int target=order[ii];''','''    for(int ii=cut_from;ii<V;++ii){
      save_boundary(ii);
      int target=order[ii];''')
put('''    for(int i=0;i<V;++i)assert(at[i]==i&&pos[i]==i);
    out.insert''','''    for(int i=0;i<V;++i)assert(at[i]==i&&pos[i]==i);
    save_boundary(V);
    out.insert''')
helper=(h/'suffix68.inc').read_text()
assert helper.count('    vector<int> order,cut;')==1
helper=helper.replace('    vector<int> order,cut;','    vector<int> order;\n    SideCuts cut;')
assert helper.count('base.cut[cut]')==1
helper=helper.replace('base.cut[cut]','base.cut.left[cut]+base.cut.right[cut]')
helper=helper.replace('vector<int> pure_cut;','SideCuts pure_cut;')
helper=helper.replace('assert(pure_cut==t.cut&&pure.size()==t.route.size());',
        'assert(pure_cut.left==t.cut.left&&pure_cut.right==t.cut.right&&pure_cut.orientation==t.cut.orientation&&pure.size()==t.route.size());')
i=s.index('int main(){')
s=s[:i]+helper+'\n'+s[i:]
i=s.index('  if constexpr(AHC068_ARM==0||')
j=s.index('  int nf=0,nc=0;',i)
s=s[:i]+'''  suffix68::SearchStats reuse_stats;
  suffix68::search(p,initial,stop,r,best,m,reuse_stats);
'''+s[j:]
put('''<<" two_sides="<<p.two_trials''','''<<" restarts="<<reuse_stats.full<<" suffix_attempt="<<reuse_stats.attempt
      <<" suffix_reused="<<reuse_stats.reused<<" suffix_ops="<<reuse_stats.loaded_ops
      <<" suffix_kept="<<reuse_stats.kept<<" suffix_audited="<<reuse_stats.retied<<" two_sides="<<p.two_trials''')
a.output.write_text(s)
