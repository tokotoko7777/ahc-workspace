
#define main main_solution
#include "candidate.cpp"
#undef main
int pure_price(const Problem& p,Sheet before,const vector<Problem::Unit>& a,int l,int r,uint32_t seed){
  mt19937 gen(seed);
  const int m=r-l+1;
  vector<Problem::Route> org;
  int best=0;
  for(int i=l;i<=r;++i)org.push_back(a[i].nodes),best+=a[i].ops.size();
  auto rnd=[&](int q){return int(gen()%q);};
  for(int j=0;j<64;++j){
     auto order=org;
     int u=rnd(m),v=rnd(m);
     switch(j%5){
       case 0: swap(order[u],order[v]);break;
       case 1: if(order[u].size()>1)swap(order[u][0],order[u][rnd(order[u].size())]);break;
       case 2: if(u!=v && p.g0[order[u][0]]==p.g0[order[v][0]]){
         swap(order[u][rnd(order[u].size())],order[v][rnd(order[v].size())]);
       } else continue; break;
       case 3: if(u!=v&&p.g0[order[u][0]]==p.g0[order[v][0]]&&order[u].size()+order[v].size()<=8){
         if(rnd(2))reverse(order[v].begin(),order[v].end());
         order[u].insert(order[u].end(),order[v].begin(),order[v].end());order[v].clear();
       } else continue;break;
       case 4: if(u!=v&&p.g0[order[u][0]]==p.g0[order[v][0]]&&order[u].size()<8){
         int i=rnd(order[v].size());order[u].insert(order[u].begin()+rnd(order[u].size()+1),order[v][i]);
         order[v].erase(order[v].begin()+i);
       }else continue;break;
     }
     auto g=before;vector<Move> out;bool ok=true;
     for(auto& route:order)if(!p.packet_path(route,g,out)){ok=false;break;}
     if(ok)best=min(best,int(out.size()));
  }
  return best;
}
int main(int argc,char** argv){
  ios::sync_with_stdio(false);cin.tie(nullptr);
  assert(argc==3);Problem p;p.read();Stats setup;
  for(int i=0;i<2;++i){
    auto initial=p.greedy_itinerary(Clock::time_point::max());
    const auto now=Clock::now(),deadline=now+chrono::milliseconds(320);
    auto q=p.coordinated(now+chrono::milliseconds(192),7,setup,move(initial),i*8301);
    q=p.retime(move(q),deadline,setup,i*8301);
    ofstream t(argv[i+1]);
    for(const auto& s:q)t<<s.p/p.n<<' '<<s.p%p.n<<' '<<int(s.k)<<' '<<dirs[s.d]<<' '<<int(s.z)<<'\n';
    t.close();
    Sheet empty;empty.fill(-1);
    assert(p.boundary_ok(p.g0,empty,q));
    auto orig=p.dissect(q);
    vector<Problem::Unit> a;
    vector<Problem::Arcs> f;
    for(auto& u:orig){f.push_back(p.footprint(u.moves));a.push_back({u.nodes,u.moves});}
    vector<array<int,3>> pairs;
    for(int l=0;l<(int)a.size();++l)for(int r=l+1;r<(int)a.size()&&r<=l+6;++r){
      if(p.g0[a[l].nodes.front()]==p.g0[a[r].nodes.front()]||a[l].nodes.size()+a[r].nodes.size()>8)continue;
      int z=(f[l]&f[r]).count();
      if(z)pairs.push_back({-z,l,r});
    }
    sort(pairs.begin(),pairs.end());
    if(pairs.size()>5)pairs.resize(5);
    for(auto [shared,l,r]:pairs){
       Sheet before=p.g0;
       for(int j=0;j<l;++j)for(int v:a[j].nodes)before[v]=-1;
       int old=0;for(int j=l;j<=r;++j)old+=a[j].ops.size();
       auto extra=pure_price(p,before,a,l,r,82341+l+r);
       Stats s1,s2,s3;
       const auto eind=Clock::time_point::max();
       auto x=p.price_window(before,a,l,r,1,eind,s1,true);
       auto time=Clock::now();auto y=p.price_window(before,a,l,r,2,eind,s2,true);
       auto fast=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-time).count();
       time=Clock::now();auto z=p.price_window(before,a,l,r,2,eind,s3,false);
       auto slow=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-time).count();
       assert(y.gain==z.gain&&y.split==z.split&&y.put.size()==z.put.size());
       for(size_t j=0;j<y.put.size();++j){
          assert(y.put[j].nodes==z.put[j].nodes&&y.put[j].ops.size()==z.put[j].ops.size());
          for(size_t k=0;k<y.put[j].ops.size();++k){
            auto q=y.put[j].ops[k],u=z.put[j].ops[k];
            assert(tie(q.p,q.k,q.d,q.z)==tie(u.p,u.k,u.d,u.z));
          }
       }
       assert(s2.mix_trials==s3.mix_trials&&s2.mix_complete==s3.mix_complete);
       cout<<i<<','<<l<<','<<r<<','<<-shared<<','<<q.size()<<','<<old<<','<<extra<<','<<old-x.gain<<','
           <<old-y.gain<<','<<y.split<<','<<s2.mix_trials<<','<<s2.mix_complete<<','<<fast<<','<<slow<<'\n';
    }
  }
}

