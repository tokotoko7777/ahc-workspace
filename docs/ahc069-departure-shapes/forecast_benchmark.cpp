
#define main ignored_main
#include "candidate.cpp"
#undef main
uint32_t k=1977164;
uint32_t rg(){k^=k<<13;k^=k>>17;k^=k<<5;return k;}
int main(){
    uint64_t check[2]={};
    long long tests=0,shape_trials=0;
    double us[2]={};
    for(int sample=0;sample<100;++sample){
       Pro p;p.N=A;p.M=1000;p.limit=Pro::bits(A);p.groups.resize(1000);
       p.free=p.capacity=A*A;p.owner.fill(-1);p.blocked={};
       for(int i=0;i<50+sample;++i){
          int s=rg()%(A*A);
          if((p.blocked[0][s/A]>>(s%A))&1)continue;
          p.set(s,true);--p.free;--p.capacity;
       }
       p.ponds=p.blocked;
       for(int j=0;j<70;++j){
          int n=4+rg()%50;
          auto r=p.find(n);
          if(!r.length)continue;
          p.groups[j]={int(100+rg()%13000),n,10000,r.length,p.cells(r)};
          p.occupy(p.groups[j].cells,j);
       }
       vector<Region> pending;
       for(int j=0;j<60;++j){
          int n=4+rg()%140;p.valid_regions(n);
          if(auto& a=p.grass[n];!a.empty())pending.push_back(a[rg()%a.size()]);
       }
       array<Pro::Rows,3> snap{p.will_be_free(0),p.will_be_free(2100),p.will_be_free(5900)};
       vector<array<int,12>> got[2];
       for(int i=0;i<6;++i)for(int c=0;c<2;++c){
          const int mode=c^(i&1);
          got[mode].clear();got[mode].reserve(pending.size());
          auto now=Clock::now();
          array<Pro::Views,3> base;
          for(int h=0;h<3;++h)base[h]=p.view(snap[h]);
          for(const auto& r:pending){
             array<int,12> x{};
             if(mode==0){
                const auto cells=p.cells(r);
                for(int h=0;h<3;++h){
                   auto f=snap[h];
                   for(int u:cells)f[u/A]&=~(1ULL<<(u%A));
                   auto v=p.view(f);
                   for(int t=0;t<4;++t)x[4*h+t]=base[h].total[t]-v.total[t];
                }
             }else for(int h=0;h<3;++h)for(int t=0;t<4;++t)
                x[4*h+t]=p.damages(base[h].fit[t],r,p.sides[t]);
             got[mode].push_back(x);
          }
          us[mode]+=chrono::duration<double,micro>(Clock::now()-now).count();
          for(auto& item:got[mode])for(int j:item)check[mode]=check[mode]*257+j;
       }
       assert(got[0]==got[1]);
       shape_trials+=pending.size();
       tests+=72*pending.size();
    }
    assert(check[0]==check[1]);
    cout<<"shape_windows "<<shape_trials<<" exact_values_in_fixed_work "<<tests<<" checksum "<<check[0]<<'\n'
        <<"rebuild_ms "<<us[0]/1000<<" anchor_delta_with_view_setup_ms "<<us[1]/1000<<'\n';
}

