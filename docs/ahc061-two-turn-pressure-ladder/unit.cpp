#define AHC061_DIFFERENTIAL
#include "candidate.cpp"
#include <random>
#include <iomanip>
long double hit(const Problem& p,int player,int k,int target,const State& st) {
    const auto& choices=p.choices[player];
    double vmax=-1.;int cnt=0;double value=-1.;
    for(int a:choices){
        int kind=p.type(st,player,a);
        double z=kind==4?0.:p.V[a]*p.profile(player,k)[kind];
        if(a==target)value=z;
        if(z>vmax)vmax=z,cnt=0;
        if(z==vmax)++cnt;
    }
    assert(value>=0&&cnt>0);
    return value==vmax?1.L/cnt:0.L;
}
Problem::Scores local(const Problem& p,int a,const State& st,unsigned mask,bool ours){
    State now=st;
    if(ours)mask|=1u;
    const int o=st.owner[a];
    int winner=-1;
    if(o>=0&&(mask>>o&1))winner=o;
    else if(std::popcount(mask)==1)winner=std::countr_zero(mask);
    if(winner!=-1){
        if(winner==o)now.level[a]=std::min(p.U,st.level[a]+1);
        else if(st.level[a]<=1)now.owner[a]=winner,now.level[a]=1;
        else --now.level[a];
    }
    return p.land(now);
}
int main() {
    using namespace std;
    mt19937 rng(7676767);uint64_t joint=0,local_cases=0,weighted=0,boards=0,net_negative=0;
    long double err=0,err_local=0,eps_effect_max=0;
    for(int ic=0;ic<84;++ic){
        Problem p;
        p.N=10;p.M=2+ic%7;p.U=2+ic%4;p.T=100;
        p.s.owner.fill(-1);
        for(int i=0;i<100;++i){
            p.V[i]=ic%3?900+int(rng()%17)*91:1000;
            const int d[]{-10,-1,1,10};
            for(int x:d)if(i+x>=0&&i+x<100&& (std::abs(x)==10||(i+x)/10==i/10))p.adjacent[i].push_back(i+x);
        }
        for(int j=0;j<p.M;++j){
            int a=rng()%100;
            while(p.s.owner[a]>=0)a=(a+1)%100;
            p.s.owner[a]=j;p.s.level[a]=1;p.s.piece[j]=a;
        }
        p.eps_setup();
        for(int j=1;j<p.M;++j){
            double total=0;
            for(int k=0;k<Problem::profiles;++k){
                p.weights[j][k]=1+rng()%753;
                total+=p.weights[j][k];
                auto& e=p.eps_post[j][k];e=p.eps_start();
                auto& v=p.mutable_param[j][k];
                for(int q=0;q<4;++q)v[q]=(.3+double(rng()%8)*.1);
                for(int x=0;x<ic%41;++x)p.eps_step(e, (rng()%3==0)?5.0: (rng()%3==0)?2.0:0.0);
                v[4]=e.mean;
            }
            for(double& w:p.weights[j])w/=total;
        }
        for(int t=0;t<92;++t){
            ++boards;
            for(int j=0;j<p.M;++j)p.choices[j]=p.allowed(p.s,j);
            if(t%2==0){
                std::array<Problem::BridgeTop,8> f;
                std::array<Problem::Prob,8> pred;
                for(int j=1;j<p.M;++j)f[j]=p.bridge_top(j),pred[j]=p.forecast(j);
                for(int a:p.choices[0]){
                    const auto& old=p.s;const int owner=old.owner[a],lv=old.level[a];
                    if(owner>0&&lv==2){
                        auto new_state=p.s;new_state.level[a]=1;
                        for(int j=1;j<p.M;++j){
                            if(!std::binary_search(p.choices[j].begin(),p.choices[j].end(),a))continue;
                            const auto [nx,py]=p.bridge_conditional(f[j],j,a);
                            long double den=0.,num=0.,weighted_mean=0.;
                            for(int k=0;k<Problem::profiles;++k){
                                const auto a0=hit(p,j,k,a,old),a1=hit(p,j,k,a,new_state);
                                const auto& e=p.eps_post[j][k];
                                for(int z=0;z<Problem::EN;++z){
                                    const auto ep=p.eps_nodes[z];
                                    const long double w=p.weights[j][k]*(e.prob[z]/e.sum);
                                    const long double v=ep/p.choices[j].size();
                                    const long double q0=v+(1-ep)*a0,q1=v+(1-ep)*a1;
                                    den+=w*(1-q0);num+=w*(1-q0)*q1;
                                    weighted_mean+=w*q1;
                                }
                            }
                            err=std::max(err,std::abs(den-nx));
                            err=std::max(err,std::abs(num/den-py));
                            err=std::max(err,std::abs(1-pred[j][a]-den));
                            eps_effect_max=std::max(eps_effect_max,std::abs(weighted_mean-num/den));
                            ++joint;
                        }
                    }
                    if(t%10!=0)continue;
                    std::array<double,8> q{};
                    for(int j=1;j<p.M;++j)q[j]=std::binary_search(p.choices[j].begin(),p.choices[j].end(),a)?double(rng()%11)/10:0.0;
                    const auto sc=p.land(old);
                    const auto got=p.bridge_marginal(sc,a,owner<0?8:owner,lv,q);
                    long double want=0.;
                    for(unsigned m=0;m<1u<<(p.M-1);++m){
                        long double mass=1;
                        for(int j=1;j<p.M;++j)mass*=(m>>(j-1)&1)?q[j]:(1.-q[j]);
                        if(mass==0)continue;
                        auto x=local(p,a,old,m<<1,true),y=local(p,a,old,m<<1,false);
                        const int xa=*std::max_element(x.begin()+1,x.begin()+p.M);
                        const int ya=*std::max_element(y.begin()+1,y.begin()+p.M);
                        want+=mass*(std::log1p((long double)x[0]/xa)-std::log1p((long double)y[0]/ya));++weighted;
                    }
                    ++local_cases;net_negative+=(want< -1e-12);
                    err_local=std::max(err_local,std::abs(want-got));
                }
            }
            std::array<int,8> a{};
            for(int j=0;j<p.M;++j){
                auto& d=p.choices[j];
                a[j]=d[rng()%d.size()];
            }
            p.s=p.simulate(p.s,a);
        }
    }
    assert(joint>5000&&local_cases>4000&&weighted>local_cases&&err<1e-12L&&err_local<1e-12L&&net_negative>0);
    cout<<setprecision(12)<<"synthetic states "<<boards<<" conditionals "<<joint<<" max_error "<<err
        <<" largest_conditioning_change "<<eps_effect_max<<" score cases "<<local_cases
        <<" subsets "<<weighted<<" negative "<<net_negative<<" max_score_error "<<err_local<<"\n";
}
