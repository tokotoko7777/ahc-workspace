#define AHC072_UNIT_TEST
#include "candidate.cpp"
using Vec=std::array<std::vector<int>,7>;
struct Step{Vec stack;Move m;};
string signature(const Vec& a){
  string v;
  for(const auto& q:a){for(auto x:q)v.push_back(char(x));v.push_back(0);}
  return v;
}
int main(){
  vector<string> rows(12,string(12,'.'));
  rows[5][5]='A';rows[5][7]='B';rows[0][0]='C';rows[11][11]='D';
  mt19937 gen(8120172);
  ostringstream text;text<<12<<" 4\n";for(auto& r:rows)text<<r<<'\n';
  istringstream f(text.str());auto* old=cin.rdbuf(f.rdbuf());Problem p;p.read();cin.rdbuf(old);
  const auto map0=p.patch_map();array<int8_t,V> home{};for(int c=0;c<p.K;++c)home[p.homes[c]]=c+1;
  auto valid_moves=[&](const Vec& a,const vector<int>& point){
     vector<Step> out;
     int m=point.size();
     for(int i=0;i<m;++i)for(int j=0;j<m;++j)if(i!=j){
         const int si=point[i],sj=point[j],y=si/12,x=si%12,yy=sj/12,xx=sj%12;
         if(y!=yy&&x!=xx)continue;
         int dist=abs(y-yy)+abs(x-xx),d=y==yy?(x<xx?3:2):(y<yy?1:0);
         for(int k=dist-1;k<int(a[i].size());++k){
           if(a[i].size()-k+a[j].size()>8)continue;
           auto b=a;
           for(int j0=int(b[i].size())-1;j0>=k;--j0)b[j].push_back(b[i][j0]);
           b[i].resize(k);
           for(int x0:{i,j}){
              const int c=home[point[x0]];
              if(c)while(!b[x0].empty()&&b[x0].back()==c)b[x0].pop_back();
           }
           out.push_back({move(b),{short(si),uint8_t(k),uint8_t(d),uint8_t(dist)}});
         }
     }
     return out;
  };
  auto packed=[&](const Vec& a,const vector<int>& loc){
     Problem::Packed b{};for(int p=0;p<int(loc.size());++p){for(int z=0;z<int(a[p].size());++z)b[loc[p]]|=uint32_t(a[p][z])<<(4*z);}
     return b;
  };
  int matched=0,states=0,saved=0,closest=0;
  for(int t=0;t<320;++t){
     vector<int> find0{64,65,66,67,69,76,77,78,79};
     shuffle(find0.begin(),find0.end(),gen);find0.resize(4+gen()%3);
     Vec a;
     for(int i=0;i<6;++i)a[gen()%find0.size()].push_back(1+gen()%2);
     for(int i=0;i<int(find0.size());++i)while(!a[i].empty()&&a[i].back()==home[find0[i]])a[i].pop_back();
     auto b=a;
     int walked=0;
     for(int j=0;j<2+int(gen()%4);++j){
         auto next=valid_moves(b,find0);if(next.empty())break;
         b=move(next[gen()%next.size()].stack);++walked;
     }
     auto code=signature(b);
     if(walked==0||code==signature(a))continue;
     struct Event{Vec a;int depth;};
     vector<Event> q{{a,0}};
     std::unordered_set<std::string> seen{signature(a)};
     int result=-1;
     for(int i=0;i<int(q.size());++i){
        auto& now=q[i];
        if(signature(now.a)==code){result=now.depth;break;}
        if(now.depth==walked)continue;
        const int dep=now.depth;
        for(auto z:valid_moves(now.a,find0))if(seen.insert(signature(z.stack)).second)
          q.push_back({move(z.stack),dep+1});
     }
     assert(result>=1&&result<=walked);
     Stats st;
     const auto u=packed(a,find0),v=packed(b,find0);
     auto z=p.path_bridge(u,v,find0,walked,map0,home,Clock::time_point::max(),st,30000);
     assert(int(z.size())==result);
     for(auto m:z){
        auto all=valid_moves(a,find0);
        const auto it=find_if(all.begin(),all.end(),[&](auto& x){
          return tie(x.m.p,x.m.k,x.m.d,x.m.z)==tie(m.p,m.k,m.d,m.z);
        });
        assert(it!=all.end());a=move(it->stack);
     }
     assert(signature(a)==code);
     ++matched;states+=q.size();saved+=walked-result;
     closest+=result==walked;
  }
  assert(matched>120);
  cout<<matched<<" exact shortest bridges, "<<states<<" independent vector-BFS states, "
      <<saved<<" moves saved against the known walk; "<<closest<<" known walks already optimal\n";
}
