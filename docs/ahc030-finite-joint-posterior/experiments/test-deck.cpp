#define AHC030_TEST
#include "deck.cpp"
using namespace std;
using namespace posterior30;
int main(){
 mt19937 rng(6420281);
 int direct=0,joined=0,stopped=0,likelihood=0,terminal_cases=0,deck_cases=0;
 double error=0;
 for(int t=0;t<1800;++t){
    Solver s;s.n=3;s.L=9;s.m=2+rng()%4;s.observed.fill(-1);
    s.operations=2;s.eps=.1;s.shapes.resize(s.m);
    vector<int> planted(s.m);
    int hypothetical=1;
    for(int i=0;i<s.m;++i){
       int k=2+rng()%4;hypothetical*=k;
       s.shapes[i].active_count=k;
       planted[i]=rng()%k;
       for(int j=0;j<k;++j){
          Placement b;
          for(int c=0;c<9;++c)if(rng()%3==0){b.mask[c]=1;b.cells.push_back(c);}
          if(b.cells.empty()){int c=rng()%9;b.mask[c]=1;b.cells.push_back(c);}
          s.shapes[i].pos.push_back(b);
       }
    }
    for(int c=0;c<9;++c)if(rng()%2==0){
       int v=0;
       for(int i=0;i<s.m;++i)v+=s.shapes[i].pos[planted[i]].mask[c];
       s.observed[c]=v;
    }
    vector<string> truth;
    vector<int> digit(s.m);
    for(int i=0;i<hypothetical;++i){
       int v=i;string r(s.L,'0');
       for(int j=0;j<s.m;++j){
          digit[j]=v%s.shapes[j].active_count;
          v/=s.shapes[j].active_count;
          for(int c=0;c<s.L;++c)r[c]+=s.shapes[j].pos[digit[j]].mask[c];
       }
       bool ok=true;
       for(int c=0;c<s.L;++c)if(s.observed[c]>=0&&r[c]-'0'!=s.observed[c])ok=false;
       if(ok)truth.push_back(r);
    }
    sort(truth.begin(),truth.end());
    auto verify=[&](const Belief& b){
       vector<string> res;
       for(const auto& w:b.w){
          string p(s.L,'0');
          for(int i=0;i<s.L;++i){
             p[i]+=w.w.counts[i];assert(w.w.support[i]==(w.w.counts[i]!=0));
          }
          res.push_back(p);
       }
       sort(res.begin(),res.end());
       assert(res==truth);
    };
    auto stop=Clock::now()+chrono::milliseconds(1000);
    auto z=enumerate(s,hypothetical,stop);
    verify(z);++direct;
    if(int(truth.size())<hypothetical && hypothetical<=400*int(truth.size())){
       auto b=enumerate_join(s,int(truth.size()),stop,80);
       verify(b);++joined;
       if(truth.size()>1){
          auto bb=enumerate_join(s,int(truth.size())-1,stop,80);
          assert(bb.w.empty());++stopped;
       }
    }
    if(truth.size()>=2&&truth.size()<=7){
       int g=z.normalize();
       Deck deck(z,s);assert(deck.n==int(z.w.size()));
       array<double,Deck::L> wt{};for(int j=0;j<deck.n;++j)wt[j]=double(1+rng()%27)/162.;
       auto exact=[&](auto&& self,vector<int> a)->double{
          if(a.empty())return 0.;
          bool same=true;for(int x:a)same&=deck.gid[x]==deck.gid[a.front()];
          if(same)return 0.;
          double prior=0;for(int x:a)prior+=wt[x];
          double best=1e100;
          for(int c=0;c<s.L;++c)if(s.observed[c]<0){
             map<int,vector<int>> parts;
             for(int x:a)parts[z.w[deck.ids[x]].w.counts[c]].push_back(x);
             if(parts.size()<=1)continue;
             double risk=prior;
             for(auto& [k,v]:parts)risk+=self(self,v);
             best=min(best,risk);
          }
          set<int> g;for(int i:a)g.insert(deck.gid[i]);
          for(int mask:g){
             double risk=0.;vector<int> other;
             for(int j:a)if(deck.gid[j]!=mask){risk+=wt[j];other.push_back(j);}
             best=min(best,risk+self(self,other));
          }
          return best;
       };
       vector<int> ids(deck.n);iota(ids.begin(),ids.end(),0);
       double a=exact(exact,ids),b=deck.solve(wt).first;assert(abs(a-b)<1e-11);++deck_cases;
    }
 }
 for(int i=0;i<2000;++i){
   int k=2+rng()%370,m=rng()%180;double e=(1+rng()%20)*.01;
   double mu=k*e+(1-2*e)*m,sigma=sqrt(k*e*(1-e)),full=0;
   for(int j=0;j<=int(ceil(mu+12*sigma));++j)full+=terminal::response(j,mu,sigma);
   error=max(error,abs(full-1.));assert(error<1e-13);++likelihood;
 }
 cout<<"Exhaustive joint worlds "<<direct<<", grouped joins "<<joined<<", bounded refusal "<<stopped<<"\n";
 cout<<"Weighted action tree "<<deck_cases<<", discrete tail sums "<<likelihood<<", max error "<<error<<"\n";
}
