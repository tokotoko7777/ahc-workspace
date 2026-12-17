
namespace q20speed_lab {
const char* label(Phase p) {
    switch(p) {
        case Phase::Construction:return "construction";
        case Phase::Connectivity:return "connectivity";
        case Phase::Pipeline:return "pipeline";
    }
    return "invalid";
}
std::int64_t cpu_ns(){
    timespec t{};
    need(clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t)==0,"thread_clock");
    return std::int64_t(t.tv_sec)*1000000000+t.tv_nsec;
}
struct Times { std::int64_t wall=-1,thread=-1; };
template<class F>
[[gnu::noipa]] Times measure(bool enabled,const void* writes,F&& work) {
    if(!enabled){work();return{};}
    pinned();
    optimizer_barrier(writes);
    const auto c0=cpu_ns();
    const auto w0=Clock::now();
    optimizer_barrier(writes);
    work();
    optimizer_barrier(writes);
    const auto w1=Clock::now();
    const auto c1=cpu_ns();
    pinned();
    return{std::chrono::duration_cast<std::chrono::nanoseconds>(w1-w0).count(),c1-c0};
}

struct Repeat { Times t;U checksum; };
template<class State>
[[gnu::noipa]] void construct_all(std::vector<std::optional<State>>& out,const Tape& tape) {
    for(auto& slot:out) slot.emplace(tape);
}
template<class State>
[[gnu::noipa]] void connect_all(std::vector<Plan>& plans,std::vector<std::optional<State>>& objects,
                               const Tape& tape) {
    for(std::size_t j=0;j<plans.size();++j)topology(*objects[j],tape,plans[j]);
}
struct Receipt { Plan plan;Report report; };
template<class State>
[[gnu::noipa]] void pipeline_all(std::vector<Receipt>& out,const Fixture& x) {
    for(auto& y:out){
        State t(x.wire);
        y.plan.ev.reserve(x.wire.ops.size());
        topology(t,x.wire,y.plan);
        y.report=prove(y.plan,x.in);
    }
}

template<class State>
Repeat once(const Fixture& x,Phase p,int repetitions,bool enabled) {
    Times t;
    Digest d;
    const unsigned ip=unsigned(p);
    if(p==Phase::Construction){
        std::vector<std::optional<State>> results(repetitions);
        t=measure(enabled,results.data(),[&](){construct_all(results,x.wire);});
        for(const auto& r:results){
            need(bool(r),"missing_initial_result");
            const U h=initial_hash(*r,x.initial);
            need(h==x.expected[ip],"exterior_initial_checksum");
            d.add(h);
        }
    }else if(p==Phase::Connectivity){
        std::vector<std::optional<State>> states(repetitions);
        construct_all(states,x.wire);  // Not inside the connectivity clock.
        std::vector<Plan> plans(repetitions);
        for(auto& s:plans)s.ev.reserve(x.wire.ops.size());
        t=measure(enabled,plans.data(),[&](){connect_all(plans,states,x.wire);});
        for(const auto& p:plans){
            m::agree_plan(p,x.plan);
            const U h=plan_hash(p);
            need(h==x.expected[ip],"exterior_plan_checksum");
            d.add(h);
        }
    }else{
        std::vector<Receipt> results(repetitions);
        t=measure(enabled,results.data(),[&](){pipeline_all<State>(results,x);});
        for(const auto& s:results){
            m::agree_plan(s.plan,x.plan);
            compare_proof(s.report,x.report);
            const U h=proof_hash(s.plan,s.report);
            need(h==x.expected[ip],"exterior_complete_checksum");
            d.add(h);
        }
    }
    if(enabled)need(t.wall>=0&&t.thread>=0,"clock_order");
    return{t,d.h};
}

