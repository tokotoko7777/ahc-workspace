#define AHC061_DIFFERENTIAL
#include "guard.cpp"
#include <iomanip>
using namespace std;
// Replay a public trace. Check all successes, not only our chosen actions.
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Problem p;if(!p.init())return 1;
    long long trials=0,aim=0,returns=0,collision=0,tests=0;
    double error=0;
    for(int t=0;t<p.T;t++){
        const auto b=p.compact(p.s);
        const int a=b.piece[0],v=p.V[a];
        const int leader=*max_element(b.score.begin()+1,b.score.begin()+p.M);
        const auto my=p.allowed(p.s,0);
        for(int j=1;j<p.M;j++){p.choices[j]=p.allowed(p.s,j);p.forecast(j);}
        if(p.U>1&&p.M>2)for(int k=0;k<48;k+=3){
            array<Problem::Greedy,8> foe{},other{};
            for(int j=1;j<p.M;j++){
                const int type=(k+11*j)%48;
                foe[j]=p.opponent(b,j,type,.05,.2);
                other[j]=p.opponent(b,j,type,.97,.9);
            }
            const auto odds=p.distribution(b,foe,leader);
            double d[3]={},cost=0;
            for(int mask=0;mask<(1<<(p.M-1));mask++){
                double f=1.;
                for(int j=1;j<p.M;j++)f*=((mask>>(j-1))&1)?foe[j].exposed:1.-foe[j].exposed;
                d[min(2,__builtin_popcount(mask))]+=f;
                if(__builtin_popcount(mask)==1){
                    const int j=__builtin_ctz(mask)+1;
                    const int push=b.level[a]>1?0:max(0,b.score[j]+v-leader);
                    cost+=f*(v+double(b.score[0])/leader*push);
                }
            }
            const double dif=max({abs(odds.zero-d[0]),abs(odds.one-d[1]),abs(odds.many-d[2]),abs(cost-odds.cost)/v});
            assert(dif<1e-11);
            error=max(error,dif);
            ++tests;
            for(int mode:{1,2,3,4,5}){
                p.guard=mode;
                const int play=p.own(b,foe,t,2);
                assert(play==p.own(b,other,t,2));
                assert(find(my.begin(),my.end(),play)!=my.end());
                const double risk=p.pressure(b,foe,leader);
                for(int z:my){
                    const double value=p.bonus(b,z,.75,.70,risk,t);
                    bool allowed=b.owner[z]!=0&&b.owner[z]<p.M&&b.level[z]>=2&&t<p.T-1;
                    if(!allowed)assert(value==0.);
                    else{
                        double want;
                        if(mode==2)want=.65*.70*.20*p.V[z]*.75;
                        else if(mode==4)want=.65*.70*.20*v;
                        else if(mode==3&&d[1]>0)want=.65*.70*(d[1]+d[2])*cost/d[1];
                        else want=.65*(mode==5?1.:.70)*cost;
                        assert(abs(value-want)<1.e-7);
                        ++aim;
                    }
                    ++trials;
                }
            }
        }
        array<int,8> actions{};
        for(int j=0;j<p.M;j++){assert(cin>>actions[j]);if(j)p.observe(j,actions[j]);}
        for(int x:my){
            if(b.owner[x]==0||b.owner[x]>=p.M||b.level[x]<2)continue;
            auto hypothetical=actions;hypothetical[0]=x;
            auto after=p.simulate(p.s,hypothetical);
            assert(after.piece[0]==a&&after.owner[a]==0&&after.level[a]==b.level[a]);
            bool contested=count(actions.begin()+1,actions.begin()+p.M,x)>0;
            assert((after.level[x]<b.level[x])==!contested);
            collision+=contested;returns++;
        }
        p.s=p.simulate(p.s,actions);
    }
    cout<<p.M<<' '<<p.U<<' '<<tests<<' '<<trials<<' '<<aim<<' '<<returns<<' '<<collision<<' '<<setprecision(12)<<error<<'\n';
}
