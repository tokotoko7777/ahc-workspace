    // The rollout state keeps occupancy, connectivity, and scores exact.
    using Mask=__uint128_t;
    static constexpr Mask bit(int i){return Mask(1)<<i;}
    static constexpr Mask all=(Mask(1)<<100)-1;
    static constexpr Mask col0=Mask(0x4010040)<<64 | Mask(0x1004010040100401ULL);
    static Mask grow(Mask b){return (b>>10)|(b<<10)|((b&~col0)>>1)|((b&~(col0<<9))<<1);}
    static int pop(Mask m){return __builtin_popcountll(uint64_t(m))+__builtin_popcountll(uint64_t(m>>64));}
    static int first(Mask m){
        const uint64_t lo=m;
        return lo?__builtin_ctzll(lo):64+__builtin_ctzll(uint64_t(m>>64));
    }
    static int pull(Mask& m){int j=first(m);m&=m-1;return j;}
    static int select(Mask m,int n){
        uint64_t lo=m;
        const int low=__builtin_popcountll(lo);
        int offset=0;
        if(n>=low){n-=low;lo=m>>64;offset=64;}
        while(n--)lo&=lo-1;
        return offset+__builtin_ctzll(lo);
    }
    std::array<Mask,13> value_groups{};
    std::array<Mask,100> same_value{};
    void prepare_groups(){
        std::array<int,100> ids;
        std::iota(ids.begin(),ids.end(),0);
        std::stable_sort(ids.begin(),ids.end(),[&](int a,int b){return V[a]>V[b];});
        for(int i=0;i<100;++i)value_groups[i/8]|=bit(ids[i]);
        for(int i=0;i<100;){
            int j=i;Mask equal=0;
            while(j<100&&V[ids[i]]==V[ids[j]])equal|=bit(ids[j++]);
            for(;i<j;++i)same_value[ids[i]]=equal;
        }
    }
    struct Compact {
        std::array<Mask,8> mine{};
        Mask occupied=0,unclaimed=all,one=0,full=0;
        std::array<uint8_t,100> owner{},level{};
        std::array<int,8> piece{},score{};
    };
    struct RNG{
        uint32_t s;
        uint32_t next(){s^=s<<13;s^=s>>17;s^=s<<5;return s;}
        double u(){return (next()+.5)/4294967296.;}
    };
    Compact compact(const State& cur)const{
        Compact b;
        b.piece=cur.piece;
        for(int i=0;i<100;++i){
            const int p=cur.owner[i];
            b.owner[i]=p<0?8:p;b.level[i]=cur.level[i];
            if(p>=0){
                Mask q=bit(i);b.mine[p]|=q;b.unclaimed^=q;
                b.score[p]+=V[i]*cur.level[i];
                if(cur.level[i]==1)b.one|=q;
                if(cur.level[i]==U)b.full|=q;
            }
        }
        for(int i=0;i<M;++i)b.occupied|=bit(b.piece[i]);
        return b;
    }
    static Mask connected(const Compact& b,int p){
        Mask cells=bit(b.piece[p]),prev;
        do{prev=cells;cells|=grow(cells)&b.mine[p];}while(prev!=cells);
        return cells;
    }
    static Mask legal(const Compact& b,int p){
        const Mask conn=connected(b,p);
        return (conn|grow(conn))&all&(~b.occupied|bit(b.piece[p]));
    }
    void evolve(Compact& b,const std::array<int,8>& moves)const{
        Mask seen=0,dups=0;
        for(int p=0;p<M;++p){Mask q=bit(moves[p]);dups|=seen&q;seen|=q;}
        for(int p=0;p<M;++p){
            int a=moves[p],o=b.owner[a],lv=b.level[a];
            Mask q=bit(a);
            if((dups&q)&&o!=p)continue;
            if(o==p){
                if(lv<U){
                    ++b.level[a];b.score[p]+=V[a];
                    if(lv==1)b.one^=q;
                    if(lv+1==U)b.full|=q;
                }
            }else if(lv<=1){
                if(o<8)b.mine[o]^=q,b.score[o]-=V[a];
                else b.unclaimed^=q;
                b.one|=q;
                if(U==1)b.full|=q;
                b.owner[a]=p;b.level[a]=1;b.mine[p]|=q;b.score[p]+=V[a];
            }else{
                --b.level[a];b.score[o]-=V[a];
                if(lv==2)b.one|=q;
                if(lv==U)b.full^=q;
                continue;
            }
            b.occupied^=bit(b.piece[p]);b.occupied|=q;b.piece[p]=a;
        }
    }
    struct Greedy {
        Mask mask=0,legal_mask=0;
        double random=0,chosen=0;
        int move=0;
    };
    Greedy opponent(const Compact& b,int p,int model,double r1,double r2)const{
        Mask choices=legal(b,p);
        const auto& w=param[model];
        double best=-1;Mask winners=0;
        Mask us=choices&b.mine[p],empty=choices&b.unclaimed;
        Mask other=choices&~(us|empty);
        std::array<Mask,5> cats{empty,us&~b.full,other&b.one,other&~b.one,us&b.full};
        for(int i=0;i<5;++i)if(cats[i]){
            double wv=0;Mask ties=cats[i];
            if(i<4){
                int winner=-1,vmax=-1;
                for(Mask group:value_groups)if(Mask here=group&cats[i]){
                    for(;here;){
                        int x=pull(here);
                        if(V[x]>vmax)vmax=V[x],winner=x;
                    }
                    break;
                }
                wv=vmax*w[i];ties&=same_value[winner];
            }
            if(wv>best)best=wv,winners=0;
            if(wv==best)winners|=ties;
        }
        Mask q=r1<w[4]?choices:winners;
        return {winners,choices,w[4]/pop(choices),(1-w[4])/pop(winners),select(q,int(r2*pop(q)))};
    }
    struct Frame{
        std::array<double,8> r1{},r2{};
    };
    struct Scenario {
        std::array<int,8> type{};
        std::array<Frame,12> frame;
    };
    Scenario scenario(RNG& rng,int depth)const{
        Scenario c;
        for(int p=1;p<M;++p){
            double u=rng.u();int k=0;
            while(k<profiles-1&&(u-=weights[p][k])>0)++k;
            c.type[p]=k;
        }
        for(int d=0;d<depth;++d)for(int p=1;p<M;++p)
            c.frame[d].r1[p]=rng.u(),c.frame[d].r2[p]=rng.u();
        return c;
    }
    int own(const Compact& b,const std::array<Greedy,8>& foe,int turn,int style)const{
        Mask conn=connected(b,0);
        Mask reach=(conn|grow(conn))&all;
        Mask mask=reach&(~b.occupied|bit(b.piece[0]));
        int high=*std::max_element(b.score.begin()+1,b.score.begin()+M);
        double best=-1;int choice=b.piece[0];
        for(;mask;){
            int a=pull(mask),o=b.owner[a],lv=b.level[a];
            const Mask z=bit(a);
            double safe=1,once=0;
            for(int p=1;p<M;++p)if(foe[p].legal_mask&z){
                const double hit=(foe[p].mask&z?foe[p].chosen:0)+foe[p].random;
                once=once*(1-hit)+safe*hit;safe*=1-hit;
            }
            const double future=1.0-turn/100.;
            double val=0;
            double harm=o==8?0:(.40+.6*double(b.score[o])/high);
            if(o==8)val=1.0+future*(.45+.16*(U-1));
            else if(o==0)val=(lv<U?1.:0.)+(style>=2?once:1-safe)*(style>=1?1.22:.78);
            else if(lv==1)val=1.0+(.75+.22*future)*harm;
            else val=(.75+.4*future)*harm;
            val*=V[a]*(o==0?1.:safe);
            if(style&&o!=0&&lv<=1&&future>.10){
                // Geography conditional on a real capture, only at the new interface.
                int maxv=0,sum=0;
                for(Mask border=grow(z)&~reach&all;border;){
                    int i=pull(border);
                    if(b.owner[i]==8||b.level[i]==1){
                        maxv=std::max(maxv,V[i]);sum+=V[i];
                    }
                }
                val+=safe*future*(.24*maxv+.07*sum);
            }
            if(val>best)best=val,choice=a;
        }
        return choice;
    }
    double compact_value(const Compact& b,const double scale) const{
        const int high=*std::max_element(b.score.begin()+1,b.score.begin()+M);
        return std::log1p(double(b.score[0])/high)*scale;
    }
    int mode=0,budget_ms=750,shortlist=8,paths=44,depth_cap=10;
    uint32_t algorithm_seed=197512143;
    long long visited=0,horizon_sum=0,finalists=0,shortfall=0,own_changes=0;
    int ledger(const std::vector<std::pair<double,int>>& ranks,const std::array<Prob,8>& forecast_probs,
              int t,std::chrono::steady_clock::time_point deadline){
        int limit=std::min<int>(shortlist,ranks.size());
        if(limit==0)return s.piece[0];
        int horizon=mode==1?1:std::min(T-t,depth_cap);
        horizon_sum+=horizon;
        Compact init=compact(s);
        const int leading=*std::max_element(init.score.begin()+1,init.score.begin()+M);
        const double scale=leading+init.score[0];
        RNG rng{algorithm_seed+78619211u*t};
        std::array<double,24> sum{},val{};
        std::array<int,24> used{},active{};
        for(int j=0;j<limit;++j)active[j]=j;
        int best=0,num=limit;
        const int work=mode==1?paths*depth_cap:paths;
        auto finish=[&](){
            best=active[0];
            for(int j=1;j<num;++j)if(val[active[j]]>val[best])best=active[j];
        };
        auto legal_now=[&](){
            Mask m=legal(init,0);
            return (m&bit(ranks[best].second))!=0;
        };
        for(int sample=0;sample<work;++sample){
            if(std::chrono::steady_clock::now()>=deadline){++shortfall;break;}
            const auto c=scenario(rng,horizon);
            std::array<int,8> first{};
            for(int p=1;p<M;++p)
                first[p]=opponent(init,p,c.type[p],c.frame[0].r1[p],c.frame[0].r2[p]).move;
            for(int i=0;i<num;++i){
                const int j=active[i];
                Compact b=init;
                auto actions=first;actions[0]=ranks[j].second;
                evolve(b,actions);++visited;
                double integral=0;
                for(int d=1;d<horizon;++d){
                    std::array<Greedy,8> foe{};
                    for(int p=1;p<M;++p){
                        foe[p]=opponent(b,p,c.type[p],c.frame[d].r1[p],c.frame[d].r2[p]);
                        actions[p]=foe[p].move;
                    }
                    actions[0]=own(b,foe,t+d,mode>=6?2:mode>=3);
                    evolve(b,actions);++visited;
                    if(d==horizon/2)integral=compact_value(b,scale);
                }
                double tail=compact_value(b,scale);
                // First improvement snapshots stabilize the ranking at early, noisy turns.
                sum[j]+=horizon>2?.82*tail+.18*integral:tail;
                ++used[j];
                double blending=mode==4?.18:mode>=5?.65:.42;
                val[j]=sum[j]/used[j]+ranks[j].first*blending;
            }
            finish();
            if(sample+1==work/2&&num>4){
                std::stable_sort(active.begin(),active.begin()+num,[&](int a,int b){return val[a]>val[b];});
                num=4;
            }
            if(sample+1==work*3/4&&num>2){
                std::stable_sort(active.begin(),active.begin()+num,[&](int a,int b){return val[a]>val[b];});
                num=2;
            }
        }
        finalists+=num;
        if(best!=0)++own_changes;
        assert(legal_now());
        return ranks[best].second;
    }
