#define AHC072_UNIT_TEST
#include "candidate.cpp"
Problem board_problem(const vector<string>& rows){
 string text=to_string(rows.size())+" 4\n";for(auto& r:rows)text+=r+'\n';
 istringstream f(text);auto* old=cin.rdbuf(f.rdbuf());Problem p;p.read();cin.rdbuf(old);return p;
}
int main(){
  {
    vector<string> f(12,string(12,'.'));
    f[11][5]='A';f[0][0]='B';f[0][1]='C';f[0][2]='D';
    f[2][2]=f[2][8]=f[5][5]='a';
    auto p=board_problem(f);auto g=p.g0;
    Problem::Route nodes{26,32,65};
    int best=100000;
    do{
       vector<Move> a;auto x=g;
       if(p.packet_path(nodes,x,a))best=min(best,int(a.size()));
    }while(next_permutation(nodes.begin(),nodes.end()));
    Stats s;auto x=p.tree_packet(nodes,g,best,Clock::time_point::max(),s);
    auto after=g;for(int q:nodes)after[q]=-1;
    assert(!x.empty()&&int(x.size())<best&&p.boundary_ok(g,after,x));
    cout<<"branch construction legal, best chain "<<best<<" vs directed tree "<<x.size()<<'\n';
  }
  mt19937 rng(7227264);
  int tried=0,checked=0,weighted=0,joined=0,joinGain=0;
  for(int rep=0;rep<420;++rep){
     vector<string> f(12,string(12,'.'));
     f[0][0]='A';f[0][1]='B';f[11][0]='C';f[11][1]='D';
     auto p=board_problem(f);
     const auto ar=p.patch_map();
     array<int8_t,V> home{};for(int i=0;i<p.K;++i)home[p.homes[i]]=i+1;
     Problem::Packed a{};
     for(int i=0;i<25;++i){
        int at=rng()%p.s;if(home[at])continue;
        int h=1+rng()%7;
        uint32_t w=0;for(int k=0;k<h;++k)w=w*16+(1+rng()%4);
        a[at]=w;
     }
     const int at=40;
     a[at]=(rep%2)?0x2211u:0x31u;
     int want=3+rng()%5, q=at,n=Problem::level(a[at]);
     auto b=a;
     vector<Move> orig;
     array<bool,V> seen{};seen[q]=true;
     do{
        vector<pair<int,Move>> all;
        int h=Problem::level(b[q]),k=h-n;
        for(int d=0;d<4;++d)for(int j=0;j<=k;++j){
           const int v=ar[q][d][j];
           if(v<0||seen[v]||home[v]||Problem::level(b[v])+n>8)continue;
           all.emplace_back(v,Move{short(q),uint8_t(k),uint8_t(d),uint8_t(j+1)});
        }
        if(all.empty())break;
        auto [v,m]=all[rng()%all.size()];
        p.actual_apply(b,m,ar,home);orig.push_back(m);q=v;seen[q]=true;
     }while(int(orig.size())<want);
     if(orig.size()<2)continue;
     ++tried;Stats s;
     auto z=p.solitary_bridge(a,b,orig.size(),ar,home,Clock::time_point::max(),s);
     assert(!z.empty()&&z.size()<=orig.size());
     if(z.size()<orig.size())++weighted;
     auto re=a;for(auto m:z)p.actual_apply(re,m,ar,home);assert(re==b);++checked;
     if(rep<16){
        for(int j=0;j<30;++j){
          int v=rng()%p.s;if(f[v/12][v%12]=='.')f[v/12][v%12]='a'+rng()%4;
        }
        auto g=board_problem(f);
        auto x=g.greedy_itinerary(Clock::time_point::max());Stats st;
        auto y=g.patch_retime(x,Clock::time_point::max(),st,240,2279);
        auto z=g.patch_retime(x,Clock::time_point::max(),st,240,72933);
        vector<Move> t[2]={y,z};
        auto u=g.stitch(t,st);
        Sheet none;none.fill(-1);assert(g.boundary_ok(g.g0,none,u)&&u.size()<=min(y.size(),z.size()));
        joinGain+=int(min(y.size(),z.size())-u.size());++joined;
     }
  }
  cout<<"solitary frozen states "<<checked<<'/'<<tried<<", strictly shorter "<<weighted
      <<"; two-trace exact BFS "<<joined<<" fixtures, "<<joinGain<<" moves combined benefit\n";
}
