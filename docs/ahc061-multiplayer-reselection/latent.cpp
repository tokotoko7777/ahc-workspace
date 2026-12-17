// Static pressure if a piece leaves. Analysis only, public observations only.
#define AHC061_DIFFERENTIAL
#include "v5.cpp"
#include <iomanip>
using namespace std;
struct Pressure {
    int location=-1,level=0,mass=0,contacts=0;
    double none=1,only=0;
    bool left=false,fort=false,hurt=false;
    int captures=0;
};
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Problem p;if(!p.init())return 3;
    Pressure prev;
    cout<<setprecision(14);
    for(int t=0;t<100;++t){
        const auto b=p.compact(p.s);
        Pressure now;
        const int a=b.piece[0];
        now.location=a;now.level=b.level[a];now.mass=p.V[a];
        auto vacated=b;
        vacated.occupied&=~p.bit(a);
        for(int j=1;j<p.M;j++){
            auto& allowed=p.choices[j];
            allowed=p.allowed(p.s,j);
            p.forecast(j);
            const bool reach=(p.legal(vacated,j)&p.bit(a))!=0;
            // Check against a separate flood-fill in the full representation
            // after temporarily removing only our occupied cell.
            bool found=false;
            bool visited[100]={};
            vector<int> q{p.s.piece[j]};visited[q[0]]=true;
            for(size_t k=0;k<q.size();k++)for(int i:p.adjacent[q[k]]){
                if(i==a)found=true;
                if(p.s.owner[i]==j&&!visited[i]){q.push_back(i);visited[i]=true;}
            }
            assert(found==reach);
            if(!reach)continue;
            now.contacts++;
            double hazard=0;
            for(int k=0;k<p.profiles;k++){
                const auto& w=p.profile(j,k);
                const double val=p.V[a]*w[b.level[a]==1?2:3];
                const double best=p.best_value[j][k];
                const int ties=p.best_count[j][k];
                const double greedy=val>best?1.:val==best?1./(ties+1):0.;
                hazard+=p.weights[j][k]*(w[4]/(allowed.size()+1)+(1-w[4])*greedy);
            }
            allowed.push_back(a);
            const double exact=p.original_forecast(j)[a];
            assert(abs(hazard-exact)<1e-12);
            allowed.pop_back();
            p.forecast(j);
            now.only=now.only*(1-hazard)+now.none*hazard;
            now.none*=1-hazard;
        }
        array<int,8> mv{};
        for(int j=0;j<p.M;j++){assert(cin>>mv[j]);if(j)p.observe(j,mv[j]);}
        const auto next=p.simulate(p.s,mv);
        const int target=mv[0];
        now.left=(a!=next.piece[0]);
        now.fort=b.owner[target]!=0&&b.owner[target]<p.M&&b.level[target]>1;
        now.hurt=now.fort&&next.level[target]<b.level[target];
        assert(!now.fort||!now.left);
        assert(next.owner[a]==0&&next.level[a]>=now.level);
        if(t){
            const int prev_cell=prev.location;
            int count=0;
            for(int j=1;j<p.M;j++)count+=mv[j]==prev_cell;
            bool lost=next.owner[prev_cell]!=0||next.level[prev_cell]<prev.level;
            assert(lost==(prev.left&&count==1&&target!=prev_cell));
            cout<<t-1<<' '<<prev.mass<<' '<<prev.left<<' '<<prev.fort<<' '<<prev.hurt<<' '
                <<prev.contacts<<' '<<1-prev.none<<' '<<prev.only<<' '
                <<count<<' '<<(target==prev_cell)<<' '<<lost<<'\n';
        }
        prev=now;p.s=next;
    }
}
