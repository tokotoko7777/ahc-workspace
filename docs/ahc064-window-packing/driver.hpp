#ifndef AHC064_MS
#define AHC064_MS 1760
#endif
#ifndef AHC064_ARM
#define AHC064_ARM 3
#endif
#ifndef AHC064_N
#define AHC064_N 0
#endif
using Clock=chrono::steady_clock;
struct Candidate{int t,idx,mode;vector<Move> x;};
int main(){
 ios::sync_with_stdio(false);cin.tie(nullptr);
 const auto start=Clock::now();
 Yard y;y.read();
 vector<Move> fixed;
 Layer best;
 auto retain=[&](vector<Move> v,Layer p){if(best.empty()||p.size()<best.size())fixed=move(v),best=move(p);};
 auto time_ms=[&](){return chrono::duration_cast<chrono::milliseconds>(Clock::now()-start).count();};
 vector<Candidate> pool;
 int work=0,besttrial=-1,bestmode=0;
 const int poolcap=8;
 auto propose=[&](int trial,int mode){
   ++work;
   auto v=y.build(trial,mode);DAG d(v);
   int q=d.paired(nullptr,pool.size()<poolcap?INT_MAX:pool.back().t+1);
   if(best.empty()||int(best.size())>q){
      besttrial=trial;bestmode=mode;Layer p;d.paired(&p);retain(v,move(p));
   }
   if(pool.size()<poolcap||q<pool.back().t){
      auto it=upper_bound(pool.begin(),pool.end(),q,[](int t,const Candidate& b){return t<b.t;});
      pool.insert(it,{q,trial,mode,move(v)});
      if(pool.size()>poolcap)pool.pop_back();
   }
 };
 for(int i=-1;i<32;++i)propose(i,0);
 int common=best.size(),qlog=0,nodes=0,saves=0, repaired=0;
 if constexpr(AHC064_N>0){
    for(int i=32;i<AHC064_N;++i)propose(i,0);
 }else{
    for(int i=32;time_ms()<((AHC064_ARM==1||AHC064_ARM==3)?AHC064_MS*86/100:AHC064_MS);++i){
       int mode=0;
       if constexpr(AHC064_ARM==2 || AHC064_ARM==3){
         if(i%2)mode=1+(i%4==3);
       }
       propose(i,mode);
    }
    if constexpr(AHC064_ARM==1 || AHC064_ARM==3) {
       // A few strongest traces; if all were exhausted, continue extraction.
       for(auto& p:pool){
         if(time_ms()>AHC064_MS-28)break;
         if(p.t>int(best.size())+9)break;
         DAG d(p.x);Layer s;d.paired(&s);
         PackLog log;
         s=repair(d,move(s),600,1800,log,start+chrono::milliseconds(AHC064_MS-8));
         qlog+=log.query;nodes+=log.nodes;saves+=log.saves;++repaired;
         if(s.size()<best.size()){besttrial=p.idx;bestmode=p.mode;retain(p.x,move(s));}
       }
       for(int i=work-1;time_ms()<AHC064_MS;++i)propose(i,AHC064_ARM==3&&i%2?1+(i%4==3):0);
    }
 }
 auto ans=schedule(fixed,best);
 assert(!ans.empty()&&ans.size()<4000);
 cerr<<"common="<<common<<" turns="<<ans.size()<<" traces="<<work<<" repaired="<<repaired
     <<" queries="<<qlog<<" nodes="<<nodes<<" local_saves="<<saves<<" trial="<<besttrial
     <<" mode="<<bestmode<<" runtime_ms="<<time_ms()<<'\n';
 cout<<ans.size()<<'\n';
 for(auto& vv:ans){cout<<vv.size()<<'\n';for(auto m:vv)cout<<m.type<<' '<<m.i<<' '<<m.j<<' '<<m.k<<'\n';}
}