struct Row {
    bool ok=false;
    std::string_view why="unset";
    Repeat pass={{-1,-1},0};
};
Row try_arm(const Fixture& x,Phase p,Arm a,int reps,bool enabled) {
    try {
        const auto r=a==Arm::A?once<AState>(x,p,reps,enabled):once<BState>(x,p,reps,enabled);
        return{true,"ok",r};
    }catch(const q::Refuse& e){return{false,e.why};}
    catch(const physics::Unavailable&){return{false,"renderer_unavailable"};}
    catch(const std::bad_alloc&){return{false,"allocation"};}
    catch(const std::exception&){return{false,"unexpected_exception"};}
}
char arm_name(Arm a){return a==Arm::A?'A':'B';}
void write_result(std::string_view prefix,const Fixture& x,Phase p,Arm a,int block,int order,int reps,
                  const Row& z) {
    std::cout<<prefix<<' '<<x.id<<' '<<label(p)<<' '<<arm_name(a)
             <<" block="<<block<<" order="<<order<<" R="<<reps<<" ok="<<z.ok<<" reason="<<z.why
             <<" wall_ns="<<z.pass.t.wall<<" thread_ns="<<z.pass.t.thread
             <<" checksum="<<z.pass.checksum<<'\n';
    std::cout.flush();  // The clock already ended; retain completed records on abort.
}
int budget(const Fixture& x,Phase p) {
    if(p==Phase::Construction)return 128;
    if(x.id=="saved6")return p==Phase::Connectivity?16:8;
    return 2;
}
void show_fixture(const Fixture& x) {
    std::cout<<"FIX "<<x.id<<" K="<<x.in.k<<" H="<<x.in.h<<" T="<<x.in.t<<" O="<<x.plan.O
             <<" V="<<x.report.ideal.V<<" W="<<x.wire.W<<" events="<<x.plan.ev.size()
             <<" raw_fnv="<<bytedigest(x.bytes)
             <<" initial_checksum="<<x.expected[0]<<" event_checksum="<<x.expected[1]
             <<" pipeline_checksum="<<x.expected[2]<<'\n';
}
bool sequence(const Fixture& x,Phase p) {
    constexpr std::array<Arm,4> ABBA{Arm::A,Arm::B,Arm::B,Arm::A};
    constexpr std::array<Arm,4> BAAB{Arm::B,Arm::A,Arm::A,Arm::B};
    bool warm_ok=true;
    U warm_reference=0;
    for(int j=0;j<2;++j){
        const auto a=j?Arm::B:Arm::A;
        const auto r=try_arm(x,p,a,1,false);
        write_result("WARM",x,p,a,-1,j,1,r);
        if(!j)warm_reference=r.pass.checksum;
        else if(r.pass.checksum!=warm_reference)warm_ok=false;
        warm_ok&=r.ok;
    }
    if(!warm_ok)return false;  // Both warm arms retained; no timed sample.
    const int reps=budget(x,p);
    for(int b=0;b<Blocks;++b) {
        bool block_valid=true;
        U prev=0;
        for(int j=0;j<4;++j) {
            const auto a=(b%2?BAAB:ABBA)[j];
            const auto z=try_arm(x,p,a,reps,true);
            write_result("ROW",x,p,a,b,j,reps,z);
            if(!j)prev=z.pass.checksum;
            else if(z.pass.checksum!=prev)block_valid=false;
            block_valid&=z.ok;
        }
        // On failure retain the entire already scheduled ABBA/BAAB block.
        if(!block_valid)return false;
    }
    return true;
}

