#define AHC025_CERT_TEST
#include "candidate.cpp"
using namespace std;
using cert::Set;
struct Event {Set l,r;int sign;};
struct Tape {int n,d;vector<Event> rank,actual;};
int main(int argc,char**argv){
 ios::sync_with_stdio(false);cin.tie(nullptr);
 if(argc!=3)return 2;
 const int mode=atoi(argv[1]),repeat=atoi(argv[2]);
 vector<Tape> tt;
 int T;cin>>T;assert(T>0);
 for(int t=0;t<T;++t){
    Tape x;int nr,nq;cin>>x.n>>x.d>>nr>>nq;
    auto get=[&](){int a,b,i;Event e{};cin>>a>>b;while(a--){cin>>i;e.l.add(i);}while(b--){cin>>i;e.r.add(i);}cin>>e.sign;return e;};
    for(int k=0;k<nr;++k)x.rank.push_back(get());
    for(int k=0;k<nq;++k)x.actual.push_back(get());
    assert(cin);tt.push_back(std::move(x));
 }
 uint64_t hash=0;int nobs=0, hits[2]={},ns=0;double nll[2]={};
 auto start=chrono::steady_clock::now();
 for(int k=0;k<repeat;++k)for(const auto& x:tt){
    int pos=0;vector<int> ids(x.n);iota(ids.begin(),ids.end(),0);mt19937 rng(5911291);
    // The tape uses the same split and rank budget as production. Feed its
    // answers; the tape may have used fewer comparisons than the cap.
    auto buckets=budgeted_order_buckets(move(ids),x.rank.size(),[&](int a,int b){
        auto e=x.rank.at(pos++);
        assert(e.l==Set::one(a)&&e.r==Set::one(b));return e.sign;
    },rng);
    assert(pos==int(x.rank.size()));
    Balancer base(x.n,x.d);base.initialize(buckets,rng);
    Moments m(base.w,buckets,x.d,.018);
    cert::Book seen(3*x.n);
    for(auto [l,r,sg]:x.actual){
        if(k==0){
            double mu0=0,mu=0,pr=0;
            auto a=l.items();auto b=r.items();
            for(int i:a){mu0+=base.w[i];mu+=m.mean[i];}
            for(int i:b){mu0-=base.w[i];mu-=m.mean[i];}
            if(sg && !seen.exact.contains(l<r?cert::Edge{l,r}:cert::Edge{r,l})){
                hits[0]+=sg*mu0>0;hits[1]+=sg*mu>0;++ns;
                vector<int> ij=a;ij.insert(ij.end(),b.begin(),b.end());
                for(int i=0;i<int(ij.size());++i)for(int j=0;j<int(ij.size());++j)
                    pr+=((i<int(a.size()))==(j<int(a.size()))?1:-1)*m.C[ij[i]][ij[j]];
                nll[1]-=log(max(1e-9,.5*erfc(-sg*mu/sqrt(2*(pr+m.noise)))));
            }
        }
        if(seen.exact.contains(l<r?cert::Edge{l,r}:cert::Edge{r,l}))continue;
        seen.remember(l,r,sg);++nobs;
        if(mode)m.observe<true>(l,r,sg);else m.observe(l,r,sg);
    }
    for(int i=0;i<x.n;++i)hash=cert::EdgeHash::mix(hash^bit_cast<uint64_t>(m.mean[i])^rotl(bit_cast<uint64_t>(m.C[i][i]),17));
 }
 auto stop=chrono::steady_clock::now();
 cout<<"mode="<<mode<<" hash="<<hash<<" queries="<<nobs<<" prediction="<<hits[0]<<','<<hits[1]<<'/'<<ns<<" online_nll="<<nll[1]/ns <<" seconds="<<chrono::duration<double>(stop-start).count()<<'\n';
}
