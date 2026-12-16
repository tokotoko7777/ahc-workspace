from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('output',type=Path);p.add_argument('--wide',type=int,default=3)
a=p.parse_args();s=a.source.read_text();s=f'#define AHC068_TERMINAL_COUNT {a.wide}\n'+s
def put(x,y):
 global s
 assert s.count(x)==1,x
 s=s.replace(x,y)
put('''namespace suffix68 {
struct SearchStats''','''namespace suffix68 {
struct Candidate{
    vector<Op> path;
    uint64_t signature;
};
uint64_t fingerprint(const vector<Op>& op){
    uint64_t h=1469598103934665603ULL;
    for(const auto& q:op)h=(h^Fusion::code(q))*1099511628211ULL;
    return h;
}
void save_finalist(const vector<Op>& op,vector<Candidate>& pool){
    if(pool.size()==AHC068_TERMINAL_COUNT&&op.size()>pool.back().path.size())return;
    const auto sig=fingerprint(op);
    for(const auto& x:pool)if(sig==x.signature)return; // candidate diversity only, not proof
    if(pool.size()==AHC068_TERMINAL_COUNT)pool.pop_back();
    pool.push_back({op,sig});
    stable_sort(pool.begin(),pool.end(),[](const auto& a,const auto& b){return a.path.size()<b.path.size();});
}
struct SearchStats''')
put('''            vector<Op>& best,Metrics& measures,SearchStats& stats) {''',
'''            vector<Op>& best,Metrics& measures,SearchStats& stats,vector<Candidate>& finalists) {''')
put('''        if(t.route.size()<best.size()){best=t.route;noImprove=0;}''',
'''        save_finalist(t.route,finalists);
        if(t.route.size()<best.size()){best=t.route;noImprove=0;}''')
put('''  suffix68::SearchStats reuse_stats;
  suffix68::search(p,initial,stop,r,best,m,reuse_stats);
  int nf=0,nc=0;''',
'''  suffix68::SearchStats reuse_stats;
  vector<suffix68::Candidate> finalists;
  suffix68::save_finalist(best,finalists);
  suffix68::search(p,initial,stop,r,best,m,reuse_stats,finalists);
  int nf=0,nc=0,checked_end=0,nonfirst_end=0;''')
old='''     Plans sr(p);Fusion f(sr);
     if constexpr(AHC068_FUSION==1)f.compact(best,8,hard);
     else f.compact_both(best,24,hard);
     nf=f.fused;nc=f.canceled;'''
new='''     Plans sr(p);Fusion f(sr);
     const auto raw_len=best.size();
     auto polished=best;
     for(int j=0;j<int(finalists.size())&&Clock::now()<hard;++j){
       auto path=finalists[j].path;
       if(path.size()>raw_len+35)break;
       const auto now=Clock::now();
       const auto slice=min(hard,now+(hard-now)/max(1,int(finalists.size())-j));
       if constexpr(AHC068_FUSION==1)f.compact(path,8,slice);
       else f.compact_both(path,j==0?24:16,slice);
       ++checked_end;
       if(path.size()<polished.size()){polished=move(path);nonfirst_end=j!=0;}
     }
     if(Clock::now()<hard)f.compact_both(polished,24,hard);
     best=move(polished);
     nf=f.fused;nc=f.canceled;'''
put(old,new)
put('''<<" fused="<<nf<<" canceled="<<nc''','''<<" fused="<<nf<<" canceled="<<nc<<" terminals="<<checked_end<<" nonfirst="<<nonfirst_end''')
a.output.write_text(s)
