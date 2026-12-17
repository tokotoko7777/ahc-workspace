
// Artificial-only lifecycle experiment. No production entry point or selector.
#include <sched.h>
namespace q20s480 {
using q20pool::I64; using q20pool::U64; using q20pool::V;
using q20pool::QClock; using q20pool::TimeGate; using q20pool::QPhase;
using q20pool::StopClock; using q20pool::need;
using q20matrix::Frame; using q20matrix::Sealed;
using q20fourfixed::fnv_board;
namespace mass=q20mass_lab;
namespace mask=q20mask_lab;
using namespace std::chrono_literals;

enum class Arm { L, U };
enum class Step { Convert, Generate, Seal, Old, Legacy, Topology, Integer, Parsed, Both, Compare, Fence, Count };
constexpr auto count=static_cast<unsigned>(Step::Count);
constexpr const char* labels[count]={"convert","proposer","seal","old-proof","legacy-new-proof",
    "u-topology","u-integer","u-parsed","u-both","compare","final-fence"};
enum class Fault { None, Cut, BadAlloc, Exception, Refuse, NullRaw, EmptyRaw, WrongShape, LateRaw };
struct Inject {Step step=Step::Count;Fault fault=Fault::None;};
struct ForcedCut {};
struct Stamp {I64 in=-1,out=-1;};

constexpr auto cut_at(QClock::time_point begin,I64 recorded_us) {
    const auto origin=begin-std::chrono::microseconds(recorded_us+1);
    return std::min(origin+std::chrono::milliseconds(q20live::QEnd),
                    begin+std::chrono::milliseconds(q20live::QSlice));
}
static_assert(cut_at(QClock::time_point{},1762595)-QClock::time_point{}==480ms);
static_assert(cut_at(QClock::time_point{},2000000)-QClock::time_point{}==349999us);
static_assert(cut_at(QClock::time_point{},2349999)==QClock::time_point{});
static_assert(cut_at(QClock::time_point{},2350001)<QClock::time_point{});

struct Timer {
    QClock::time_point begin;
    TimeGate gate;
    const Inject injection;
    std::array<Stamp,count> stamps{};
    std::array<U64,count> polls{};
    Step step=Step::Count;
    bool virtual_late=false,final_late=false;
    I64 wall=-1;
    Timer(QClock::time_point b,QClock::time_point stop,bool live,Inject f={},
          std::optional<QPhase> build_cut={})
      :begin(b),gate{stop,live,QPhase::Setup,build_cut,2,0,0},injection(f){}
    I64 offset(QClock::time_point t)const {
        return std::chrono::duration_cast<std::chrono::microseconds>(t-begin).count();
    }
    void mark(Step s,QPhase q) {
        if(gate.live) {
            const auto us=offset(QClock::now());
            if(step!=Step::Count)stamps[static_cast<unsigned>(step)].out=us;
            stamps[static_cast<unsigned>(s)].in=us;
        }
        step=s;
        gate.phase=q;
    }
    void inject() {
        if(step!=injection.step)return;
        switch(injection.fault){
          case Fault::Cut:throw ForcedCut{};
          case Fault::BadAlloc:throw std::bad_alloc{};
          case Fault::Exception:throw std::runtime_error("artificial_exception");
          case Fault::Refuse:throw mass::Refuse{"artificial_refuse"};
          default:return;
        }
    }
    void poll() {
        if(step!=Step::Count)++polls[static_cast<unsigned>(step)];
        if(virtual_late)throw StopClock{gate.phase};
        gate.poll();
    }
    void enter(Step s,QPhase q) {
        mark(s,q);
        inject();
        poll();
    }
    bool on_time() const {
        return !virtual_late && (!gate.live || QClock::now()<gate.stop);
    }
    void close() noexcept {
        if(gate.live) {
            const auto at=QClock::now();
            wall=offset(at);
            if(step!=Step::Count)stamps[static_cast<unsigned>(step)].out=wall;
            final_late=at>=gate.stop;
        }
        final_late=final_late||virtual_late;
    }
    bool fault(Step s,Fault f)const noexcept {
        return injection.step==s&&injection.fault==f;
    }
};

struct CandidateRaw final {
  private:
    std::string raw_;
  public:
    const int h,v,o,w;
    const I64 math;
    CandidateRaw(q20pool::Finished&& z,I64 m) noexcept
      :raw_(std::move(z.bytes)),h(z.H),v(z.V),o(z.O),w(z.O-z.H-z.V),math(m){}
    CandidateRaw(CandidateRaw&&)=default;
    CandidateRaw(const CandidateRaw&)=delete;
    const std::string& raw() const noexcept {return raw_;}
};
static_assert(std::is_nothrow_move_constructible_v<CandidateRaw>);

// The only board-emitting transport takes the sealed OLD type.
class OldStdout final {
    const Sealed& old_;
  public:
    explicit OldStdout(const Sealed& old) noexcept:old_(old){}
    OldStdout(const CandidateRaw&)=delete;
    void write(std::ostream& sink)const {
        sink.write(old_.raw.data(),static_cast<std::streamsize>(old_.raw.size()));
        if(!sink)throw std::runtime_error("old_output_transport");
    }
};
static_assert(!std::is_constructible_v<OldStdout,const CandidateRaw&>);

struct Reason {
    std::array<char,180> text{};
    Reason()=default;
    explicit Reason(const char* s) noexcept {set(s);}
    void set(const char* s) noexcept {
        std::size_t i=0;
        while(s&&s[i]&&i+1<text.size()){text[i]=s[i];++i;}
        text[i]='\0';
    }
    std::string_view get() const noexcept {return std::string_view(text.data());}
};
struct Report {
    std::optional<CandidateRaw> raw;
    q20live::Decision build;
    q20cert::Proof old,legacy;
    std::optional<mass::Ideal> ideal;
    std::optional<mass::Machine> parsed,both;
    bool raw_in_budget=false,old_returned=false,new_returned=false;
    bool old_match=false,comparison_reached=false,constant_score=false,source_model_strict=false;
    bool proof_in_budget=false;
    int cert_h=-1,cert_v=-1,cert_o=-1;
    Step stopped=Step::Count;
    QPhase producer_q_phase=QPhase::Setup;
    const char* producer_state="not_started";
    const char* old_state="not_attempted";
    const char* new_state="not_attempted";
    const char* comparison="not_attempted";
    Reason build_reason,old_reason,proof_reason,final_reason;
};
using FP=std::array<double,3>;
struct WireFP {std::vector<FP> p,y;};

WireFP read_fp(const Frame& a) {
    std::istringstream s(q20matrix::wire(a));
    int n,k,h,t,d;
    need(bool(s>>n>>k>>h>>t>>d)&&q20live::eligible(n,k,h,t)&&
         k==a.f.K&&h==q20matrix::H&&t==q20matrix::T&&d==q20matrix::D,"synthetic input scope");
    WireFP z;z.p.resize(k);z.y.resize(h);
    const auto read=[&](auto& rows){for(auto& a:rows)for(auto& x:a)need(bool(s>>x),"synthetic color");};
    read(z.p);read(z.y);
    s>>std::ws;need(s.eof(),"synthetic input trailing");
    return z;
}
WireFP toy_fp(const std::vector<V>& p,const std::vector<V>& y) {
    const auto cv=[](const auto& z){
        std::vector<FP> a;for(const auto& v:z)a.push_back({v.x/100000.,v.y/100000.,v.z/100000.});return a;
    };
    return {cv(p),cv(y)};
}
struct Colors {std::vector<V> p,y;};
Colors convert(const WireFP& f) {
    Colors z;
    z.p.reserve(f.p.size());z.y.reserve(f.y.size());
    for(const auto& v:f.p)z.p.push_back(q20live::int_color(v));
    for(const auto& v:f.y)z.y.push_back(q20live::int_color(v));
    return z;
}
mass::Input for_mask(const Colors& c,int T,int D) {
    mass::Input z;z.k=int(c.p.size());z.h=int(c.y.size());z.t=T;z.d=D;
    const auto cp=[](const auto& from,auto& to) {
        to.reserve(from.size());
        for(const auto& v:from){
            mass::need(0<=v.x&&v.x<=100000&&0<=v.y&&v.y<=100000&&0<=v.z&&v.z<=100000,"shadow_cmy_range");
            to.push_back({{int(v.x),int(v.y),int(v.z)}});
        }
    };
    cp(c.p,z.paints);cp(c.y,z.targets);
    return z;
}
void set_mask_proof(Report& r,Timer& watch,const Colors& c,int T,int D) {
    need(bool(r.raw),"mask requires immutable raw");
    watch.enter(Step::Topology,QPhase::NewCert);
    mass::platform();
    const auto in=for_mask(c,T,D);
    auto counted_poll=[&](){watch.poll();};
    const auto plan=mask::plan_mask(r.raw->raw(),in,counted_poll);
    need(plan.O==r.raw->o,"u_O_count");
    watch.enter(Step::Integer,QPhase::NewCert);
    r.ideal=mass::integer_proof(plan,in,counted_poll);
    watch.enter(Step::Parsed,QPhase::NewCert);
    r.parsed=mass::machine_proof(plan,in,false,counted_poll);
    watch.enter(Step::Both,QPhase::NewCert);
    r.both=mass::machine_proof(plan,in,true,counted_poll);
    watch.enter(Step::Compare,QPhase::NewCert);
    const auto n=r.ideal->H, v=r.ideal->V, o=r.ideal->O;
    need(n==r.raw->h&&v==r.raw->v&&o==r.raw->o&&
         n==r.parsed->H&&n==r.both->H&&v==r.parsed->V&&v==r.both->V,"u_HVO_count");
    r.cert_h=n;r.cert_v=v;r.cert_o=o;
    r.new_returned=true;
    r.constant_score=r.ideal->score.lo==r.ideal->score.hi&&r.ideal->score.lo==r.raw->math&&
                     r.parsed->score.lo==r.parsed->score.hi&&r.parsed->score.lo==r.raw->math&&
                     r.both->score.lo==r.both->score.hi&&r.both->score.lo==r.raw->math;
}

Report run(const WireFP& input,const Sealed& old,int T,int D,Arm arm,Timer& watch) {
    Report r;
    const auto fear=[&](const char* state,const char* why){
        r.stopped=watch.step;
        switch(watch.step){
          case Step::Convert:case Step::Generate:
            r.producer_q_phase=watch.gate.phase;r.producer_state=state;r.build_reason.set(why);break;
          case Step::Seal:
            if(!r.raw)r.producer_state=state;
            r.final_reason.set(why);break;
          case Step::Old:r.old_state=state;r.old_reason.set(why);break;
          case Step::Legacy:case Step::Topology:case Step::Integer:case Step::Parsed:case Step::Both:case Step::Compare:
            r.new_state=state;r.proof_reason.set(why);break;
          case Step::Fence:case Step::Count:r.final_reason.set(why);break;
        }
    };
    try{
        if(watch.gate.live&&watch.begin+5ms>=watch.gate.stop) {
            r.producer_state="no_clock_slot";
        } else {
            watch.enter(Step::Convert,QPhase::Setup);
            const auto c=convert(input);
            watch.enter(Step::Generate,QPhase::Setup);
            if(!watch.fault(Step::Generate,Fault::NullRaw))
                r.build=q20live::produce_morton(c.p,c.y,T,D,old.warm,watch.gate);
            r.producer_q_phase=watch.gate.phase;
            if(!r.build.result||!r.build.full){
                r.producer_state=r.build.reason.starts_with("cut-")?"cut":"no_candidate";
                r.build_reason.set(r.build.matrix_error.empty()?r.build.reason.c_str():r.build.matrix_error.c_str());
            }else{
                auto& product=*r.build.result;
                if(watch.fault(Step::Seal,Fault::EmptyRaw))product.bytes.clear();
                if(watch.fault(Step::Seal,Fault::WrongShape))product.bytes.at(0)=product.bytes[0]=='0'?'1':'0';
                watch.mark(Step::Seal,QPhase::Output);
                need(!product.bytes.empty()&&product.bytes.size()<=1520u+14u*std::size_t(T)&&
                     product.H==int(c.y.size())&&product.H<=product.V&&
                     product.V<=product.O&&product.O<=T&&r.build.best_math>=1,"complete_render_guard");
                r.raw.emplace(std::move(product),r.build.best_math);
                r.build.result.reset();
                if(watch.fault(Step::Seal,Fault::LateRaw))watch.virtual_late=true;
                r.raw_in_budget=watch.on_time();
                r.producer_state=r.raw_in_budget?"complete":"raw_late";
                watch.inject();
                watch.poll();
                if(r.raw->math>=old.expected){
                    r.comparison="not_strict_screen";
                }else{
                    watch.enter(Step::Old,QPhase::OldCert);
                    r.old=q20cert::certify(old.raw,c.p,c.y,T,D,watch.gate);
                    r.old_returned=true;r.old_state="returned";
                    r.old_match=r.old.lo==r.old.hi&&r.old.lo==old.expected&&r.old.O==old.O&&r.old.V==old.V;
                    if(arm==Arm::L){
                        watch.enter(Step::Legacy,QPhase::NewCert);
                        r.legacy=q20cert::certify(r.raw->raw(),c.p,c.y,T,D,watch.gate);
                        watch.enter(Step::Compare,QPhase::NewCert);
                        need(r.legacy.V==r.raw->v&&r.legacy.O==r.raw->o,"legacy_new_HVO_count");
                        r.cert_h=r.raw->h;r.cert_v=r.legacy.V;r.cert_o=r.legacy.O;
                        r.new_returned=true;
                        r.constant_score=r.legacy.lo==r.legacy.hi&&r.legacy.lo==r.raw->math;
                    }else set_mask_proof(r,watch,c,T,D);
                    r.new_state=r.constant_score?"singleton":"ambiguous_or_disagrees";
                    r.comparison_reached=true;
                    r.source_model_strict=r.old_match&&r.constant_score&&r.raw->math<r.old.lo;
                    r.comparison=!r.old_match?"old_unproved":
                                 !r.constant_score?"new_not_certified":
                                 r.source_model_strict?"model_strict":"not_strict";
                }
                watch.enter(Step::Fence,QPhase::Output);
                watch.poll();
            }
        }
    }catch(const StopClock&){
        fear("cut",q20pool::phase_name(watch.gate.phase));
    }catch(const ForcedCut&){
        fear("cut","fixed_artificial_cut");
    }catch(const mass::Refuse& e){
        fear("refused",e.why);
    }catch(const std::bad_alloc&){
        fear("allocation","allocation");
    }catch(const std::exception& e){
        fear("exception",e.what());
    }catch(...){
        fear("exception","unexpected");
    }
    watch.close();
    r.proof_in_budget=r.comparison_reached&&r.stopped==Step::Count&&!watch.final_late;
    return r;
}

struct SealPin {std::string_view id,family;I64 us,value;int warm,o,v;U64 own_fnv,input_fnv;};
constexpr SealPin pins[]={
    {"mono15","integer",1762595,1,18,2000,1000,17908069523497277615ULL,3326146026216164587ULL},
    {"space15","integer",1792684,835868,18,2296,1285,9541700058047223319ULL,5067942205230613109ULL},
    {"cluster15","dose-moving",1811374,33281,18,5539,1004,6667344783876018886ULL,1340932119940406727ULL},
    {"mono20","integer",1763884,1,9,2000,1000,17908069523497277615ULL,7835521119577577715ULL},
    {"space20","dose-moving",1800438,702912,18,8782,1008,14381780504327930742ULL,4671539333000891366ULL},
    {"cluster20","dose-moving",1808920,31521,18,5811,1008,10880510705813516458ULL,12214029819695233055ULL},
};
const SealPin& frozen(std::string_view id) {
    for(const auto& f:pins)if(f.id==id)return f;
    throw std::runtime_error("unfrozen_fixture");
}
void pin(const Sealed& x,const SealPin& f) {
    need(x.expected==f.value&&x.warm==f.warm&&x.O==f.o&&x.V==f.v&&
         x.fnv==f.own_fnv&&x.input_fnv==f.input_fnv,"old_pin_metadata");
}

void jsonstr(std::ostream& s,std::string_view x) {
    s.put('"');
    constexpr char h[]="0123456789abcdef";
    for(unsigned char a:x){
        if(a=='"'||a=='\\'){s.put('\\');s.put(char(a));}
        else if(a<32||a>=127){s<<"\\u00"<<h[a>>4]<<h[a&15];}
        else s.put(char(a));
    }
    s.put('"');
}
struct Json {
    std::ostream& s;bool first=true;
    explicit Json(std::ostream& o):s(o){s.put('{');}
    void name(std::string_view k){if(!first)s.put(',');first=false;jsonstr(s,k);s.put(':');}
    void str(std::string_view k,std::string_view v){name(k);jsonstr(s,v);}
    void num(std::string_view k,I64 n){name(k);s<<n;}
    void maybe(std::string_view k,bool b,I64 n){name(k);if(b)s<<n;else s<<"null";}
    void flag(std::string_view k,bool b){name(k);s<<(b?"true":"false");}
    void null(std::string_view k){name(k);s<<"null";}
    void pair(std::string_view a,std::string_view b,bool yes,I64 lo,I64 hi){maybe(a,yes,lo);maybe(b,yes,hi);}
    void end(){s.put('}');}
};

void transcript(std::ostream& d,const Report& r,const Timer& t,const SealPin& s,Arm arm) {
    d<<"Q20S480 ";
    Json j(d);
    j.str("id",s.id);j.str("arm",arm==Arm::L?"L":"U");
    j.str("old_family",s.family);j.num("warm_observed",s.warm);
    j.num("old_expected",s.value);j.num("old_O",s.o);j.num("old_V",s.v);
    j.str("proposer_state",r.producer_state);j.str("proposer_reason",r.build_reason.get());
    j.str("producer_q_phase",q20pool::phase_name(r.producer_q_phase));
    j.flag("full_recipe_search",r.build.full);
    j.flag("raw_complete",bool(r.raw));j.flag("raw_in_budget",r.raw_in_budget);
    j.flag("raw_late",bool(r.raw)&&!r.raw_in_budget);
    j.num("raw_bytes",r.raw?I64(r.raw->raw().size()):0);
    j.num("q3_count",r.build.nearest3);j.num("q4_seen",r.build.nearest4);
    j.num("q4_expected",r.build.positive);j.num("ladder_done",r.build.rounds);
    j.maybe("candidate_H",bool(r.raw),r.raw?r.raw->h:0);
    j.maybe("candidate_V",bool(r.raw),r.raw?r.raw->v:0);
    j.maybe("candidate_O",bool(r.raw),r.raw?r.raw->o:0);
    j.maybe("candidate_wall_count",bool(r.raw),r.raw?r.raw->w:0);
    j.pair("candidate_math_lo","candidate_math_hi",bool(r.raw),r.raw?r.raw->math:0,r.raw?r.raw->math:0);
    j.maybe("candidate_prefix",bool(r.raw),r.build.prefix);
    j.str("old_proof_state",r.old_state);j.str("old_proof_reason",r.old_reason.get());
    j.pair("old_lo","old_hi",r.old_returned,r.old.lo,r.old.hi);
    j.maybe("old_proof_O",r.old_returned,r.old.O);
    j.maybe("old_proof_V",r.old_returned,r.old.V);j.flag("old_match",r.old_match);
    j.str("proof_engine",arm==Arm::L?"q20cert-v1":"U-mask-mass");
    j.str("proof_state",r.new_state);j.str("proof_reason",r.proof_reason.get());
    j.str("proof_phase",t.step==Step::Count?"not_started":labels[static_cast<unsigned>(t.step)]);
    if(r.new_returned)j.flag("legality",true);else j.null("legality");
    const auto ideal=r.ideal?r.ideal->score:mass::Bounds{-1,-1};
    const auto parsed=r.parsed?r.parsed->score:mass::Bounds{-1,-1};
    const auto both=r.both?r.both->score:mass::Bounds{-1,-1};
    j.pair("ideal_lo","ideal_hi",bool(r.ideal),ideal.lo,ideal.hi);
    j.pair("parsed_lo","parsed_hi",bool(r.parsed),parsed.lo,parsed.hi);
    j.pair("both_lo","both_hi",bool(r.both),both.lo,both.hi);
    j.pair("legacy_new_lo","legacy_new_hi",r.legacy.lo>=0,r.legacy.lo,r.legacy.hi);
    j.maybe("cert_H",r.new_returned,r.cert_h);
    j.maybe("cert_V",r.new_returned,r.cert_v);j.maybe("cert_O",r.new_returned,r.cert_o);
    j.str("comparison",r.comparison);j.flag("source_model_strict",r.source_model_strict);
    j.flag("proof_in_budget",r.proof_in_budget);j.str("final_reason",r.final_reason.get());
    j.str("stopped_step",r.stopped==Step::Count?"none":labels[static_cast<unsigned>(r.stopped)]);
    j.num("wall_us",t.wall);j.num("cut_us",t.offset(t.gate.stop));
    j.num("deadline_overrun_us",std::max<I64>(0,t.wall-t.offset(t.gate.stop)));
    j.flag("deadline_late",t.final_late);
    j.name("phase_us");{Json phase(d);for(unsigned k=0;k<count;++k){
        phase.name(labels[k]);d<<'['<<t.stamps[k].in<<','<<t.stamps[k].out<<']';
    }phase.end();}
    j.name("phase_polls");{Json phase(d);for(unsigned k=0;k<count;++k)phase.num(labels[k],I64(t.polls[k]));
        for(unsigned k=0;k<t.gate.by_phase.size();++k)
            phase.num(q20pool::phase_name(static_cast<QPhase>(k)),I64(t.gate.by_phase[k]));
      phase.end();}
    j.flag("source_build_pinned",false);j.flag("selected",false);j.null("official_score");j.null("rank");
    j.end();d.put('\n');
    // The parent alone writes the files; the length-prefixed telemetry is sent after the clock.
    if(r.raw)d.write(r.raw->raw().data(),static_cast<std::streamsize>(r.raw->raw().size()));
    d.flush();need(bool(d),"shadow_transcript_transport");
}

void assert_cpu6() {
    cpu_set_t set;CPU_ZERO(&set);
    need(sched_getaffinity(0,sizeof(set),&set)==0&&CPU_COUNT(&set)==1&&CPU_ISSET(6,&set),"shadow_cpu6");
}
struct PreparedPin {
    Sealed old;
    WireFP fp;
};
PreparedPin prepare_pin(const SealPin& expected) {
    assert_cpu6();
    const auto f=q20matrix::frame(q20matrix::get(expected.id));
    auto old=q20matrix::sealed(f);
    pin(old,expected);
    return {std::move(old),read_fp(f)};
}
int pin_check(std::string_view id,bool deliberately_bad) {
    auto expected=frozen(id);
    if(deliberately_bad)expected.own_fnv^=U64(1);
    const auto x=prepare_pin(expected);
    need(!deliberately_bad,"negative_pin_was_accepted");
    const auto& old=x.old;
    std::cout<<"Q20S480_PIN_OK "<<expected.id<<' '<<expected.family<<' '<<expected.us
             <<' '<<old.expected<<' '<<old.warm<<' '<<old.O<<' '<<old.V
             <<' '<<old.fnv<<' '<<old.input_fnv<<'\n';
    return 0;
}
int probe(std::string_view id,Arm arm) {
    const auto& frozen_case=frozen(id);
    const auto ready=prepare_pin(frozen_case);
    const auto& old=ready.old;
    const auto& fp=ready.fp;
    const auto start=QClock::now();
    Timer timer(start,cut_at(start,frozen_case.us),true);
    auto result=run(fp,old,q20matrix::T,q20matrix::D,arm,timer);
    // The final fence includes returning the assembled record to the caller.
    timer.close();
    result.proof_in_budget=result.proof_in_budget&&!timer.final_late;
    const OldStdout locked(old);
    locked.write(std::cout);
    std::cout.flush();
    need(bool(std::cout),"old_stdout_flush");
    transcript(std::cerr,result,timer,frozen_case,arm);
    return 0;
}

Sealed old_unit() {
    std::ostringstream s;
    constexpr int n=20;
    for(int r=0;r<n;++r)for(int c=0;c<n-1;++c)s<<1<<(c==n-2?'\n':' ');
    for(int r=0;r<n-1;++r)for(int c=0;c<n;++c)s<<1<<(c==n-1?'\n':' ');
    s<<"1 0 0 0\n2 0 0\n";
    Sealed x;x.raw=s.str();x.expected=867;x.warm=3;x.O=2;x.V=1;x.fnv=fnv_board(x.raw);
    return x;
}
int unit() {
    const auto target=toy_fp({{0,0,0},{20000,0,0},{0,20000,0},{0,0,20000}},{{5000,5000,5000}});
    const Sealed old=old_unit();
    const auto trial=[&](Arm arm,Inject f={},std::optional<QPhase> build_cut={},const Sealed* alt=nullptr){
        const auto& promised=alt?*alt:old;
        Timer timer(QClock::time_point{},QClock::time_point{},false,f,build_cut);
        auto r=run(target,promised,24000,10,arm,timer);
        std::ostringstream old_s;
        const OldStdout snap(promised);
        snap.write(old_s);
        need(old_s.str()==promised.raw&&timer.wall==-1&&
             std::all_of(timer.stamps.begin(),timer.stamps.end(),[](const Stamp& z){return z.in==-1&&z.out==-1;}),
             "unit old stdout or clock touched");
        return r;
    };
    const auto a=trial(Arm::L), b=trial(Arm::U);
    need(a.raw&&b.raw&&a.raw->raw()==b.raw->raw()&&a.raw->math==31&&b.raw->math==31&&
         a.old_match&&b.old_match&&a.old.lo==867&&b.old.lo==867&&
         a.source_model_strict&&b.source_model_strict&&a.proof_in_budget&&b.proof_in_budget,
         "unit strict model control");
    const auto keeps=[&](const Report& z) {
        need(z.raw&&z.raw->raw()==b.raw->raw()&&!z.proof_in_budget,"unit preserved raw not completed proof");
    };
    int cuts=0,faults=0,nulls=0,domain=0,screens=0;
    for(auto phase:{QPhase::Setup,QPhase::Three,QPhase::Four,QPhase::Render}){
        const auto z=trial(Arm::U,{},phase);
        need(!z.raw&&!z.proof_in_budget&&std::string_view(z.producer_state)=="cut","unit cut producer");
        ++cuts;
    }
    for(auto step:{Step::Seal,Step::Old,Step::Topology,Step::Integer,Step::Parsed,Step::Both,Step::Compare,Step::Fence}){
        const auto z=trial(Arm::U,{step,Fault::Cut});keeps(z);need(z.stopped==step,"unit cut U step");++cuts;
    }
    {const auto z=trial(Arm::L,{Step::Legacy,Fault::Cut});keeps(z);need(z.stopped==Step::Legacy,"unit cut L step");++cuts;}
    for(auto v:{Inject{Step::Old,Fault::BadAlloc},Inject{Step::Legacy,Fault::Exception},
               Inject{Step::Topology,Fault::Refuse},Inject{Step::Both,Fault::BadAlloc},
               Inject{Step::Fence,Fault::Exception}}){
        const auto z=trial(v.step==Step::Legacy?Arm::L:Arm::U,v);keeps(z);
        need(z.stopped==v.step,"unit exception phase");++faults;
    }
    for(auto v:{Inject{Step::Generate,Fault::NullRaw},Inject{Step::Seal,Fault::EmptyRaw}}){
        const auto z=trial(Arm::U,v);need(!z.raw&&!z.proof_in_budget,"unit null raw");++nulls;
    }
    {
        const auto z=trial(Arm::U,{Step::Seal,Fault::LateRaw});
        keeps(z);
        need(!z.raw_in_budget&&std::string_view(z.producer_state)=="raw_late","unit late sealed bytes");++domain;
    }
    {
        const auto z=trial(Arm::U,{Step::Seal,Fault::WrongShape});
        need(z.raw&&z.raw->raw()!=b.raw->raw()&&!z.new_returned&&z.proof_reason.get()=="shape_initial_mismatch",
             "unit wrong shape retained without certification");++domain;
    }
    {
        auto tie=old;tie.expected=31;
        const auto z=trial(Arm::U,{},std::nullopt,&tie);
        keeps(z);
        need(!z.old_returned&&std::string_view(z.comparison)=="not_strict_screen","unit same math screen");++screens;
    }
    {
        auto disagree=old;disagree.expected=868;
        const auto z=trial(Arm::U,{},std::nullopt,&disagree);
        need(z.raw&&z.old_returned&&z.new_returned&&!z.old_match&&!z.source_model_strict&&
             std::string_view(z.comparison)=="old_unproved","unit old match required");++screens;
    }
    need(cuts==13&&faults==5&&nulls==2&&domain==2&&screens==2,"unit counts");
    std::cerr<<"Q20S480_UNIT {\"controls\":2,\"cuts\":"<<cuts<<",\"exceptions\":"<<faults
             <<",\"null_raw\":"<<nulls<<",\"domain\":"<<domain<<",\"screens\":"<<screens
             <<",\"old_checks\":26,\"clock_calls\":0,\"accepted\":0}\n";
    return 0;
}
} // namespace q20s480

int main(int argc,char** argv) try {
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    const std::string_view cmd=argc>=2?argv[1]:"";
    if(cmd=="unit"&&argc==2)return q20s480::unit();
    if(cmd=="fixture"&&argc==3){
        (void)q20s480::frozen(argv[2]);
        std::cout<<q20matrix::wire(q20matrix::frame(q20matrix::get(argv[2])));
        return 0;
    }
    if((cmd=="pin-check"||cmd=="pin-reject")&&argc==3)
        return q20s480::pin_check(argv[2],cmd=="pin-reject");
    if(cmd=="probe"&&argc==4) {
        const std::string_view a=argv[3];
        q20pool::need(a=="L"||a=="U","shadow_arm");
        return q20s480::probe(argv[2],a=="L"?q20s480::Arm::L:q20s480::Arm::U);
    }
    throw std::runtime_error("artificial_only: unit | fixture ID | pin-check/reject ID | probe ID L/U");
}catch(const std::exception& e){
    std::cerr<<"Q20S480_FATAL "<<e.what()<<'\n';return 2;
}catch(...){
    std::cerr<<"Q20S480_FATAL unclassified\n";return 2;
}
