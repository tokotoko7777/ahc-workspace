
#define main contest_main
#include "candidate.cpp"
#undef main
static uint32_t rnd=15281819;
static uint32_t rng(){rnd^=rnd<<13;rnd^=rnd>>17;rnd^=rnd<<5;return rnd;}
Pro synthetic(int fills,int ponds){
    Pro p;p.N=A;p.M=1000;p.limit=Pro::bits(A);p.groups.resize(1000);
    p.owner.fill(-1);p.free=p.capacity=A*A;p.blocked={};
    for(int j=0;j<ponds;++j){
       int z=rng()%(A*A);
       if((p.blocked[0][z/A]>>(z%A))&1)continue;
       p.set(z,true);--p.free;--p.capacity;
    }
    p.ponds=p.blocked;
    for(int j=0;j<fills;++j){
       int n=4+rng()%36;
       Region z;
       if(rng()%3==0){auto ref=p.find(n);if(ref.length)z=p.find(n,nullptr,&ref,12);}
       else z=p.find(n);
       if(!z.length)continue;
       p.groups[j]={100+int(rng()%15000),n,400+int(rng()%10000),z.length,p.cells(z)};
       p.occupy(p.groups[j].cells,j);
    }
    return p;
}
int naive_count(const Pro::Rows& a,int x,int y,int k){
    if(x+k>A||y+k>A)return 0;
    for(int i=x;i<x+k;++i)for(int j=y;j<y+k;++j)if(!(a[i]>>j&1))return 0;
    return 1;
}
int brute_set(const Pro& p,const Region& r,int k,int allow,array<int,4>& ids){
    vector<int> encountered;int cnt=0;
    for(int x:p.cells(r)){
       if((p.ponds[0][x/A]>>(x%A))&1)return -1;
       if(p.owner[x]>=0){++cnt;encountered.push_back(p.owner[x]);}
    }
    sort(encountered.begin(),encountered.end());
    encountered.erase(unique(encountered.begin(),encountered.end()),encountered.end());
    if(int(encountered.size())>k||cnt>allow)return -1;
    copy(encountered.begin(),encountered.end(),ids.begin());return encountered.size();
}
int main(){
   int footprints=0,anchors=0,damages=0,masks=0;
   uint64_t chk[2]={}; long long query_n=0;
   double owner_times[2]={};
   for(int i=0;i<134;++i){
      auto p=synthetic(18+rng()%85,rng()%240);
      auto jumps=p.row_jumps();
      for(int j=0;j<3;++j){
        int h=j==0?0:int(rng()%10000);
        auto f=p.will_be_free(h);
        for(int r=0;r<A;++r)for(int c=0;c<A;++c){
            int id=p.owner[r*A+c];bool want=!(p.ponds[0][r]>>c&1)&&(id<0||p.groups[id].end<h);
            assert(bool(f[r]>>c&1)==want);++masks;
        }
        auto v=p.view(f);
        for(int u=0;u<4;++u){
           int k=p.sides[u],total=0;
           for(int r=0;r<A;++r)for(int c=0;c<A;++c){
             int z=naive_count(f,r,c,k);assert(bool(v.fit[u][r]>>c&1)==z);total+=z;++anchors;
           }
           assert(total==v.total[u]);
        }
        for(int l=0;l<18;++l){
           int n=4+rng()%147;p.valid_regions(n);if(p.grass[n].empty())continue;
           auto a=p.grass[n][rng()%p.grass[n].size()];
           for(int u=0;u<4;++u){
              int k=p.sides[u],n0=v.total[u];
              auto rest=f;
              for(int c:p.cells(a))rest[c/A]&=~(1ULL<<(c%A));
              int n1=0;
              for(int r=0;r+k<=A;++r)for(U z=v.fit[u][r];z;z&=z-1)n1+=naive_count(rest,r,countr_zero(z),k);
              assert(p.damages(v.fit[u],a,k)==n0-n1);++damages;
           }
           for(int k:{1,2,3,4}){
             const int allow=6+rng()%n;
             array<int,4> x{-1,-1,-1,-1},y=x,z=x;
             int a0=brute_set(p,a,k,allow,x),a1=p.distinct_owners(a,k,allow,jumps,y,true),a2=p.distinct_owners(a,k,allow,jumps,z,false);
             assert(a0==a1&&a0==a2);
             if(a0>=0)assert(x==y&&x==z);
             ++footprints;
           }
        }
      }
      vector<pair<Region,int>> qs;
      for(int j=0;j<24;++j){
         int n=4+rng()%147;p.valid_regions(n);if(p.grass[n].empty())continue;
         for(int k=0;k<75;++k)qs.push_back({p.grass[n][rng()%p.grass[n].size()],2+rng()%3});
      }
      query_n+=qs.size()*4;
      for(int t=0;t<4;++t)for(int m=0;m<2;++m){
         int fast=m^(t&1);auto stamp=Clock::now();
         // Include the cost of the index, once per batch of candidates.
         auto index=fast?p.row_jumps():Pro::OwnersRun{};
         for(const auto& [q,k]:qs){
            array<int,4> ids{-1,-1,-1,-1};
            int u=p.distinct_owners(q,k,72,index,ids,fast);
            chk[fast]+=u+1;
            if(u>0)for(int j=0;j<u;++j)chk[fast]=chk[fast]*1000003+ids[j]+1;
         }
         owner_times[fast]+=chrono::duration<double>(Clock::now()-stamp).count();
      }
   }
   assert(chk[0]==chk[1]);
   Pro p=synthetic(0,0);
   for(int i=0;i<3;++i){
      int x=10+2*(i/2),y=10+2*(i%2);
      auto& g=p.groups[i];g={7000,4,1000,8,{50*x+y,50*x+y+1,50*(x+1)+y,50*(x+1)+y+1}};
      p.occupy(g.cells,i);p.milli_cost[i]=3;
   }
   p.groups[3]={9800,16,100000,0,{}};
   auto before=p.owner;
   auto masks0=p.blocked;
   int free0=p.free;
   Region target{0,10,10,4,4,4,false,false,16};
   auto ix=p.row_jumps();
   array<int,4> x{-1,-1,-1,-1};
   assert(p.distinct_owners(target,2,72,ix,x)<0);
   x.fill(-1);
   assert(p.distinct_owners(target,3,72,ix,x)==3);
   Result r;p.try_many(3,Pro::SetTrial{target,x,3,99991},r,Clock::now()+chrono::milliseconds(900),1);
   assert(r.who.size()==3&&r.profit==99991&&p.owner==before&&p.blocked==masks0&&p.free==free0);
   vector<int> visited;
   for(auto a:r.dst)visited.insert(visited.end(),a.begin(),a.end());
   auto arriving=p.cells(target);visited.insert(visited.end(),arriving.begin(),arriving.end());
   std::sort(visited.begin(),visited.end());assert(adjacent_find(visited.begin(),visited.end())==visited.end());
   cout<<"free_mask_cells "<<masks<<" square_anchors "<<anchors<<" counterfactual_damage_checks "<<damages
       <<" owner_sets "<<footprints<<" exact three-owner transaction/rollback passed\n"
       <<"fixed queries "<<query_n<<" checksum "<<chk[0]
       <<" per-cell_s "<<owner_times[0]<<" row-run_with_build_s "<<owner_times[1]<<'\n';
}

