// AHC058 research: actual-turn schedule, independent lanes with shared wallet.
#ifndef AHC058_STUDY_MODE
#define AHC058_STUDY_MODE 0
#endif
#ifndef AHC058_STUDY_MS
#define AHC058_STUDY_MS 1620
#endif
#ifndef AHC058_COMMON_STEPS
#define AHC058_COMMON_STEPS 15000
#endif
#ifndef AHC058_V1_PREFIX
#define AHC058_V1_PREFIX 0
#endif
#ifndef AHC058_STUDY_SEED
#define AHC058_STUDY_SEED 58120736ULL
#endif
static constexpr int turns58=500, lanes58=10;
using Tape58 = array<int,turns58>;
using Num58 = i128;
using Clock58 = chrono::steady_clock;
struct Ledger58 {
    array<array<array<long long,4>,lanes58>,turns58> inventory{};
    array<array<array<int,4>,lanes58>,turns58> power{};
    array<array<Num58,lanes58>,turns58> gross{};
    array<Num58,lanes58> by_lane{};
    array<Num58,turns58> payment{};
    array<Num58,turns58+1> balance{};
    array<array<int,4>,lanes58> end_power{};
};
// Full official-order replay also constructs the fixed external cash tape.
static Num58 ledger58(const ProductionProblem& game,
                      ProductionProblem::State state, const Tape58& tape,
                      Ledger58* log=nullptr) {
    for(int t=0;t<turns58;++t) {
        const int a=tape[t];
        Num58 paid=0;
        if(a>=0) {
            paid=game.upgrade_cost(state,a);
            if(paid>state.apples)return -1;
        }
        if(log)log->balance[t]=state.apples;
        game.advance(state,a);
        if(log) {
            log->payment[t]=paid;
            for(int j=0;j<lanes58;++j) {
                for(int i=0;i<4;++i)log->power[t][j][i]=state.power[i][j];
                // During turn t, B_l remains unchanged until level l+1 acts.
                // For reconstruction subtract the update in top-down order.
                auto& b=log->inventory[t][j];
                b[3]=1;
                for(int i=2;i>=0;--i)
                    b[i]=static_cast<long long>(state.count[i][j])-b[i+1]*state.power[i+1][j];
                auto value=Num58(b[0])*state.power[0][j]*game.production[j];
                log->gross[t][j]=value;
                log->by_lane[j]+=value;
                if(t==turns58-1)log->end_power[j]=log->power[t][j];
            }
        }
    }
    if(log)log->balance[turns58]=state.apples;
    return state.apples;
}
// With all other tiers fixed, the gross lifetime contribution of one +1
// at (t,l,j) is the sum of B_l times next-turn lower-tier shadow value.
using Influence58=array<array<array<Num58,4>,lanes58>,turns58>;
static void price58(const ProductionProblem& game,const Ledger58& log,Influence58& out) {
    array<array<Num58,4>,lanes58> next{},sum{};
    for(int t=turns58-1;t>=0;--t)for(int j=0;j<lanes58;++j) {
        const auto& b=log.inventory[t][j];const auto& p=log.power[t][j];
        const Num58 a=game.production[j];
        sum[j][0]+=a*b[0];
        for(int l=1;l<4;++l)sum[j][l]+=Num58(b[l])*next[j][l-1];
        out[t][j]=sum[j];
        for(int l=3;l>=1;--l)next[j][l]+=next[j][l-1]*p[l];
        next[j][0]+=a*p[0];
    }
}
// Removal set is certified pointwise: gross loss has nonnegative monomials,
// so union loss is at most sum of old marginal losses at every horizon.
// Ignoring any savings from later retained actions makes this conservative.
static int clean58(Tape58& tape,int start,const Ledger58& log,const Influence58& price) {
    int removed=0;
    for(int t=start;t<turns58;++t) {
        const int a=tape[t];
        if(a>=0&&price[t][a%10][a/10]<=log.payment[t]){
            tape[t]=-1;++removed;
        }
    }
    return removed;
}
struct OneLane58 {
    struct S {
        Num58 money;
        long long b0,b1,b2;
        array<int,4> p;
    };
    int lane,begin;
    long long a;
    array<long long,4> base{};
    array<Num58,turns58> net{};
    array<Num58,turns58> fixed_due{};
    array<S,turns58+1> prefix{};
    vector<int> free_time;
    OneLane58(const ProductionProblem& game,const Ledger58& log,const Tape58& tape,int j,int first)
        :lane(j),begin(first),a(game.production[j]) {
        for(int l=0;l<4;++l)base[l]=game.cost[l][j];
        for(int t=first;t<turns58;++t) {
            const int action=tape[t];
            if(action>=0 && action%10!=j)fixed_due[t]=log.payment[t];
            else free_time.push_back(t);
            for(int k=0;k<lanes58;++k)if(k!=j)net[t]+=log.gross[t][k];
            net[t]-=fixed_due[t];
        }
        auto p=first?log.power[first-1][j]:array<int,4>{};
        auto b=log.inventory[first][j];
        prefix[first]={log.balance[first],b[0],b[1],b[2],p};
        if(evaluate<true>(tape,first)!=log.balance.back())abort();
    }
    // Invalid fixed-time proposals return -1; not a paid-in-this-turn check.
    template<bool Save=false> Num58 evaluate(const Tape58& tape,int start) {
        S s=prefix[start];
        for(int t=start;t<turns58;++t) {
            const int action=tape[t];
            if(fixed_due[t]>0){
                if(s.money<fixed_due[t])return -1;
            } else if(action>=0) {
                const int l=action/10;
                const long long payment=base[l]*(++s.p[l]);
                if(s.money<payment)return -1;
                s.money-=payment;
            }
            s.money+=net[t]+Num58(s.b0)*s.p[0]*a;
            s.b0+=s.b1*s.p[1];
            s.b1+=s.b2*s.p[2];
            s.b2+=s.p[3];
            if constexpr(Save)prefix[t+1]=s;
        }
        return s.money;
    }
};
struct TimedSearch58 {
    uint64_t trials=0,changed=0,legal=0,accepted=0,macro=0,macro_legal=0,macro_accepted=0,macro_new=0;
    int removed=0,start=0,focus=-1,slots=0, off_pre=0, off_final=0;
    Num58 warm=0,clean=0,transferred=0;
    int transfers=0, transfer_tests=0;
};
static int dominant58(const Ledger58& log) {
    return int(max_element(log.by_lane.begin(),log.by_lane.end())-log.by_lane.begin());
}
struct TimedProposal58 {int first=turns58; bool coupled=false;};
static TimedProposal58 propose58(const OneLane58& engine,const Tape58& state,Tape58& trial,
                                 mt19937_64& rng,bool coupled) {
    const auto& times=engine.free_time;const int n=times.size();
    auto rnd=[&](int max){return int(rng()%static_cast<uint64_t>(max));};
    const int ia=rnd(n), turn=times[ia],j=engine.lane;
    TimedProposal58 p;
    trial=state;
    if (!coupled) {
        if(rnd(100)<65){
            const int k=rnd(5)-1;
            trial[turn]=k<0?-1:10*k+j;
            p.first=turn;
        } else {
            const int ib=(rng()&3)>0?clamp(ia+rnd(27)-13,0,n-1):rnd(n);
            // Exchange actual fixed times, preserving all other slots.
            swap(trial[turn],trial[times[ib]]);
            p.first=min(turn,times[ib]);
        }
    }else{
        p.coupled=true;
        const int end=min(n,ia+6+rnd(64));
        const int l=rnd(5)-1;
        // Adjacent tiers usually compete; include arbitrary pairs and wait.
        int m=(l>=0&&(rng()&1))?clamp(l+((rng()&1)?1:-1),-1,3):rnd(5)-1;
        if(m==l)m=(m==3?-1:m+1);
        const int x=l<0?-1:l*10+j,y=m<0?-1:m*10+j;
        int k=0,old=0;
        array<int,72> pos{};
        for(int i=ia;i<end;++i){
            const int t=times[i];
            if(state[t]==x||state[t]==y){
                pos[k++]=t;old+=state[t]==x;
            }
        }
        if(k<3)return p;
        const int radius=max(1,k/4);
        const int count=clamp(old+rnd(2*radius+1)-radius,0,k);
        const int shape=rnd(4),phase=rnd(k);
        for(int i=0;i<k;++i){
            const bool use_x=shape==0?i<count:shape==1?i>=k-count:
                    ((i+1)*count+phase)/k != (i*count+phase)/k;
            trial[pos[i]]=use_x?x:y;
        }
        p.first=pos[0];
    }
    while(p.first<turns58&&trial[p.first]==state[p.first])++p.first;
    return p;
}
// Moving a purchase between different lanes is additive in gross.
// Final spending on one (lane,tier) depends only on the total purchase count.
// The exact price ranks all such moves; the shared wallet still needs replay.
static Num58 annex58(const ProductionProblem& game,const ProductionProblem::State& init,
       Tape58& tape,int start,int focus,unique_ptr<Ledger58>& log,
       Influence58& price,Clock58::time_point time_end,TimedSearch58& metr) {
    struct Option{Num58 gain;int t,level;};
    vector<Option> options;options.reserve(2000);
    auto value=log->balance.back();
    for(int k=0;k<80&&Clock58::now()<time_end;++k){
        price58(game,*log,price);options.clear();
        for(int t=start;t<turns58;++t){
            const int a=tape[t];if(a<0||a%10==focus)continue;
            const int j=a%10,l=a/10;
            const Num58 remove=game.cost[l][j]*log->end_power[j][l]-price[t][j][l];
            for(int b=0;b<4;++b) {
                const Num58 gain=remove+price[t][focus][b]-
                    game.cost[b][focus]*(log->end_power[focus][b]+1);
                if(gain>0)options.push_back({gain,t,b});
            }
        }
        sort(options.begin(),options.end(),[](auto x,auto y){
            if(x.gain!=y.gain)return x.gain>y.gain;
            return pair{x.t,x.level}<pair{y.t,y.level};
        });
        bool okay=false;
        const size_t n=min<size_t>(64,options.size());
        for(size_t ix=0;ix<n&&Clock58::now()<time_end;++ix) {
            const auto op=options[ix];
            const int old=tape[op.t];
            tape[op.t]=op.level*10+focus;
            ++metr.transfer_tests;
            const auto apples=ledger58(game,init,tape);
            if(apples>=0) {
                if(apples!=value+op.gain)abort();
                value=apples;okay=true;++metr.transfers;break;
            }
            tape[op.t]=old;
        }
        if(!okay)break;
        *log=Ledger58{};
        if(ledger58(game,init,tape,log.get())!=value)abort();
    }
    return value;
}
static Tape58 optimize_timed58(const ProductionProblem& game,
        const ProductionProblem::State& initial,const Tape58& warm,
        int mode, Clock58::time_point end,TimedSearch58& metrics) {
    auto log=make_unique<Ledger58>();
    auto value=ledger58(game,initial,warm,log.get());
    if(value<1)abort();
    int focus=dominant58(*log);
    int start=20;
    for(int t=0;t<turns58;++t)if(warm[t]==10+focus){start=max(start,t);break;}
    start=min(start,turns58-1);
    metrics.focus=focus;metrics.start=start;metrics.warm=value;
    metrics.off_pre=count_if(warm.begin()+start,warm.end(),
                            [&](int x){return x>=0&&x%10!=focus;});
    auto price=make_unique<Influence58>();
    price58(game,*log,*price);
    Tape58 tape=warm;
    metrics.removed=clean58(tape,start,*log,*price);
    log=make_unique<Ledger58>();
    auto after=ledger58(game,initial,tape,log.get());
    if(after<value)abort(); // Redundant guard against bookkeeping regressions.
    value=metrics.clean=after;
    if(mode>=4) {
        const auto cross_end=min(end,Clock58::now()+chrono::milliseconds(mode==7?35:125));
        value=annex58(game,initial,tape,start,focus,log,*price,cross_end,metrics);
    }
    metrics.transferred=value;
    auto best=tape;
    auto best_value=value;
    OneLane58 engine(game,*log,tape,focus,start);
    metrics.slots=engine.free_time.size();
    Tape58 trial{};
    auto began=Clock58::now();
    double progress=0;
    const double initial_temp=mode==7?48.:160.;
    double temp=initial_temp;
    double total=max(1.,chrono::duration<double,milli>(end-began).count());
    mt19937_64 rng(AHC058_STUDY_SEED);
    // Keep exact best independently of current annealing state.
    if(metrics.slots>10)while(true){
        if((metrics.trials&127)==0) {
            const auto now=Clock58::now();if(now>=end)break;
            progress=clamp(chrono::duration<double,milli>(now-began).count()/total,0.,1.);
            temp=initial_temp*exp(-5.45*progress);
        }
        ++metrics.trials;
        const bool pair=mode>=3&&((rng()&15)<6);
        if(pair)++metrics.macro;
        const auto p=propose58(engine,tape,trial,rng,pair);
        if(p.first==turns58)continue;
        ++metrics.changed;
        const auto next=engine.evaluate(trial,p.first);
        if(next<0)continue;
        ++metrics.legal;if(pair)++metrics.macro_legal;
        bool accept=next>=value;
        if(!accept) {
            const double ratio=static_cast<double>(value-next)/static_cast<double>(value);
            const double loss= -144269.50408889634*log1p(-ratio);
            const double dice=(rng()>>11)*0x1.0p-53;
            accept=loss<37*temp&&dice<exp(-loss/temp);
        }
        if(accept) {
            value=next;tape=trial;
            const auto check=engine.evaluate<true>(tape,p.first);
            if(check!=next)abort();
            ++metrics.accepted;if(pair)++metrics.macro_accepted;
            if(next>best_value){best_value=next;best=tape;if(pair)++metrics.macro_new;}
        }
    }
    if(ledger58(game,initial,best)!=best_value)abort();
    metrics.off_final=count_if(best.begin()+start,best.end(),
                            [&](int x){return x>=0&&x%10!=focus;});
    return best;
}
static int round_score58(Num58 apples) {
    return llround(100000.0*log2(static_cast<double>(apples)));
}
static string text58(Num58 apples) {
    if(!apples)return "0";
    assert(apples>0);
    string out;
    while(apples){out.push_back(char('0'+apples%10));apples/=10;}
    reverse(out.begin(),out.end());return out;
}
int main() {
    ios::sync_with_stdio(false);cin.tie(nullptr);
    const auto started=Clock58::now();
    const auto end=started+chrono::milliseconds(AHC058_STUDY_MS);
    const auto common_end=started+chrono::milliseconds(
        (AHC058_V1_PREFIX?760:1380)*AHC058_STUDY_MS/1620);
    ProductionProblem game;
    const auto init=game.read_input();
    auto state=init;
    vector<int> input;
    Tape58 old{};
    DeterministicRolloutRunner<ProductionProblem> rollout(game);
    rollout.reserve(41);
    while(state.turns>0){
        const int t=turns58-state.turns;
        const int a=rollout.choose_action(state);old[t]=a;
        if(a>=0)input.push_back(a);
        game.advance(state,a);
    }
    const Num58 baseline=state.apples;
    PurchaseSequenceProblem search(game,init);
    auto start=search.make_state(input);
    const auto warm_wall=chrono::duration<double,milli>(Clock58::now()-started).count();
    double remaining=chrono::duration<double,milli>(end-Clock58::now()).count();
    uint64_t iterations=0;
    auto purchases=start.actions;
    vector<int> continuation;
    uint64_t continued=0;
    if(remaining>8){
        TimeBasedAnnealingRunner<PurchaseSequenceProblem> sa(
           search,start,start.score,(AHC058_STUDY_MODE==0||AHC058_STUDY_MODE==7)?remaining:1e9,
           2500,5,AHC058_RANDOM_SEED,8);
        if(AHC058_STUDY_MODE==0)sa.run();
        else if(AHC058_STUDY_MODE==7) {
            const auto polish=end-chrono::milliseconds(95);
            for(int k=0;(k&7)!=0||Clock58::now()<polish;++k)if(!sa.step())break;
        } else for(int k=0;k<AHC058_COMMON_STEPS;++k){
            if((k&7)==0&&Clock58::now()>=common_end)break;
            if(!AHC058_V1_PREFIX&&(k&31)==0) {
                const double t=2500.0*exp(log(24.0/2500.0)*k/AHC058_COMMON_STEPS);
                sa.annealing().set_temperatures(t,t);
            }
            sa.step();
        }
        purchases=sa.best_state().actions;
        iterations=sa.iterations();
        if(AHC058_STUDY_MODE==5) {
            const double left=chrono::duration<double,milli>(end-Clock58::now()).count();
            if(left>2.) {
                sa.annealing().set_temperatures(24.0,5.0);
                sa.annealing().time_limit_ms=left;
                sa.annealing().reset();
                sa.restart_from_best();
                sa.run();
                continuation=sa.best_state().actions;
                continued=sa.iterations()-iterations;
            }
        }
    }
    Num58 warm_value=0;
    auto decoded=search.decode(purchases,warm_value);
    Tape58 tape=old;
    if(warm_value>=baseline)copy(decoded.begin(),decoded.end(),tape.begin());
    else {warm_value=baseline;purchases=input;}
    const auto warm=tape;
    TimedSearch58 metrics{};
    int trials=0;
    if(AHC058_STUDY_MODE==1&&Clock58::now()<end){
        trials=late_calendar(search,purchases,2,end);
        auto other=search.decode(purchases,warm_value);
        copy(other.begin(),other.end(),tape.begin());
    } else if(((AHC058_STUDY_MODE>=2&&AHC058_STUDY_MODE<=4)||AHC058_STUDY_MODE==7)&&
                  Clock58::now()+chrono::milliseconds(4)<end){
        tape=optimize_timed58(game,init,tape,AHC058_STUDY_MODE,end,metrics);
    } else if(!continuation.empty()) {
        auto other=search.decode(continuation,warm_value);
        copy(other.begin(),other.end(),tape.begin());
    }
    const auto value=ledger58(game,init,tape);
    const auto orig=ledger58(game,init,warm);
    if(value<orig)tape=warm;
    for(int a:tape){
        if(a<0)cout<<"-1\n";
        else cout<<a/10<<' '<<a%10<<'\n';
    }
#ifdef AHC058_STUDY_LOG
    uint64_t h=1469598103934665603ULL;
    for(int a:warm){h^=a+1;h*=1099511628211ULL;}
    cerr<<"warm_hash="<<h<<" score="<<round_score58(max(orig,value))<<" apples="<<text58(max(orig,value))
        <<" initial="<<round_score58(baseline)<<" warm="<<round_score58(orig)
        <<" clean="<<(metrics.clean?round_score58(metrics.clean):0)
        <<" init_ms="<<warm_wall<<" prefix="<<iterations<<" continued="<<continued<<" blocks="<<trials
        <<" trials="<<metrics.trials<<" changed="<<metrics.changed
        <<" legal="<<metrics.legal<<" accepted="<<metrics.accepted
        <<" macro="<<metrics.macro<<" macro_legal="<<metrics.macro_legal
        <<" macro_accepted="<<metrics.macro_accepted<<" macro_best="<<metrics.macro_new
        <<" focus="<<metrics.focus<<" start="<<metrics.start<<" slots="<<metrics.slots
        <<" removed="<<metrics.removed<<" transferred="<<metrics.transfers
        <<" transfer_tests="<<metrics.transfer_tests
        <<" after_transfer="<<(metrics.transferred?round_score58(metrics.transferred):0)
        <<" off_pre="<<metrics.off_pre
        <<" off_final="<<metrics.off_final
        <<" elapsed_ms="<<chrono::duration<double,milli>(Clock58::now()-started).count()<<'\n';
#endif
}
