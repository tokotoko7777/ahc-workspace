#define AHC061_DIFFERENTIAL
#include "v1.cpp"
#include <random>
#include <iomanip>
using namespace std;
using Action=array<int,8>;
// Independent: group by destination over 100 cells, then allocate ownership
// and calculate all player scores from scratch.
Problem::Scores full(const Problem& p,State s,const Action& a) {
    array<int,100> incoming{};
    for(int j=0;j<p.M;j++)incoming[a[j]]|=1<<j;
    for(int k=0;k<100;k++)if(incoming[k]){
        int player=__builtin_ctz(incoming[k]),owner=s.owner[k];
        if(__builtin_popcount(incoming[k])>1){
            if(owner<0||!(incoming[k]&(1<<owner)))continue;
            player=owner;
        }
        if(owner==player)s.level[k]=min(s.level[k]+1,p.U);
        else if(s.level[k]<=1) s.level[k]=1,s.owner[k]=player;
        else --s.level[k];
    }
    Problem::Scores totals{};
    for(int k=0;k<100;k++)if(s.owner[k]>=0)totals[s.owner[k]]+=p.V[k]*s.level[k];
    return totals;
}
struct Batch{State s;Problem::Compact b;Action moves;vector<int> opts;};
int main(){
    Problem p;
    if(!p.init())return 3;
    vector<Batch> batches;mt19937 rng(61000101);
    long long tests=0,multi=0,blocked=0,unclaimed=0,attack=0,guard=0,switched=0,flipped=0;
    for(int t=0;t<p.T;t++){
        for(int j=0;j<p.M;j++)p.choices[j]=p.allowed(p.s,j);
        const auto b=p.compact(p.s);
        Action req{};
        for(int j=0;j<p.M;j++)assert(cin>>req[j]);
        for(int r=0;r<24;r++){
            auto m=req;
            int target=p.choices[0][rng()%p.choices[0].size()];
            if(r)for(int j=1;j<p.M;j++){
                const auto& opts=p.choices[j];
                m[j]=opts[rng()%opts.size()];
                if(r%3!=0&&find(opts.begin(),opts.end(),target)!=opts.end())m[j]=target;
            }
            auto f=p.requests(b,m);
            m[0]=p.s.piece[0];
            auto stay=full(p,p.s,m);
            if(b.level[m[0]]<p.U)stay[0]-=p.V[m[0]];
            assert(f.base==stay);
            batches.push_back({p.s,b,m,p.choices[0]});
            for(int a:p.choices[0]){
                m[0]=a;
                auto scores=full(p,p.s,m);
                auto quick=p.revised(b,f,a);
                auto copy=b;p.evolve(copy,m);
                assert(quick==scores&&scores==copy.score);
                const int l=max_element(scores.begin()+1,scores.begin()+p.M)-scores.begin();
                assert(p.lead(quick)==l);
                assert(abs(log1p(double(scores[0])/scores[l])-p.utility(quick,l))<1e-13);
                int c=count(m.begin()+1,m.begin()+p.M,a);
                tests++;multi+=c>=2;blocked+=c==1;
                unclaimed+=b.owner[a]==8;
                attack+=b.owner[a]!=0&&b.owner[a]!=8;
                guard+=b.owner[a]==0&&c>0;
                switched+=l!=p.lead(b.score);
                flipped+=l!=p.lead(f.base);
            }
        }
        p.s=p.simulate(p.s,req);
    }
    double times[2]={};long long checks[2]={};
    for(int j=0;j<6;j++){
        const int mode=(j%2)^(j%4==2||j%4==3);
        const auto start=chrono::steady_clock::now();
        long long checksum=0;
        for(const auto& part:batches){
            if(mode){
                auto f=p.requests(part.b,part.moves);
                for(int a:part.opts){
                    auto scores=p.revised(part.b,f,a);
                    checksum+=scores[0]*3+scores[p.lead(scores)];
                }
            }else{
                auto x=part.moves;
                for(int a:part.opts){
                    x[0]=a;
                    auto scores=full(p,part.s,x);
                    checksum+=scores[0]*3+scores[p.lead(scores)];
                }
            }
        }
        times[mode]+=chrono::duration<double>(chrono::steady_clock::now()-start).count();
        checks[mode]+=checksum;
    }
    assert(checks[0]==checks[1]);
    cout<<setprecision(12)<<p.M<<' '<<p.U<<' '<<tests<<' '<<multi<<' '<<blocked<<' '<<unclaimed<<' '<<attack<<' '<<guard<<' '<<switched<<' '<<flipped<<' '<<times[0]<<' '<<times[1]<<' '<<checks[0]<<'\n';
}
