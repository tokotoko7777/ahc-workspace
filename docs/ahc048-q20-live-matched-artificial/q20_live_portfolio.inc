// Opt-in same-clock Q20 branch, separate from the protected 105 source.
namespace q20live {
using namespace q20pool;
using q20fourfixed::Foot;
using q20fourfixed::Roots;
using q20fourfixed::check_exact;
using q20fourfixed::fnv_board;
using q20fourfixed::full_cost;
using q20fourfixed::full_foot;
using q20fourfixed::roots_of;
using q20fourfixed::pending_high;
constexpr bool eligible(int n,int k,int h,int t){return n==20&&h==1000&&15<=k&&k<=20&&t>=24000;}
constexpr int OldEnd=1870,QSlice=480,QEnd=2350,Whole=2400;
static_assert(OldEnd+QSlice==QEnd&&QEnd+50==Whole);
static_assert(!eligible(20,14,1000,24000)&&eligible(20,15,1000,24000)&&
              eligible(20,20,1000,24000)&&!eligible(20,20,1000,23999)&&!eligible(20,21,1000,24000)&&
              !eligible(19,15,1000,24000)&&!eligible(20,15,999,24000));
constexpr bool strict(int arm,bool complete,I64 new_hi,I64 old_lo) {
    return arm==2&&complete&&new_hi<old_lo;
}
static_assert(!strict(1,true,1,2)&&!strict(2,false,1,2)&&!strict(2,true,2,2)&&strict(2,true,1,2));
inline I64 micros(QClock::time_point a,QClock::time_point b){
    return std::chrono::duration_cast<std::chrono::microseconds>(b-a).count();
}
struct OldTiming {
    I64 input=-1,dose=-1,initial=-1,palette=-1,refit=-1,terminal=-1,tail=-1,buffer=-1;
};
struct Decision {
    std::string reason="not-started";
    std::optional<Finished> result;
    q20cert::Proof before,after;
    I64 best_math=-1,q3_math=-1;
    int nearest3=0,nearest4=0,positive=0,proposed=0,prefix=0,rounds=0,cap_reject=0;
    int max_O=0,peak=0,pending=0,old_ready=0;
    Budget::CapEvidence last_cap;
    FourCounts scan;
    U64 nodes3=0,work_mix=0,work_draw=0,polys=0,old_hash=0,new_hash=0;
    bool full=false,promotion=false,selected=false;
};
inline Finished exact_finish(const std::vector<Recipe>& tape,int K,int T,
                             TimeGate& watch,const Foot& f,Budget& b){
    watch.enter(QPhase::Render);
    b.gate=&watch;
    auto z=render(tape,K,T,MaxLanes,b,0);
    check_exact(f,z,T);
    watch.poll();
    return z;
}

Decision compute(int arm,const std::vector<V>& p,const std::vector<V>& y,int T,int D,
                 const std::string& old,I64 expected,int warm,TimeGate& watch){
    Decision a; a.old_hash=fnv_board(old);a.old_ready=warm;
    const int K=int(p.size()),H=int(y.size());
    Budget work;work.gate=&watch;
    Counts c3,c4;
    const auto capture_draw=[&](const std::vector<Recipe>& x,const Foot& f,Budget& b){
        try{
            auto z=exact_finish(x,K,T,watch,f,b);a.work_draw+=b.ticks[Draw];return z;
        }catch(...){a.work_draw+=b.ticks[Draw];throw;}
    };
    try{
        if(warm<18){a.reason="old-warm-incomplete";return a;}
        watch.enter(QPhase::Setup);
        const Search three(p,Q,work,c3);
        std::vector<Recipe> tape;
        tape.reserve(y.size());
        std::vector<I64> d3(y.size());
        std::vector<Roots> sqrt3(y.size());
        std::array<int,20> caps={};caps.fill(Q);
        Roots cost0;
        watch.enter(QPhase::Three);
        for(int j=0;j<H;++j){
            if((j&7)==0)watch.poll();
            const auto z=three.one(y[j],caps,work,c3);
            tape.push_back(z.rec);d3[j]=z.d;sqrt3[j]=roots_of(z.d);
            cost0.low+=sqrt3[j].low;cost0.hi+=sqrt3[j].hi;
            ++a.nearest3;
        }
        a.nodes3=c3.candidates;
        watch.enter(QPhase::Accounts);
        const auto b0=full_foot(tape,K,&watch);
        Budget buf;
        std::optional<Finished> base_q20;
        try{base_q20=capture_draw(tape,b0,buf);}
        catch(const Unavailable&){a.last_cap=buf.cap;throw;}
        a.max_O=base_q20->O;
        const auto c0=full_cost(cost0,H,b0.V,D);
        need(c0.first==c0.second,"q20 base rounding ambiguous");
        a.q3_math=a.best_math=c0.first;
        std::optional<Finished> best;
        best=std::move(base_q20);

        // All positive old-error cups: same order/catalogue/tie as frozen wide.
        std::vector<int> order(H);
        std::iota(order.begin(),order.end(),0);
        std::sort(order.begin(),order.end(),[&](int i,int j){return std::pair{-d3[i],i}<std::pair{-d3[j],j};});
        while(!order.empty()&&d3[order.back()]==0)order.pop_back();
        a.positive=int(order.size());
        std::vector<Pick> after;after.reserve(order.size());
        watch.enter(QPhase::Four);
        for(int i:order){
            watch.poll();
            const auto cat=local4(p,y[i],tape[i]);
            const auto z=nearest4(p,y[i],{d3[i],tape[i]},cat,work,c4,a.scan);
            need(z.d<=d3[i]&&(z.d==d3[i]||z.rec.n==4),"exact four association");
            after.push_back(z);
            ++a.nearest4;a.proposed+=(z.d<d3[i]);
        }
        std::vector<int> ladder;
        for(int j=1;j<int(order.size());j*=2)ladder.push_back(j);
        if(!order.empty())ladder.push_back(int(order.size()));
        int prev=0,change_n=0,last_change=0;
        for(int j:ladder){
            watch.enter(QPhase::Accounts);
            while(prev<j){
                const int r=order[prev];
                const auto& z=after[prev++];
                if(z.d==d3[r])continue;
                tape[r]=z.rec;const auto q0=roots_of(z.d);
                cost0.low+=q0.low-sqrt3[r].low;cost0.hi+=q0.hi-sqrt3[r].hi;
                ++change_n;
            }
            ++a.rounds;
            if(last_change==change_n)continue;
            last_change=change_n;
            const auto f=full_foot(tape,K,&watch);
            const auto c=full_cost(cost0,H,f.V,D);
            if(f.low>T||c.first!=c.second||c.first>=a.q3_math)continue;
            Budget steps;
            try{
                auto out=capture_draw(tape,f,steps);
                a.max_O=std::max(a.max_O,out.O);
                if(c.first<a.best_math){
                    a.best_math=c.first;a.prefix=j;
                    best.emplace(std::move(out));
                }
            }catch(const Unavailable& e){
                need(e.reason=="operation_cap"&&steps.cap.ops==T&&f.high>T,"inconsistent live cap");
                ++a.cap_reject;a.last_cap=steps.cap;
            }
        }

        // Ready means whole fixed algorithm finished. Candidate selection
        // optionally needs two independent, clocked score-enclosure proofs.
        need(a.nearest4==a.positive&&a.rounds==int(ladder.size()),"wide completion");
        a.full=true;
        need(bool(best)&&best->H==H&&best->O<=T,"only a complete Q20 output");
        a.new_hash=fnv_board(best->bytes);a.peak=best->m.peak;a.pending=pending_high(*best);
        if(a.best_math>=expected){
            a.reason="not-strict";
        }else{
            watch.enter(QPhase::OldCert);
            a.before=q20cert::certify(old,p,y,T,D,watch);
            watch.enter(QPhase::NewCert);
            a.after=q20cert::certify(best->bytes,p,y,T,D,watch);
            need(a.after.V==best->V&&a.after.O==best->O,"score certificate physical counters");
            a.promotion=a.before.lo==a.before.hi&&a.before.lo==expected&&
                        a.after.lo==a.after.hi&&a.after.lo==a.best_math&&a.after.hi<a.before.lo;
            a.reason=a.promotion?"certified":"no-strict-certificate";
        }
        // No operation bytes are written before this final boundary.
        watch.enter(QPhase::Output);
        watch.poll();
        a.selected=strict(arm,a.full&&a.promotion,a.after.hi,a.before.lo);
        a.result=std::move(best); // Keep the same complete buffer in B and C.
    }catch(const StopClock& stop){
        a.reason=std::string("cut-")+phase_name(stop.phase);
        a.selected=false;a.result.reset();
    }catch(const Unavailable& failure){
        a.reason="q20-base-"+failure.reason;
        a.selected=false;a.result.reset();
    }catch(const std::bad_alloc&){
        a.reason="q20-allocation";a.selected=false;a.result.reset();
    }catch(const std::runtime_error& failure){
        a.reason="uncertified";a.selected=false;a.result.reset();
#ifdef AHC048_Q20_QA
        std::cerr<<"Q20QA_FAILURE "<<failure.what()<<'\n';
#else
        (void)failure;
#endif
    }
    a.nodes3=c3.candidates;a.work_mix=work.ticks[Mix];a.polys=c4.bound_value;
    return a;
}
inline const std::string& chosen(const Decision& a,const std::string& old){
    if(a.selected&&a.result)return a.result->bytes;
    return old;
}
inline std::string plain(int n,int h){
    std::ostringstream s;
    for(int i=0;i<n;++i)for(int j=0;j+1<n;++j)s<<1<<(j+2==n?'\n':' ');
    for(int i=0;i+1<n;++i)for(int j=0;j<n;++j)s<<1<<(j+1==n?'\n':' ');
    for(int j=0;j<h;++j)s<<"1 0 0 0\n2 0 0\n";
    return s.str();
}
inline void write_fraction(std::ostream& out,const dose48::Plate& p){
    for(const auto& row:p.horiz)for(int j=0;j<int(row.size());++j)
        out<<row[j]<<(j+1==int(row.size())?'\n':' ');
    for(const auto& row:p.vert)for(int j=0;j<int(row.size());++j)
        out<<row[j]<<(j+1==int(row.size())?'\n':' ');
    for(auto [op,r,c,k,d]:p.ops){
        out<<op<<' '<<r<<' '<<c;
        if(op==1)out<<' '<<k;
        if(op==4)out<<' '<<k<<' '<<d;
        out<<'\n';
    }
}
inline V int_color(const std::array<double,3>& x){
    return {std::llround(x[0]*100000.),std::llround(x[1]*100000.),std::llround(x[2]*100000.)};
}
template<class S>
void publish(int arm,const S& s,const std::string& old,I64 score,int warm,const char* family,
             QClock::time_point origin,OldTiming stamps){
    const auto begin=QClock::now();
    const auto cut=std::min(origin+std::chrono::milliseconds(QEnd),begin+std::chrono::milliseconds(QSlice));
    TimeGate g{cut,true,QPhase::Setup,std::nullopt,0,0,0};
    Decision a;
    if(begin+std::chrono::milliseconds(5)<cut){
        try{
            std::vector<V> p,y;p.reserve(s.k);y.reserve(s.h);
            for(const auto& x:s.tube)p.push_back(int_color(x));
            for(const auto& x:s.target)y.push_back(int_color(x));
            a=compute(arm,p,y,s.t,s.d,old,score,warm,g);
        }catch(const std::bad_alloc&){a.reason="input-allocation";}
    }else a.reason="no-clock-slot";
    const auto verified=QClock::now();
    if(verified>=cut){
        if(a.selected)a.reason="cut-final-check";
        a.selected=false;a.result.reset();
    }
    std::cout<<chosen(a,old);
    const auto written=QClock::now();
    const auto& l=a.last_cap;
    std::cerr<<"Q20LIVE arm="<<arm<<" state="<<a.reason<<" q_phase="<<phase_name(g.phase)
             <<" full="<<a.full<<" promotion="<<a.promotion<<" chosen="<<a.selected
             <<" old_path="<<family<<" old_at="<<score<<" old_hash="<<fnv_board(old)
             <<" old_proof_lo="<<a.before.lo<<" old_proof_hi="<<a.before.hi
             <<" new_hash="<<a.new_hash<<" new_lo="<<a.after.lo<<" new_hi="<<a.after.hi
             <<" q3_cost="<<a.q3_math<<" qbest="<<a.best_math
             <<" old_warm="<<warm<<" q3="<<a.nearest3<<" q4="<<a.nearest4<<" positive="<<a.positive
             <<" proposals="<<a.proposed<<" prefix="<<a.prefix<<" attempts="<<a.rounds
             <<" max_O="<<a.max_O<<" peak="<<a.peak<<" pending="<<a.pending<<" T="<<s.t
             <<" cap_reject="<<a.cap_reject<<" cut_op="<<l.opcode<<" cut_wall="<<l.wall
             <<" cut_O="<<l.ops<<" cut_left="<<l.left<<" cut_split="<<l.split
             <<" cut_release="<<l.release<<" cut_reset="<<l.reset
             <<" quads="<<a.scan.quads<<" lines="<<a.scan.lines<<" points="<<a.scan.points
             <<" trio_points="<<a.nodes3<<" mix="<<a.work_mix<<" draw="<<a.work_draw
             <<" poly="<<a.polys<<" polls="<<g.polls
             <<" input_us="<<stamps.input<<" dose_us="<<stamps.dose<<" initial_us="<<stamps.initial
             <<" palette_us="<<stamps.palette<<" refit_us="<<stamps.refit<<" terminal_us="<<stamps.terminal
             <<" tail_us="<<stamps.tail<<" old_buffer_us="<<stamps.buffer
             <<" q_start_us="<<micros(origin,begin)<<" q_cut_us="<<micros(origin,cut)
             <<" q_done_us="<<micros(origin,verified)<<" stdout_us="<<micros(origin,written)<<'\n';
}

#ifdef AHC048_Q20_QA
int unit(){
    const std::vector<V> p={{0,0,0},{20000,0,0},{0,20000,0},{0,0,20000}};
    const std::vector<V> y={{5000,5000,5000}};
    const Recipe legacy={3,{1,2,3,-1},{6,7,7,-1}};
    const Recipe four={4,{0,1,2,3},{5,5,5,5}};
    Budget a0,a1;
    const auto old=render(std::vector<Recipe>{legacy},4,24000,27,a0);
    const auto fresh=render(std::vector<Recipe>{four},4,24000,27,a1);
    need(old.O<fresh.O&&fresh.H==1,"artificial genuine upper resource pressure");
    const auto gate=[](std::optional<QPhase> f=std::nullopt,int n=0){
        return TimeGate{QClock::time_point::max(),false,QPhase::Setup,f,n,0,0};
    };
    for(QPhase cut:{QPhase::Setup,QPhase::Three,QPhase::Four,QPhase::Render,QPhase::Output}){
        auto b=gate(cut,2);
        auto x=compute(2,p,y,24000,10,old.bytes,321,18,b);
        need(x.reason==std::string("cut-")+phase_name(cut)&&!x.selected&&chosen(x,old.bytes)==old.bytes,
             "synthetic cutoff did not keep old complete bytes");
        std::cout<<"CUT "<<phase_name(cut)<<" old_bytes="<<old.bytes.size()<<" polls="<<b.polls<<'\n';
    }
    TimeGate expired{QClock::time_point::min(),true,QPhase::Setup,std::nullopt,0,0,0};
    auto x0=compute(2,p,y,24000,10,old.bytes,321,18,expired);
    need(x0.reason=="cut-setup"&&chosen(x0,old.bytes)==old.bytes,"expired absolute clock preserved old");
    auto b=gate(),c=gate(),d=gate(),e=gate(),f=gate();
    auto shadow=compute(1,p,y,24000,10,old.bytes,321,18,b);
    auto take=compute(2,p,y,24000,10,old.bytes,321,18,c);
    auto tie=compute(2,p,y,24000,300,old.bytes,901,18,d);
    auto limit=compute(2,p,y,fresh.O,10,old.bytes,321,18,e);
    auto too_much=compute(2,p,y,fresh.O-1,10,old.bytes,321,18,f);
    need(!shadow.selected&&shadow.promotion&&take.selected&&shadow.new_hash==take.new_hash&&
         chosen(shadow,old.bytes)==old.bytes&&chosen(take,old.bytes)==fresh.bytes,
         "clock shadow or mathematical strict adoption");
    need(!tie.selected&&chosen(tie,old.bytes)==old.bytes&&limit.selected&&limit.result->O==fresh.O&&
         !too_much.selected&&chosen(too_much,old.bytes)==old.bytes,"tie or actual O safety");
    Budget pad;
    const auto exact=render(std::vector<Recipe>{four},4,24000,27,pad,24000-fresh.O);
    need(exact.O==24000,"synthetic neutral padding boundary only");
    bool capped=false;
    try{
        Budget stop;
        (void)render(std::vector<Recipe>{four},4,24000,27,stop,24001-fresh.O);
    }catch(const Unavailable& ex){capped=ex.reason=="operation_cap";}
    need(capped,"T+1 must not form a completed output");
    auto extra=gate();
    extra.enter(QPhase::OldCert);
    const auto half=q20cert::certify(plain(20,1),std::vector<V>{{0,0,0}},std::vector<V>{{5,0,0}},2,10,extra);
    need(half.lo==1&&half.hi==2,"exact half round must not be certified as singleton");
    std::cout<<"SYNTHETIC_ONLY old="<<old.O<<" four="<<fresh.O<<" padded="<<exact.O
             <<" strict=1 shadow_kept=1 tie_kept=1 cap_kept=1 ambiguous_kept=1\n";
    return 0;
}
#endif
} // namespace q20live