void put(const std::filesystem::path& p,std::string_view s) {
    need(!std::filesystem::exists(p),"artifact_no_overwrite");
    std::ofstream f(p,std::ios::binary);
    need(bool(f),"artifact_open");
    f<<s;f.close();need(bool(f),"artifact_close");
}
std::string input_text(const Input& x) {
    std::ostringstream s;
    s<<20<<' '<<x.k<<' '<<x.h<<' '<<x.t<<' '<<x.d<<'\n';
    for(const auto* points:{&x.paints,&x.targets})
        for(const auto& a:*points)
            for(int j=0;j<3;++j){
                const int p=a.c[j];
                s<<p/100000<<'.'<<std::setw(5)<<std::setfill('0')<<p%100000<<(j==2?'\n':' ');
            }
    return s.str();
}
Input open_input(const std::filesystem::path& p) {
    std::ifstream f(p);need(bool(f),"input_file");return q::input(f);
}
int prepare(const char* mixed,const std::filesystem::path& out) {
    pinned();
    const auto saved=Fixture("saved6",m::case_mixed6(),q::bytes(mixed));
    need(saved.plan.O==74&&saved.report.both.score.lo==241&&saved.report.both.score.hi==241,"saved6_identity");
    put(out/"saved6.in",input_text(saved.in));
    put(out/"saved6.out",saved.bytes);
    auto generated=artificial();
    put(out/"shape1000.in",input_text(generated.in));
    std::ostringstream tape;
    for(const auto& r:generated.tape){
        tape<<r.n;
        for(int j=0;j<r.n;++j)tape<<' '<<r.k[j]<<' '<<r.w[j];
        tape<<'\n';
    }
    put(out/"shape1000.recipe",tape.str());
    physics::Budget draw;
    const auto fresh=physics::render(generated.tape,generated.in.k,generated.in.t,physics::MaxLanes,draw);
    put(out/"shape1000.out",fresh.bytes); // Keep bytes if subsequent scope or proof fails.
    need(fresh.H==1000&&fresh.m.mixed==168&&fresh.m.pad==0,"artificial_H_sandwich");
    const auto extra=Fixture("shape1000",std::move(generated.in),fresh.bytes);
    const q::I want=149667+120LL*(fresh.V-fresh.H);
    need(extra.report.ideal.score.lo==want&&extra.report.ideal.score.hi==want&&
         extra.report.both.score.lo==want&&extra.report.both.score.hi==want,"artificial_round_safe");
    show_fixture(saved);show_fixture(extra);
    std::cout<<"PREPARED no_clock=1 official=0\n";
    return 0;
}
int timed(const std::filesystem::path& dir) {
    pinned();
    const auto load=[&](std::string_view id) {
        const std::string tag(id);
        const auto b=(dir/(tag+".out")).string();
        return Fixture(id,open_input(dir/(tag+".in")),q::bytes(b.c_str()));
    };
    const Fixture saved=load("saved6"),extra=load("shape1000");
    need(saved.in.h==6&&saved.plan.O==74&&extra.in.h==1000&&extra.in.k==7&&extra.in.t==16000,
         "fixed_fixture_identity");
    show_fixture(saved);show_fixture(extra);
    std::cout.flush();
    int groups=0;
    for(const auto* x:{&saved,&extra})for(auto p:{Phase::Construction,Phase::Connectivity,Phase::Pipeline}){
        if(!sequence(*x,p)){
            std::cout<<"FAILED "<<x->id<<' '<<label(p)<<" completed_groups="<<groups<<'\n';
            return 3;
        }
        ++groups;
    }
    std::cout<<"FINISHED groups=6 rows=96 warm=12 artificial_only=1 official=0\n";
    return 0;
}
} // namespace q20speed_lab

int main(int argc,char** argv) try {
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    q20mass_lab::platform();
    if(argc==4&&std::string_view(argv[1])=="prepare")return q20speed_lab::prepare(argv[2],argv[3]);
    if(argc==3&&std::string_view(argv[1])=="fixed-timing")return q20speed_lab::timed(argv[2]);
    q20mass_lab::need(false,"usage_prepare_or_fixed_timing");
    return 2;
} catch(const q20mass_lab::Refuse& e) {
    std::cerr<<"BENCH_FAILURE "<<e.why<<'\n';return 2;
} catch(const q20pool::Unavailable& e) {
    std::cerr<<"BENCH_FAILURE "<<e.reason<<'\n';return 2;
} catch(const std::exception& e) {
    std::cerr<<"BENCH_FAILURE "<<e.what()<<'\n';return 2;
}
