#define AHC061_DIFFERENTIAL
#include "guard.cpp"
#include <iomanip>
using namespace std;
// Input: public header + a recorded public action tape. No generator data.
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Problem p;
    if(!p.init())return 3;
    assert(p.M>2&&p.guard==1);
    int checked=0,reachable=0,combined=0,fort=0,saved=0;
    for(int t=0;t<100;++t){
        const auto b=p.compact(p.s);
        const int a=b.piece[0],v=p.V[a];
        const int leader=*max_element(b.score.begin()+1,b.score.begin()+p.M);
        auto vacated=b;vacated.occupied&=~p.bit(a);
        for(int j=1;j<p.M;j++){
            p.choices[j]=p.allowed(p.s,j);
            p.forecast(j);
        }
        for(int k=0;k<p.profiles;++k){
            array<Problem::Greedy,8> opponents{};
            for(int j=1;j<p.M;j++){
                int z=(k+7*j)%p.profiles;
                auto g=p.opponent(b,j,z,.42,.25);
                auto mirror=p.opponent(b,j,z,.57,.81);
                assert(mirror.exposed==g.exposed&&mirror.mask==g.mask);
                auto ref=p.opponent(vacated,j,z,.42,.25);
                double expected=0;
                if(ref.legal_mask&p.bit(a)){
                    expected=ref.random+((ref.mask&p.bit(a))?ref.chosen:0.);
                    ++reachable;
                }
                assert(abs(expected-g.exposed)<1e-12);
                opponents[j]=g;
                ++checked;
            }
            // Enumerate every subset of challengers independently.
            double cost=0,one=0,any=0;
            for(int mask=1;mask<(1<<(p.M-1));++mask){
                double prob=1;
                for(int j=1;j<p.M;j++)prob*=(mask>>(j-1)&1)?opponents[j].exposed:1.-opponents[j].exposed;
                any+=prob;
                if((mask&(mask-1))==0){
                    int j=__builtin_ctz(mask)+1;
                    const int push=b.level[a]>1?0:max(0,b.score[j]+v-leader);
                    cost+=prob*(v+double(b.score[0])/leader*push);
                    one+=prob;
                }
            }
            p.guard=1;
            assert(abs(cost-p.pressure(b,opponents,leader))<1e-7);
            p.guard=3;
            assert(abs((one?any*cost/one:0.)-p.pressure(b,opponents,leader))<1e-7);
            p.guard=1;
            ++combined;
        }
        const auto legal=p.allowed(p.s,0);
        for(auto x:legal){
            if(b.owner[x]==0||b.owner[x]==8||b.level[x]<2)continue;
            array<int,8> acts=b.piece;
            acts[0]=x;
            auto after=p.simulate(p.s,acts);
            ++fort;
            assert(after.piece[0]==a&&after.owner[a]==0&&after.level[a]==b.level[a]);
            assert(after.level[x]+1==b.level[x]);
            saved+=v;
        }
        array<int,8> actual{};
        for(int j=0;j<p.M;j++){
            assert(cin>>actual[j]);if(j)p.observe(j,actual[j]);
        }
        p.s=p.simulate(p.s,actual);
    }
    cout<<p.M<<' '<<p.U<<' '<<checked<<' '<<reachable<<' '<<combined<<' '<<fort<<' '<<saved<<'\n';
}
