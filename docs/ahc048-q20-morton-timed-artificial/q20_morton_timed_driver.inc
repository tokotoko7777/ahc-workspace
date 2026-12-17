// Artificial four-arm timing driver; all inputs are generated inside this TU.
namespace q20matrix {
using q20pool::I64;
using q20pool::U64;
using q20pool::V;
using q20pool::QClock;
using q20pool::TimeGate;
using q20pool::QPhase;
using q20pool::need;
using q20live::Decision;
using q20fourfixed::fnv_board;

struct CaseSpec {const char* id;int K,kind;U64 key;};
inline constexpr CaseSpec fixtures[]={
    {"mono15",15,0,0xcf521d213793394dULL},
    {"space15",15,1,0x4b37e23af68e7c41ULL},
    {"cluster15",15,2,0x2abd5caf0f084ccdULL},
    {"mono20",20,0,0xc8d9acd6c53ea6b7ULL},
    {"space20",20,1,0x76ef8efa81126be5ULL},
    {"cluster20",20,2,0x9ba79c142914da2fULL},
};
constexpr int H=1000,T=24000,D=120;
struct Frame {
    const CaseSpec& f;
    std::vector<V> p,y;
};
const CaseSpec& get(std::string_view id){
    const auto it=std::find_if(std::begin(fixtures),std::end(fixtures),
                               [&](const auto& z){return z.id==id;});
    need(it!=std::end(fixtures),"matrix fixture id");
    return *it;
}
U64 random_word(U64& state) {
    U64 z=(state+=0x9E3779B97F4A7C15ULL);
    z=(z^(z>>30))*0xBF58476D1CE4E5B9ULL;
    z=(z^(z>>27))*0x94D049BB133111EBULL;
    return z^(z>>31);
}
Frame frame(const CaseSpec& f){
    U64 state=f.key;
    const auto perturb=[&](I64 radius){
        return I64(random_word(state)%U64(2*radius+1))-radius;
    };
    const auto total=[&](I64 n){return I64(random_word(state)%U64(n));};
    const V midpoint{47000,52000,43000},flat{31837,58211,40623};
    Frame a{f,{},{}};
    a.p.reserve(f.K);a.y.reserve(H);
    for(int k=0;k<f.K;++k){
        if(f.kind==0)a.p.push_back(flat);
        if(f.kind==1){
            if(k<4){
                const V corners[]={{1000,1000,1000},{99000,1000,1000},
                                   {1000,99000,1000},{1000,1000,99000}};
                a.p.push_back(corners[k]);
            }else a.p.push_back({8000+total(84001),8000+total(84001),8000+total(84001)});
        }
        if(f.kind==2){
            if(k&&k%4==3)a.p.push_back(a.p[k-2]);
            else a.p.push_back(midpoint+V{perturb(450),perturb(450),perturb(450)});
        }
    }
    for(int i=0;i<H;++i){
        if(f.kind==0)a.y.push_back(flat);
        if(f.kind==1){
            if(i%5==0){
                const V w=a.p[i%f.K]*7+a.p[(3*i+1)%f.K]*8+a.p[(7*i+2)%f.K]*5;
                a.y.push_back({w.x/20,w.y/20,w.z/20});
            }else a.y.push_back({total(100001),total(100001),total(100001)});
        }
        if(f.kind==2)a.y.push_back(midpoint+V{perturb(650),perturb(650),perturb(650)});
    }
    return a;
}
std::string wire(const Frame& a){
    std::ostringstream s;
    s<<20<<' '<<a.f.K<<' '<<H<<' '<<T<<' '<<D<<'\n';
    const auto run=[&](const auto& rows){
        for(V c:rows)
            s<<c.x/100000<<'.'<<std::setw(5)<<std::setfill('0')<<c.x%100000<<' '
             <<c.y/100000<<'.'<<std::setw(5)<<std::setfill('0')<<c.y%100000<<' '
             <<c.z/100000<<'.'<<std::setw(5)<<std::setfill('0')<<c.z%100000<<'\n';
    };
    run(a.p);run(a.y);
    return s.str();
}
int old_only(const Frame& a){
    // No real input can reach the protected engine. Transport the built-in
    // artificial input into the original v1 main and stop at its handoff.
    std::istringstream input(wire(a));
    auto* original=std::cin.rdbuf(input.rdbuf());
    char command[]="matrix-capture",shadow[]="q20-shadow";
    char* av[]={command,shadow,nullptr};
    try {
        const int result=q20_matrix_capture_v1(2,av);
        std::cin.rdbuf(original);
        return result;
    } catch(...) {
        std::cin.rdbuf(original);
        throw;
    }
}
struct Sealed {
    std::string raw;
    I64 expected=-1;
    U64 fnv=0,input_fnv=0;
    int warm=-1,O=-1,V=0;
};
Sealed sealed(const Frame& a){
    std::string tag,id;
    Sealed b;
    need(bool(std::cin>>tag>>id>>b.expected>>b.warm>>b.O>>b.V>>b.fnv>>b.input_fnv)&&
         tag=="Q20_MATRIX_OLD1"&&id==a.f.id&&b.expected>=1&&0<=b.warm&&b.warm<=18&&
         H<=b.O&&b.O<=T&&H<=b.V&&b.V<=b.O,"sealed synthetic old header");
    need(std::cin.get()=='\n',"sealed synthetic charset");
    b.raw.assign(std::istreambuf_iterator<char>(std::cin),std::istreambuf_iterator<char>());
    need(!b.raw.empty()&&b.raw.back()=='\n'&&fnv_board(b.raw)==b.fnv&&
         b.input_fnv==fnv_board(wire(a)),"sealed synthetic old or input digest");
    return b;
}

Decision run(std::string_view arm,const Frame& a,const Sealed& s,int warm,TimeGate& g){
    // All four are conditioned on the same completed/unchosen old bytes and
    // apply the same strict certificate rule. These are not official A/B/C.
    if(arm=="LG")return q20live::compute<false,true>(2,a.p,a.y,T,D,s.raw,s.expected,warm,g);
    if(arm=="LU")return q20live::compute<false,false>(2,a.p,a.y,T,D,s.raw,s.expected,warm,g);
    if(arm=="MG")return q20live::compute<true,true>(2,a.p,a.y,T,D,s.raw,s.expected,warm,g);
    q20pool::need(arm=="MU","unknown matrix arm");
    return q20live::compute<true,false>(2,a.p,a.y,T,D,s.raw,s.expected,warm,g);
}
void fresh_file(const std::filesystem::path& p){
    need(!std::filesystem::exists(p),"matrix sidecar must not exist");
}
int probe(const Frame& a,std::string_view arm,std::string_view context,
          const std::filesystem::path& candidate,const std::filesystem::path& prefix){
    need(arm=="LG"||arm=="LU"||arm=="MG"||arm=="MU","invalid matrix arm");
    need(candidate!=prefix,"different sidecars");
    const auto old=sealed(a);
    int warm=old.warm;
    if(context!="observed"){
        need((std::string_view(a.f.id)=="mono15"||std::string_view(a.f.id)=="cluster20")&&
             (context=="w17"||context=="w18"),"preselected guard boundary fixtures");
        warm=context=="w17"?17:18;
    }
    fresh_file(candidate);fresh_file(prefix);
    // Exactly one 480ms slice, reanchored at handoff rather than allowing a
    // jittered old run to consume it. Start after parsing the sealed capsule.
    const auto begin=QClock::now();
    const auto cut=begin+std::chrono::milliseconds(q20live::QSlice);
    TimeGate g{cut,true,QPhase::Setup,std::nullopt,0,0,0};
    Decision z;
    try {z=run(arm,a,old,warm,g);}
    catch(const std::bad_alloc&){z.reason="driver-allocation";}
    const auto verified=QClock::now();
    const bool late=verified>=cut;
    if(late){
        if(z.selected)z.reason="cut-final-check";
        z.selected=false;z.result.reset();
    }
    const bool complete=z.full&&bool(z.result)&&!late;
    need(!z.selected||(complete&&z.promotion&&z.after.hi<z.before.lo),"bootstrapped final proof");
    const auto& chosen=q20live::chosen(z,old.raw);
    std::cout<<chosen;
    const auto written=QClock::now();
    if(complete){
        std::ofstream stream(candidate,std::ios::binary);
        stream<<z.result->bytes;
        stream.close();
        need(bool(stream),"matrix complete candidate sidecar");
    }
    std::ofstream trace(prefix);
    for(int i=1;i<=z.nearest3;++i)trace<<i<<' '<<z.three_prefix[i]<<'\n';
    trace.close();
    need(bool(trace),"matrix prefix sidecar");
    const auto duration=q20live::micros(begin,verified);
    const auto& m=z.morton;
    std::cerr<<"Q20MATRIX_PROBE"
             <<" id="<<a.f.id<<" arm="<<arm<<" context="<<context
             <<" K="<<a.f.K<<" H="<<H<<" T="<<T<<" D="<<D<<" case_fnv="<<old.input_fnv
             <<" warm_observed="<<old.warm<<" warm_used="<<warm
             <<" old_at="<<old.expected<<" old_O="<<old.O<<" old_V="<<old.V<<" old_fnv="<<old.fnv
             <<" reason="<<z.reason<<" phase="<<q20pool::phase_name(g.phase)
             <<" q3="<<z.nearest3<<" q4_seen="<<z.nearest4<<" q4_positive="<<z.positive
             <<" q4_proposed="<<z.proposed<<" q3_cost="<<z.q3_math<<" qbest="<<z.best_math
             <<" search_algo_done="<<int(z.full)<<" whole_complete="<<int(complete)
             <<" proof_promote="<<int(z.promotion)<<" selected="<<int(z.selected)
             <<" q_old_lo="<<z.before.lo<<" q_old_hi="<<z.before.hi
             <<" q_new_lo="<<z.after.lo<<" q_new_hi="<<z.after.hi
             <<" q3_base_O="<<z.base_O<<" q_max_O="<<z.max_O
             <<" candidate_O="<<(complete?z.result->O:-1)
             <<" candidate_V="<<(complete?z.result->V:-1)
             <<" candidate_fnv="<<(complete?z.new_hash:0)
             <<" chosen_fnv="<<fnv_board(chosen)
             <<" realised_O="<<(z.selected?z.result->O:old.O)
             <<" realised_V="<<(z.selected?z.result->V:old.V)
             <<" realised_claim="<<(z.selected?z.after.hi:old.expected)
             <<" cap_reject="<<z.cap_reject<<" cap_stop_O="<<z.last_cap.ops
             <<" q3_line_points="<<z.nodes3<<" q4_lines="<<z.scan.lines
             <<" m_emit="<<m.generated<<" m_index="<<m.build_units
             <<" m_query="<<m.query_units<<" m_started="<<m.started<<" m_complete="<<m.complete
             <<" late="<<int(late)<<" poll_total="<<g.polls<<" slice_us=480000"
             <<" verify_us="<<duration<<" buffered_write_us="<<q20live::micros(begin,written);
    for(unsigned i=0;i<g.by_phase.size();++i)
        std::cerr<<" poll_"<<q20pool::phase_name(static_cast<QPhase>(i))<<'='<<g.by_phase[i];
    std::cerr<<'\n';
    if(!z.matrix_error.empty())std::cerr<<"Q20MATRIX_UNCERTIFIED "<<z.matrix_error<<'\n';
    return 0;
}
}  // namespace q20matrix

int main(int argc,char** argv) try {
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    q20pool::need(argc>=3,"matrix usage: fixture|capture ID or probe ID ARM CONTEXT CANDIDATE PREFIX");
    const auto a=q20matrix::frame(q20matrix::get(argv[2]));
    const std::string_view op=argv[1];
    if(op=="fixture"&&argc==3){std::cout<<q20matrix::wire(a);return 0;}
    if(op=="capture"&&argc==3)return q20matrix::old_only(a);
    if(op=="probe"&&argc==7)return q20matrix::probe(a,argv[3],argv[4],argv[5],argv[6]);
    q20pool::need(false,"matrix mode or arg count");
    return 2;
} catch(const std::exception& e){
    std::cerr<<"Q20MATRIX_BAD "<<e.what()<<'\n';
    return 2;
}
