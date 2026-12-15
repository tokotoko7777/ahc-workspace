#include <bits/stdc++.h>
using namespace std;
#ifndef AHC067_MS
#define AHC067_MS 1680
#endif
#ifndef AHC067_ARM
#define AHC067_ARM 8
#endif
#ifndef AHC067_FIXED
#define AHC067_FIXED 0
#endif
struct Witness {
    Layout layout;
    int bits=0,static_count=0,root_switch=-1,suffix=-1;
    vector<int> spine,branch_types,positions;
};
struct Maker : Problem {
    struct Branch {int zone,edge,deep;};
    struct Home {int zone,which,point;};
    struct Spine {vector<int> edges;vector<Branch> sides;vector<Home> homes;int zones=0;};
    Spine analyze(const vector<bool>& gone)const{
       Spine s;
       auto mandatory=bridges(gone);
       vector<int> seeds{0};
       vector<bool> cut(edges.size());
       int p=0;
       for(int e:path(bfs(0,gone,true))){
          int q=opposite(e,p);
          if(mandatory[e])s.edges.push_back(e),seeds.push_back(q),cut[e]=true;
          p=q;
       }
       s.zones=seeds.size();
       vector<bool> seen(area);
       array<int,400> q{},z{};
       for(int j=0;j<s.zones;++j){
          int l=0,r=1;
          seen[seeds[j]]=true;q[0]=seeds[j];
          while(l<r){
             int p=q[l++];
             s.homes.push_back({j,-1,p});
             for(auto [v,e]:adjacency[p])if(!gone[e]&&!cut[e]&&!seen[v]){
                 seen[v]=true;
                 if(!mandatory[e])q[r++]=v;
                 else{
                    int h=0,t=1;z[0]=v;
                    // The bridge guarantees that this flood cannot leak
                    // onto the spine or a different branch.
                    while(h<t){
                       int w=z[h++];
                       for(auto [u,f]:adjacency[w])if(!gone[f]&&!seen[u]){
                           seen[u]=true;z[t++]=u;
                       }
                    }
                    int leaf=z[t-1];
                    s.homes.push_back({j,int(s.sides.size()),leaf});
                    s.sides.push_back({j,e,leaf});
                 }
             }
          }
       }
       return s;
    }
    optional<vector<pair<int,int>>> guard_static(const vector<bool>& gone,
         const Spine& s,const vector<pair<int,int>>& route,int suffix)const{
       // A bridge is first traversed in the direction out of the root.
       // Its requirement remains true on its far side: the switch for
       // that bit is strictly on the near side of the bridge.
       vector<int> condition(edges.size(),-1);
       for(int i=0;i<int(route.size());++i){
          condition[route[i].first]=2*i;
          condition[s.sides[route[i].second].edge]=2*i+1;
       }
       condition[suffix]=2*route.size()+1;
       vector<int> zero(area,-1),one(area,-1);
       array<int,400> q;
       int l=0,r=1;q[0]=0;zero[0]=one[0]=0;
       while(l<r){
           int p=q[l++];
           for(auto [v,e]:adjacency[p])if(!gone[e]&&zero[v]<0){
              int g=condition[e],z=zero[p],o=one[p];
              if(g>=0){if(g&1)o|=1<<(g/2);else z|=1<<(g/2);}
              assert((z&o)==0);
              zero[v]=z;one[v]=o;q[r++]=v;
           }
       }
       vector<pair<int,int>> doors;
       for(int e=0;e<int(edges.size());++e)if(gone[e]){
           auto [a,b]=edges[e];
           assert(zero[a]>=0&&zero[b]>=0);
           int z=zero[a]&zero[b],o=one[a]&one[b];
           if(z)doors.push_back({e,2*countr_zero(unsigned(z))+1});
           else if(o)doors.push_back({e,2*countr_zero(unsigned(o))});
           else return nullopt;
       }
       return doors;
    }
    Witness comb(const vector<bool>& gone,int variant=0)const{
       Witness ans;ans.static_count=count(gone.begin(),gone.end(),true);
       const int maxQ=min((variant>=2||!ans.static_count)?K-1:K-2,(M-ans.static_count-1)/2);
       if(maxQ<1)return ans;
       auto s=analyze(gone);
       const int J=s.zones-2;
       if(J<=0)return ans;
       vector<int> by_zone(J);
       for(auto b:s.sides)if(b.zone<J)by_zone[b.zone]=1;
       if(!accumulate(by_zone.begin(),by_zone.end(),0))return ans;
       int dp[10][400],prev[10][400],bs[400],bd[400];
       int best=0;vector<pair<int,int>> route,guarded;
       for(auto a:s.homes){
          if(a.zone>=J)continue;
          auto d=bfs(a.point,gone);
          fill_n(bs,J,-1);fill_n(bd,J,-1);
          for(int k=0;k<int(s.sides.size());++k){
             auto b=s.sides[k];
             if(b.zone<a.zone||b.zone>=J||k==a.which)continue;
             int v=d.dist[b.deep];
             if(v>bd[b.zone])bd[b.zone]=v,bs[b.zone]=k;
          }
          const int constDist=d.dist[0]+d.dist[dest];
          for(int q=1;q<=maxQ;++q){
             int pref=-1,arg=-1;bool found=false;
             for(int j=a.zone;j<J;++j){
                int score=bs[j]<0?-1:q==1?2*bd[j]:pref<0?-1:2*pref+2*bd[j];
                dp[q][j]=score;prev[q][j]=arg;
                if(score>=0){
                    found=true;
                    int gain=constDist+score+(1<<(q+1))-1;
                    // The optional form gauges whether maximizing only
                    // the number of bits misses an important long switch walk.
                    if((variant==1?pair{q,gain}:pair{gain,q})>
                       (variant==1?pair{ans.bits-1,best}:pair{best,ans.bits-1})){
                        vector<pair<int,int>> cand;
                        int suffix=s.edges[j+1];
                        for(int at=j,u=q;u;--u){
                          assert(at>=0&&bs[at]>=0);
                          cand.push_back({s.edges[at],bs[at]});at=prev[u][at];
                        }
                        reverse(cand.begin(),cand.end());
                        if(q+1<K){
                           best=gain;ans.bits=q+1;ans.root_switch=a.point;ans.suffix=suffix;
                           route=move(cand);
                        }else if(auto z=guard_static(gone,s,cand,suffix)){
                           best=gain;ans.bits=q+1;ans.root_switch=a.point;ans.suffix=suffix;
                           route=move(cand);guarded=move(*z);
                        }
                    }
                }
                if(q>1&&dp[q-1][j]>pref)pref=dp[q-1][j],arg=j;
             }
             if(!found)break;
          }
       }
       if(!best)return ans;
       ans.layout=plain(gone);
       if(ans.bits==K)ans.layout.doors=move(guarded);
       ans.layout.steps=best;
       ans.layout.switches.push_back({ans.root_switch,0});
       for(int i=0;i<int(route.size());++i){
          auto [open,slot]=route[i];
          const auto b=s.sides[slot];
          ans.layout.doors.push_back({open,2*i});
          ans.layout.doors.push_back({b.edge,2*i+1});
          ans.layout.switches.push_back({b.deep,i+1});
          ans.spine.push_back(open);
          ans.branch_types.push_back(b.edge);
          ans.positions.push_back(b.deep);
       }
       ans.layout.doors.push_back({ans.suffix,2*(ans.bits-1)+1});
       assert(int(ans.layout.doors.size())<=M);
       return ans;
    }
    vector<bool> tree(RNG& random,int profile,int cap)const{
       vector<bool> use(edges.size()),seen(area);
       if(profile==0||profile==2){
          auto graph=adjacency;
          for(auto& ls:graph)for(int i=int(ls.size())-1;i>0;--i)swap(ls[i],ls[random.next()%(i+1)]);
          auto dfs=[&](auto&& self,int v)->void{
            seen[v]=true;
            for(auto [u,e]:graph[v])if(!seen[u])use[e]=true,self(self,u);
          };
          dfs(dfs,0);
       }else{
          vector<pair<uint32_t,int>> s;
          vector<int> pa(area,-1);
          auto leader=[&](auto&& self,int v)->int{return pa[v]<0?v:pa[v]=self(self,pa[v]);};
          for(int e=0;e<int(edges.size());++e)s.push_back({random.next(),e});
          sort(s.begin(),s.end());
          for(auto [r,e]:s){
             auto [a,b]=edges[e];a=leader(leader,a);b=leader(leader,b);
             if(a!=b){if(pa[a]>pa[b])swap(a,b);pa[a]+=pa[b];pa[b]=a;use[e]=true;}
          }
       }
       vector<int> extra;
       for(int e=0;e<int(edges.size());++e)if(!use[e])extra.push_back(e);
       if(int(extra.size())>cap){
          if(profile==2){
             // A back edge bypasses many potential gates if its two tree
             // endpoints are far apart. Remove such shortcuts first.
             vector<pair<int,int>> a;
             for(int e:extra){auto [v,u]=edges[e];a.push_back({bfs(v,use_invert(use)).dist[u],e});}
             sort(a.begin(),a.end(),greater<>());
             extra.clear();for(auto [d,e]:a)extra.push_back(e);
          }else for(int i=int(extra.size())-1;i>0;--i)swap(extra[i],extra[random.next()%(i+1)]);
          extra.resize(cap);
       }
       vector<bool> gone(edges.size());
       for(int e:extra)gone[e]=true;
       return gone;
    }
    static vector<bool> use_invert(vector<bool> v){v.flip();return v;}
    vector<int> walk_path(int a,int b,const vector<bool>& gone)const{
       auto d=bfs(a,gone);
       vector<int> v;
       if(d.dist[b]<0)return v;
       while(b!=a){int e=d.parent[b];v.push_back(e);b=opposite(e,b);}
       return v;
    }
    bool alter(vector<bool>& gone,RNG& rng,int mode)const{
       vector<int> omitted;
       for(int e=0;e<int(edges.size());++e)if(gone[e])omitted.push_back(e);
       if(omitted.empty())return false;
       int e=omitted[rng.next()%omitted.size()];
       auto [a,b]=edges[e];
       auto pool=walk_path(a,b,gone);
       if(pool.empty())return false;
       int w=pool[rng.next()%pool.size()];
       if(mode&&pool.size()>2){
          auto d=bfs(0,gone);
          for(int t=0;t<2;++t){
             int x=pool[rng.next()%pool.size()];
             auto u=edges[x].first,v=edges[w].first;
             if(d.dist[u]<d.dist[v])w=x;
          }
       }
       gone[e]=false;gone[w]=true;
       return true;
    }
    struct Flat {
       struct Edge {uint16_t v,e;};array<array<Edge,4>,400> g{};array<uint8_t,400> degree{};
       const Maker& w;
       explicit Flat(const Maker& w_):w(w_){
         for(int p=0;p<w.area;++p)for(auto [v,e]:w.adjacency[p])
            g[p][degree[p]++]={uint16_t(v),uint16_t(e)};
       }
       int route(int a,int b,const vector<char>& c,int omit=-1,int* path=nullptr)const{
          short d[400],q[400];fill_n(d,w.area,-1);
          int l=0,r=1;q[0]=a;d[a]=0;
          if(a==b)return 0;
          while(l<r){
            int v=q[l++],z=d[v]+1;
            for(int j=0;j<degree[v];++j){
               const auto [to,e]=g[v][j];
               if(c[e]||e==omit||d[to]>=0)continue;
               if(path)path[to]=e;
               if(to==b)return z;
               d[to]=z;q[r++]=to;
            }
          }
          return -1;
       }
       void thin(vector<bool>& gone,int cap,RNG& rng,Clock::time_point stop)const{
          vector<char> c(gone.begin(),gone.end());int k=count(c.begin(),c.end(),1);
          while(k<cap&&Clock::now()<stop){
              int parent[400];
              int z=route(0,w.dest,c,-1,parent);
              if(z<0)break;
              vector<int> path;path.reserve(z);
              for(int p=w.dest;p;){int e=parent[p];path.push_back(e);p=w.opposite(e,p);}
              reverse(path.begin(),path.end());
              auto b=w.bridges(gone);
              int hi=-1,winner=-1;uint32_t tie=0;
              for(int e:path)if(!b[e]){
                 int dist=route(0,w.dest,c,e);
                 auto u=rng.next();
                 if(dist>hi||(dist==hi&&u>tie))hi=dist,tie=u,winner=e;
              }
              if(winner<0)break;
              c[winner]=true;gone[winner]=true;++k;
          }
       }
    };
    bool targeted(vector<bool>& gone,const Witness& w,RNG& rng,const Flat& fast)const{
       if(w.bits<2||w.positions.empty())return false;
       vector<int> omitted;
       for(int e=0;e<int(edges.size());++e)if(gone[e])omitted.push_back(e);
       if(omitted.empty())return false;
       int e=omitted[rng.next()%omitted.size()];
       gone[e]=false;
       int wanted=(rng.next()%4==0&&w.positions.size()>1)?1:0;
       const auto target=w.positions[wanted];
       vector<char> c(gone.begin(),gone.end());int parent[400];
       int z=fast.route(w.root_switch,target,c,-1,parent);
       vector<int> options;
       if(z>0){
          auto b=bridges(gone);
          for(int p=target;p!=w.root_switch;){
              int f=parent[p];p=opposite(f,p);
              if(f!=e&&!b[f])options.push_back(f);
          }
       }
       if(options.empty()){
           gone[e]=true;return alter(gone,rng,0);
       }
       int wclose=-1,hi=-1;
       for(int k=0;k<3;++k){
          int f=options[rng.next()%options.size()];
          int score=fast.route(w.root_switch,target,c,f);
          if(score>hi)hi=score,wclose=f;
       }
       if(wclose<0){gone[e]=true;return false;}
       gone[wclose]=true;return true;
    }
    struct Result {Layout p;int bits=0,plans=0,changes=0,failed=0,initial=0,rank=0;};
    Result run()const{
       auto started=Clock::now(),stop=started+chrono::milliseconds(AHC067_MS);
       Result r;r.p=Problem::solve(AHC067_FIXED?Clock::time_point::max():started+chrono::milliseconds(min(90,AHC067_MS/6)));r.initial=r.p.steps;
       if constexpr(AHC067_FIXED==1)return r;
       RNG rng{478129811};
       const Flat fast(*this);
       if constexpr(AHC067_ARM==0||AHC067_ARM==7){
          for(int t=0;Clock::now()<stop;++t){
            vector<bool> close(edges.size());
            int end=29+rng.next()%13;
            if constexpr(AHC067_ARM==7)fast.thin(close,end,rng,stop);
            else thin(close,end,rng,stop);
            auto u=forced(close);
            if(u.steps>r.p.steps)r.p=move(u);
            ++r.plans;
            if(Clock::now()<stop)r.p=exchange(move(r.p),close,true,stop);
          }
       }else{
          vector<bool> bestShape;
          Witness search;
          auto accept=[&](const Witness& a){
              if(a.layout.steps>r.p.steps)r.p=a.layout,r.bits=a.bits;
          };
          for(int t=0;Clock::now()<stop;++t){
             if(AHC067_ARM!=1&&AHC067_ARM!=6&&t%6!=0&&!bestShape.empty()){
                auto shape=bestShape;
                if(!(AHC067_ARM==8&&t%3!=0?targeted(shape,search,rng,fast):alter(shape,rng,t%3==2)))continue;
                ++r.changes;
                auto u=comb(shape,(AHC067_ARM==4||AHC067_ARM==5)?2:0);
                ++r.plans;r.failed+=(u.bits==0);
                accept(u);
                int temperature=search.layout.steps/100+1;
                uint32_t p=rng.next();
                if(u.layout.steps>0&&(u.layout.steps>=search.layout.steps||
                   (AHC067_ARM>=3 && double(p)*2.3283064365386963e-10<exp(double(u.layout.steps-search.layout.steps)/temperature)))){
                    bestShape=move(shape);search=move(u);
                }
             }else{
                vector<bool> shape;
                if constexpr(AHC067_ARM==1||AHC067_ARM>=6){
                    shape.assign(edges.size(),false);
                    const int lim=24+rng.next()%10;
                    if constexpr(AHC067_ARM>=6)fast.thin(shape,lim,rng,stop);
                    else thin(shape,lim,rng,stop);
                }else if(AHC067_ARM>=5&&(t/6)%2==1){
                    shape.assign(edges.size(),false);
                    thin(shape,17+rng.next()%16,rng,stop);
                }else shape=tree(rng,(t/6)%3,33);
                auto u=comb(shape,(AHC067_ARM==4||AHC067_ARM==5)?2:0);
                ++r.plans;r.failed+=(u.bits==0);
                accept(u);
                if(u.bits>0 && (bestShape.empty()||t%18==0||u.layout.steps>=search.layout.steps))
                    bestShape=move(shape),search=move(u);
             }
          }
       }
       return r;
    }
};
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Maker p;if(!p.read())return 0;
    auto r=p.run();p.print(r.p);
    cerr<<"before="<<r.initial<<" bits="<<r.bits<<" plans="<<r.plans<<" changes="<<r.changes<<" failed="<<r.failed<<"\n";
    return 0;
}
