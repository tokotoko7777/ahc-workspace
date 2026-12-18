    // Two-stage proposal, not a direct score bonus. Decrement a contested L2
    // target, then decide whether a second move could exploit the exposed L1.
    // All probabilities use declared moves predicted from public history.
    using BridgePair = std::pair<double,int>;
    struct BridgeTop {
        struct Slot{
            int v=-1,n=0,second=-1,ns=0;
            void push(int x){
                if(x>v)second=v,ns=n,v=x,n=1;
                else if(x==v)++n;
                else if(x>second)second=x,ns=1;
                else if(x==second)++ns;
            }
        };
        std::array<Slot,5> c;
        bool has=false;
        int n=0;
        std::array<double,profiles> second_eps{};
    };
    long long bridge_checked=0,bridge_offered=0,bridge_picked=0;
    double bridge_checksum=0;
    BridgeTop bridge_top(int p) const {
        BridgeTop ret;
        ret.n=int(choices[p].size());
        for(int a:choices[p]){
            const int k=type(s,p,a);
            ret.c[k].push(k==4?0:V[a]);
        }
        for(int k=0;k<profiles;++k){
            const auto& e=eps_post[p][k];
            if(use_eps()){
                for(int j=0;j<EN;++j)
                    ret.second_eps[k]+=e.prob[j]*(eps_nodes[j]*eps_nodes[j]);
                ret.second_eps[k]/=e.sum;
            }else{
                const double z=profile(p,k)[4];
                ret.second_eps[k]=z*z;
            }
        }
        return ret;
    }
    // Compare against best of all *other* legal cells, as leaving category
    // wd may expose a previously second-ranked same-category alternative.
    std::pair<double,double> bridge_conditional(
            const BridgeTop& f,int p,int a) const {
        const int cur=type(s,p,a),next=s.owner[a]==p?1:2,v=V[a];
        auto bins=f.c;
        const int vc=(cur==4)?0:v;
        auto& old=bins[cur];
        if(old.v==vc&&--old.n==0)old.v=old.second,old.n=old.ns;
        const double random=1./f.n;
        double first_no=0.,joint=0.,next_marginal=0.;
        for(int i=0;i<profiles;++i){
            const auto& w=profile(p,i);
            double best=-1.;int tie=0;
            for(int k=0;k<5;++k)if(bins[k].n){
                const double x=(k==4)?0.:bins[k].v*w[k];
                if(x>best)best=x,tie=0;
                if(x==best)tie+=bins[k].n;
            }
            const double v0=cur==4?0.:v*w[cur],v1=v*w[next];
            const auto greedy=[&](double x){return x>best?1.:x==best?1./(tie+1):0.;};
            const double x=greedy(v0), y=greedy(v1);
            const double bx=random-x, by=random-y, m=w[4], mm=f.second_eps[i];
            const double den=(1-x)-bx*m;
            first_no+=weights[p][i]*den;
            joint+=weights[p][i]*(den*y+((1-x)*m-bx*mm)*by);
            next_marginal+=weights[p][i]*(y+by*m);
        }
        return {first_no,BRIDGE==3?next_marginal:(first_no>0?std::clamp(joint/first_no,0.,1.):0.)};
    }
    // Exact marginal utility in a frozen-board, one-target model. In the
    // reference arm nobody on our side plays this cell; other rivals may
    // hurt one another. We do not treat any single rival as fixed strongest.
    double bridge_marginal(const Scores& s,int a,int o,int lv,
                           const std::array<double,8>& q) const {
        const int v=V[a];
        const auto f=[&](const Scores& x){return utility(x,lead(x));};
        const double base=f(s);
        double absent=1.;
        for(int p=1;p<M;++p)absent*=1.-q[p];
        auto ourselves=s;
        if(o==0){if(lv<U)ourselves[0]+=v;}
        else {
            if(o!=8)ourselves[o]-=v;
            if(lv<=1)ourselves[0]+=v;
        }
        double ans=(f(ourselves)-base)*(o==0?1.:absent);
        // If just one *nonowner* rival attempts the same target, our
        // participation cancels the rival's attack. If the owner attempts it,
        // its priority makes our attempted intervention irrelevant.
        for(int p=1;p<M;++p)if(p!=o&&q[p]>0.){
            double prob=q[p];
            for(int j=1;j<M;++j)if(j!=p)prob*=1.-q[j];
            auto solo=s;
            if(o!=8)solo[o]-=v;
            if(lv<=1)solo[p]+=v;
            ans+=prob*(base-f(solo));
        }
        return ans;
    }
    int bridge_promote(const Compact& b,const std::array<Prob,8>& probs,
                       std::vector<BridgePair>& rank,int turn,
                       const std::chrono::steady_clock::time_point deadline) {
        if(M<3||U<2||turn+1>=T||shortlist<2||rank.size()<=size_t(shortlist))return -1;
        auto best_immediate=0.;
        const double scale=b.score[0]+b.score[lead(b.score)];
        // Fast screen, then evaluate at most six excluded Lv2 targets in
        // incumbent order. Leave other root ranks and local blend untouched.
        std::array<BridgeTop,8> frames;
        std::array<bool,8> built{};
        int found=-1, count=0;
        double best=rank[shortlist-1].first;
        for(int i=0;i<shortlist&&i<int(rank.size());++i){
            const int a=rank[i].second;
            std::array<double,8> q{};
            for(int p=1;p<M;++p)q[p]=probs[p][a];
            best_immediate=std::max(best_immediate,scale*bridge_marginal(b.score,a,b.owner[a],b.level[a],q));
        }
        for(int i=shortlist;i<int(rank.size())&&count<6;++i){
            const int a=rank[i].second,o=b.owner[a];
            if(o==0||o==8||b.level[a]!=2)continue;
            if(std::chrono::steady_clock::now()>=deadline)break;
            ++count;
            std::array<double,8> q{};
            double first_no=1.;
            const Mask z=bit(a);
            for(int p=1;p<M;++p){
                if(!built[p]){
                    frames[p].has=(legal(b,p)&z)!=0;
                } else frames[p].has=(legal(b,p)&z)!=0;
                if(!frames[p].has)continue;
                if(BRIDGE==4){
                    first_no*=1.-probs[p][a];
                    q[p]=probs[p][a];
                    continue;
                }
                if(!built[p]){
                    frames[p]=bridge_top(p);
                    built[p]=true;
                }
                const auto [x,y]=bridge_conditional(frames[p],p,a);
                assert(std::abs(x-(1.-probs[p][a]))<1e-9);
                first_no*=x;
                q[p]=y;
            }
            Scores after=b.score;after[o]-=V[a];
            const double second=scale*bridge_marginal(after,a,o,1,q);
            const double value=rank[i].first+first_no*std::max(0.,second-best_immediate);
            ++bridge_checked;
            bridge_checksum+=second;
            if(value>best){best=value;found=i;}
        }
        if(found>=0){
            ++bridge_offered;
            const int offered=rank[found].second;
            if(BRIDGE!=2)std::rotate(rank.begin()+shortlist-1,rank.begin()+found,rank.begin()+found+1);
            return offered;
        }
        return -1;
    }
