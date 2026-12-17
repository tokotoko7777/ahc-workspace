    using Scores=std::array<int,8>;
    // 'base' contains the simultaneous scores after all AI requests but before
    // our request. Only the target cell can need undo/replay.
    struct OtherFrame {
        Scores base;
        std::array<uint8_t,100> single{};
        Mask seen=0;
    };
    OtherFrame requests(const Compact& b,const std::array<int,8>& proposals) const {
        OtherFrame f; f.base=b.score;
        for(int j=1;j<M;j++){
            int a=proposals[j];
            f.single[a]=(f.seen&bit(a))?0:j;
            f.seen|=bit(a);
        }
        for(int j=1;j<M;j++){
            int a=proposals[j], o=b.owner[a], lv=b.level[a], v=V[a];
            if(o==j){if(lv<U)f.base[j]+=v;continue;}
            if(f.single[a]!=j) continue;
            if(o!=8) f.base[o]-=v;
            if(lv<=1) f.base[j]+=v;
        }
        return f;
    }
    Scores revised(const Compact& b,const OtherFrame& f,int a)const{
        auto s=f.base;
        const int j=f.single[a],o=b.owner[a],lv=b.level[a],v=V[a];
        if(j!=0&&j!=o){
            if(o!=8)s[o]+=v;      // annul the sole attack
            if(lv<=1)s[j]-=v;     // annul the resulting transfer
        }
        if(o==0){
            if(lv<U)s[0]+=v;       // owner keeps priority even in a collision
        }else if(!(f.seen&bit(a))){
            if(o!=8)s[o]-=v;
            if(lv<=1)s[0]+=v;
        }
        return s;
    }
    int lead(const Scores& s)const{
        int best=1;for(int j=2;j<M;j++)if(s[j]>s[best])best=j;
        return best;
    }
    double utility(const Scores& s,int l)const{
        return std::log1p(double(s[0])/s[l]);
    }
    // Alternate arm: smooth the max *after* resolving rival-rival fights. At
    // the terminal turn the plain maximum is applied in all non-placebo arms.
    double reserve(const Scores& s,int l,double future)const{
        int second=0;
        for(int j=1;j<M;j++)if(j!=l)second=std::max(second,s[j]);
        return std::log1p(s[0]/(s[l]-.35*future*(s[l]-second)));
    }
    static constexpr int COUNT=128;
    struct RootStats {
        std::array<double,100> mean{},switch_chance{},pred{};
    };
    int rival_mode=1,eps_mode=1,shadow_mode=0,policy_mode=0;
    long long root_samples=0,root_tests=0,root_switches=0,root_flips=0;
    double diag_checksum=0.;
    RootStats root_value(const Compact& b,const std::array<Prob,8>& probs,int turn){
        const int leader=lead(b.score);
        // Independent stratification per opponent. All our actions see exactly
        // the same opponent draws. No consumption of the rollout RNG.
        RNG rng{algorithm_seed^uint32_t((turn+17)*0x9e3779b9u)};
        std::array<std::array<int,8>,COUNT> moves;
        for(int p=1;p<M;p++){
            int k=0;
            double partial=probs[p][choices[p][0]];
            for(int i=0;i<COUNT;i++){
                const double u=(i+rng.u())/COUNT;
                while(u>=partial&&k+1<int(choices[p].size()))
                    partial+=probs[p][choices[p][++k]];
                moves[i][p]=choices[p][k];
            }
            for(int i=COUNT-1;i>0;i--){
                const int h=int(rng.u()*(i+1));
                std::swap(moves[h][p],moves[i][p]);
            }
        }
        const double future=double(T-turn-1)/T;
        const double scale=b.score[0]+b.score[leader];
        RootStats r;
        for(const auto& row:moves){
            const auto f=requests(b,row);
            const int ref=lead(f.base);
            const double old=rival_mode==2?utility(f.base,leader):
                rival_mode==3?reserve(f.base,ref,future):utility(f.base,ref);
            ++root_samples;
            for(int a:choices[0]){
                const auto now=revised(b,f,a);
                const int l=lead(now);
                const double val=rival_mode==2?utility(now,leader):
                    rival_mode==3?reserve(now,l,future):utility(now,l);
                r.mean[a]+=val-old;
                r.switch_chance[a]+=(l!=leader);
                r.pred[a]+=utility(now,l);
                ++root_tests;root_switches+=l!=leader;root_flips+=l!=ref;
            }
        }
        for(int a:choices[0]){
            r.mean[a]*=scale/COUNT;
            r.pred[a]/=COUNT;
            r.switch_chance[a]/=COUNT;
            diag_checksum+=r.mean[a];
        }
        return r;
    }
