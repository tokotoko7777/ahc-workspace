// g++ -std=c++23 triangle_decoder_test.cpp -o triangle_decoder_test
#define AHC016_NO_MAIN
#include "triangle_decoder.cpp"
#include <stdexcept>
void need(bool ok,const char* message){if(!ok)throw runtime_error(message);}
int id(int n,int a,int b){
  if(a>b)swap(a,b);
  return a*(2*n-a-1)/2+b-a-1;
}
string renumber(const string& s,int n,SplitMix& rng){
  vector<int> order(n);iota(order.begin(),order.end(),0);
  for(int i=n-1;i>0;--i)swap(order[i],order[rng.next()%(i+1)]);
  string out;
  for(int i=0;i<n;++i)for(int j=i+1;j<n;++j)out.push_back(s[id(n,order[i],order[j])]);
  return out;
}
double direct_triangle(const string& s,int n){
  const int e=count(s.begin(),s.end(),'1');
  const double a=e/double(s.size()), denom=s.size();
  const double expect=double(e)*(e-1)*(e-2)/(denom*(denom-1)*(denom-2))
      -3*a*e*(e-1)/(denom*(denom-1))+2*a*a*a;
  double residual=0;
  for(int i=0;i<n;++i)for(int j=i+1;j<n;++j)for(int k=j+1;k<n;++k){
    const double x=(s[id(n,i,j)]=='1')-a,y=(s[id(n,i,k)]=='1')-a,z=(s[id(n,j,k)]=='1')-a;
    residual+=x*y*z-expect;
  }
  return residual/sqrt(n*(n-1)*(n-2)/6.0);
}
int main(){
  SplitMix rng{82736827682763ULL};
  for(int i=0;i<440;++i){
    int n=4+int(rng.next()%97);
    int size=n*(n-1)/2;
    string s(size,'0');
    const uint64_t threshold=(rng.next()%89+6)*4294967296ULL/100;
    for(char& a:s)a=char('0'+(rng.next()<threshold));
    const auto x=signature(s,n),y=signature(renumber(s,n,rng),n);
    need(x.degree==y.degree&&x.tri==y.tri,"permutation changed the invariant");
    need(abs(x.tri-direct_triangle(s,n))<1e-8,"bit intersections differ from cubic reference");
    for(char& a:s)a^=1;
    need(abs(x.tri+signature(s,n).tri)<1e-8,"complement didn't reverse triangle sign");
  }
  for(int percent:{15,40,50,80}){
    double observed=0, second=0;
    const int n=44,trials=500;
    for(int i=0;i<trials;++i){
      string s(n*(n-1)/2,'0');
      const uint64_t bound=percent*4294967296ULL/100;
      for(char& a:s)a=char('0'+(rng.next()<bound));
      double y=signature(s,n).tri;observed+=y;second+=y*y;
    }
    const double mu=observed/trials,sd=sqrt(second/trials-mu*mu);
    need(abs(mu)<4.7*sd/sqrt(trials),"unexpected nonzero centered null");
    cout<<"null p="<<percent<<" mean="<<mu<<" se="<<(sd/sqrt(trials))<<'\n';
  }
  const int n=40,k=n/2;
  string a,b;
  for(int i=0;i<n;++i)for(int j=i+1;j<n;++j){
    a.push_back('0'+(i/k==j/k)); // two equally sized cliques, degree k-1
    b.push_back('0'+(i/k!=j/k&&i%k!=j%k)); // balanced bipartite minus a matching, same degree
  }
  const auto u=signature(a,n),v=signature(b,n);
  need(u.degree==v.degree&&u.tri>0&&v.tri<0,"regular code fixture did not isolate structure");
  for(double p:{0.27,0.40}){
    DegreeCode book(2,p,n);
    book.code={a,b};
    book.selected={u.degree,v.degree};
    Calibrator cal;
    need(cal.train(book,p,RClock::now()+chrono::seconds(4),160,0x63820e40c55016ULL),"synthetic fit");
    const uint64_t fence=llround(p*4294967296.0);
    vector<int> correct(3);
    int samples=1200;
    string displaced(a.size(),'0');
    SplitMix rng2{0xbb9313eaadc284ULL};
    for(int i=0;i<samples;++i){
      const int truth=i%2;
      flip_word(book.code[truth],displaced,rng2,fence);
      Signature q=signature(renumber(displaced,n,rng2),n);
      auto [d,e]=cal.learned(q);
      correct[0]+=incumbent_decode(book,q.degree)==truth;
      correct[1]+=d==truth;correct[2]+=e==truth;
    }
    need(correct[2]>correct[1],"triangle didn't resolve controlled same-degree confusion");
    cout<<"equal-degree fixture eps="<<p<<" correct="<<correct[0]<<','<<correct[1]<<','<<correct[2]
        <<" / "<<samples<<" mean residual gap="<<(cal.means[0].tri_resid-cal.means[1].tri_resid)<<'\n';
  }
  cout<<"440 permutation/complement/cubic checks, 2000 null trials, 2400 independent fixture decodes\n";
}

