// Fixed-study entry: exact rendering on a single official-format input.
// Included by the byte-pinned assembler, not a timed production submission.
namespace q20fixed {
using namespace q20pool;

I64 cmy_token(){
    std::string s;
    need(bool(std::cin>>s)&&s.size()==7&&(s[0]=='0'||s[0]=='1')&&s[1]=='.',
         "need official five-decimal CMY");
    I64 x=s[0]-'0';
    for(int j=2;j<7;++j){
        need('0'<=s[j]&&s[j]<='9',"invalid CMY digit");
        x=10*x+s[j]-'0';
    }
    need(0<=x&&x<=100000,"CMY outside [0,1]");
    return x;
}
V texel(){return {cmy_token(),cmy_token(),cmy_token()};}

void audit_trace(const Finished& x,const Outcome& trial,int grid,int K,int T,int D) {
    const auto& m=x.m;
    const auto& b=trial.b;
    const auto& s=trial.s;
    std::cerr<<"Q20_FIXED status="<<trial.status
             <<" output="<<(trial.raw?"candidate":"pure_fallback")
             <<" grid="<<grid<<" K="<<K<<" H="<<x.H<<" T="<<T<<" D="<<D
             <<" V="<<x.V<<" O="<<x.O<<" end="<<x.ending_units
             <<" bound="<<x.conservative_O<<" loads="<<x.loads.size()
             <<" cups="<<x.trace.size()<<" slots=27"
             <<" wraps="<<m.w<<" retired="<<m.retired<<" max_wrap="<<m.max_wrap
             <<" max_slots="<<m.peak<<" mixed="<<m.mixed<<" direct="<<m.direct
             <<" first_slots="<<m.first<<" reused_slots="<<m.reload
             <<" left="<<m.left<<" split="<<m.split<<" release="<<m.release<<" reset="<<m.reset
             <<" visits="<<m.visits<<" mixed_pours="<<m.mixed_pours
             <<" half_made="<<m.half_made<<" half_used="<<m.half_used
             <<" pad="<<m.pad<<'\n';
    std::cerr<<"WORK setup="<<b.ticks[Setup]<<" mix="<<b.ticks[Mix]<<" draw="<<b.ticks[Draw]
             <<" queries="<<s.query<<" candidates="<<s.candidates<<" tri="<<s.tri
             <<" lines="<<s.lines<<" bound_values="<<s.bound_value
             <<" cap_reject="<<s.cap_reject<<" bound_reject="<<s.bound_reject
             <<" tail_reject="<<s.tail_reject<<" pair_cache="<<s.pair_cache
             <<" tri_cache="<<s.tri_cache<<" clock_probes=0\n";
    const auto& h=b.cap;
    std::cerr<<"CAP opcode="<<h.opcode<<" wall="<<h.wall<<" cell="<<h.cell
             <<" O="<<h.ops<<" H="<<h.served<<" V="<<h.poured
             <<" left="<<h.left<<" split="<<h.split<<" release="<<h.release
             <<" reset="<<h.reset<<" pad="<<h.pad
             <<" reserved_wraps="<<h.reserved_wraps<<" reserved_visits="<<h.reserved_visits<<'\n';
    for(const auto& a:x.loads)
        std::cerr<<"LOAD "<<a.offset<<' '<<a.tag<<' '<<a.color<<' '<<a.slot<<'\n';
    for(int j=0;j<int(x.trace.size());++j){
        const auto& t=x.trace[j];
        std::cerr<<"CUP "<<j<<' '<<t.begin<<' '<<t.attach<<' '<<t.serve<<' '
                 <<t.recipe.n<<' '<<t.draws.size()<<' '<<t.retired.size()<<' '<<t.left.size();
        for(int i=0;i<t.recipe.n;++i)std::cerr<<' '<<t.recipe.k[i]<<' '<<t.recipe.w[i];
        for(const auto& a:t.draws)
            std::cerr<<' '<<a.tag<<' '<<a.color<<' '<<a.slot<<' '<<a.units;
        for(int a:t.retired)std::cerr<<' '<<a;
        for(const auto& a:t.left)
            std::cerr<<' '<<a.color<<' '<<a.tag<<' '<<a.slot<<' '<<a.units;
        std::cerr<<'\n';
    }
}

int entry(int argc,char** argv){
    need(argc==3&&std::string_view(argv[1])=="--grid","usage: q20_u_fixed --grid 10|20");
    const auto arg=std::string_view(argv[2]);
    need(arg=="10"||arg=="20","only fixed Q10 or Q20 supported");
    const int grid=arg=="10"?10:20;
    int n=0,K=0,H=0,T=0,D=0;
    need(bool(std::cin>>n>>K>>H>>T>>D)&&n==20&&1<=K&&K<=20&&
         1<=H&&H<=1000&&2*H<=T&&T<=64000&&10<=D&&D<=10000,"header domain");
    std::vector<V> colors(K),y(H);
    for(auto& t:colors)t=texel();
    for(auto& t:y)t=texel();
    std::string extra;
    need(!(std::cin>>extra),"unexpected trailing input");
    Budget separate;
    // This entry never invokes the published best on disk. The old solution
    // here is a complete legal pure-color fallback, protected independently.
    const Finished old=render(direct_tape(colors,y),K,T,MaxLanes,separate);
    const auto trial=study(colors,y,T,grid,0);
    const auto& x=chosen(trial,old);
    need(x.H==H&&x.O<=T&&x.m.pad==0,"cannot publish incomplete or padded output");
    std::cout<<x.bytes;
    audit_trace(x,trial,grid,K,T,D);
    return 0;
}
} // namespace q20fixed

int main(int argc,char** argv) try {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    return q20fixed::entry(argc,argv);
} catch(const q20pool::Unavailable& e){
    std::cerr<<"Q20_FIXED_ERROR complete fallback blocked: "<<e.reason<<'\n';
    return 2;
} catch(const std::exception& e){
    std::cerr<<"Q20_FIXED_ERROR "<<e.what()<<'\n';
    return 2;
}
