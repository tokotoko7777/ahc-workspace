#ifndef CLUSTER_BODY
#define CLUSTER_BODY "cluster.cpp"
#endif
#define AHC072_UNIT_TEST
#include CLUSTER_BODY
int main(){
   ios::sync_with_stdio(false);cin.tie(nullptr);
   const auto t=Clock::now(),e=t+chrono::milliseconds(320);
   Problem p;p.read();Problem::ClusterStats s;
   auto base=p.greedy_itinerary(e);int solved=0;
   for(int i=0;i<3&&Clock::now()<e;++i){
      auto path=p.cluster_construct(e,916337+i,s);
      if(!path.empty()){
         ++solved;
         Sheet empty;empty.fill(-1);assert(p.boundary_ok(p.g0,empty,path));
         if(path.size()<base.size())base=move(path);
      }
   }
   cerr<<"moves="<<base.size()<<" solved="<<solved<<" cluster_pure="<<s.pure<<" cluster_mixed="<<s.mixed<<" cluster_probes="<<s.probes
         <<" cluster_potential_gain="<<s.gain<<" cluster_people="<<s.people<<'\n';
   for(auto m:base)cout<<m.p/p.n<<' '<<m.p%p.n<<' '<<int(m.k)<<' '<<dirs[m.d]<<' '<<int(m.z)<<'\n';
}
