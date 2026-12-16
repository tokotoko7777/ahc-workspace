#define main ahc068_renamed_main
#include "triple-index.cpp"
#undef main
int main(){
    Random rng;
    int trials=0,hits=0,outside_support=0,expected_impossible=0,checked_exact=0;
    for(int t=0;t<24;++t){
      const int k=4+(t%2);
      Problem q;
      for(auto& e:q.east)e.assign(N-1,'1');
      for(auto& s:q.south)s.assign(N,'1');
      for(int r=0;r<k;++r)for(int c=0;c<k-1;++c)q.east[r][c]=t%3==0||rng.next()%11?'0':'1';
      for(int r=0;r<k-1;++r)for(int c=0;c<k;++c)q.south[r][c]=t%3==0||rng.next()%11?'0':'1';
      Plans b(q);ExactTriple68 tre(b);
      Triple68::Small identity{};iota(identity.begin(),identity.end(),0);
      auto label=[&](const Triple68::Small& state){
         string s;s.reserve(k*k);
         for(int y=0;y<k;++y)for(int x=0;x<k;++x){
            int n=state[y*N+x];s.push_back(char(n/N*k+n%N));
         }return s;
      };
      auto support=[&](const Triple68::Small& s){
          std::array<int,4> b{k,k,0,0};
          for(int y=0;y<k;++y)for(int x=0;x<k;++x)if(s[y*N+x]!=y*N+x){
             b[0]=min(b[0],y);b[1]=min(b[1],x);b[2]=max(b[2],y+1);b[3]=max(b[3],x+1);
          }
          return b;
      };
      auto extends=[&](Op a,const array<int,4>& b){
         return a.r<b[0]||a.c<b[1]||a.r+a.h>b[2]||a.c+a.w>b[3];
      };
      unordered_map<string,bool> exact;
      for(auto a:b.rect)for(auto c:b.rect){
         auto p=identity;Triple68::apply(p,a.op);Triple68::apply(p,c.op);
         if(p==identity)continue;
         auto box=support(p);
         const bool inside=!(extends(a.op,box)||extends(c.op,box));
         auto [t,first]=exact.try_emplace(label(p),inside);
         if(!first)t->second|=inside;
      }
      auto compare=[&](const Triple68::Small& p){
          Op x{},y{};auto it=exact.find(label(p));const bool should=it!=exact.end();
          const bool actual=tre.exact(p,x,y);
          assert(actual==should);
          if(actual){
             auto s=identity;Triple68::apply(s,x);Triple68::apply(s,y);
             assert(p==s);++hits;outside_support+=!it->second;
          }else ++expected_impossible;
          ++trials;
      };
      for(int z=0;z<600;++z){
          auto p=identity;const int cnt=2+rng.next()%2;
          for(int v=0;v<cnt;++v)Triple68::apply(p,b.rect[rng.next()%b.rect.size()].op);
          if(p!=identity)compare(p);
      }
      checked_exact+=tre.checks;
      if(t==0){
         auto p=identity;
         for(Op o:array<Op,3>{{{'H',0,0,1,2},{'V',0,0,2,1},{'H',0,0,2,2}}})Triple68::apply(p,o);
         auto q=p;
         q=identity;Triple68::apply(q,{'H',1,0,1,2});Triple68::apply(q,{'V',0,1,2,1});
         assert(p==q);compare(p);
      }
    }
    assert(hits>1000&&expected_impossible>1000&&outside_support>0);
    cout<<trials<<" nonidentity exact comparisons; "<<hits<<" matches, "<<expected_impossible<<" impossibilities, "
        <<outside_support<<" cases requiring a factor outside moved support, "<<checked_exact<<" exact hash confirmations\n";
}
