
namespace q20mask_lab {

q::Inspection inspect_mask(const Input& in,std::string_view raw,Diagnostic* d=nullptr,Plan* plan=nullptr) {
    q::Inspection r;
    try {
        r.phase="topology";
        const auto p=plan_mask(raw,in,d);
        if(plan)*plan=p;
        r.phase="integer";
        r.ideal=q::integer_proof(p,in);
        r.phase="parsed";
        r.parsed=q::machine_proof(p,in,false);
        r.phase="both";
        r.both=q::machine_proof(p,in,true);
        need(r.ideal.H==r.parsed.H&&r.ideal.H==r.both.H&&
             r.ideal.V==r.parsed.V&&r.ideal.V==r.both.V,"proof_count_divergence");
        r.complete=true;r.phase="publish";r.reason="ready";
    }catch(const Refuse& e){r.reason=e.why;}
    catch(const std::bad_alloc&){r.reason="artificial_allocation";}
    catch(const std::exception&){r.reason="unexpected_exception";}
    return r;
}
bool range(q::Bounds a,q::Bounds b){return a.lo==b.lo&&a.hi==b.hi;}
bool rbits(q::R a,q::R b){return q::bits(a.l)==q::bits(b.l)&&q::bits(a.h)==q::bits(b.h);}
void unchanged_machine(const q::Machine& a,const q::Machine& b) {
    need(a.V==b.V&&a.H==b.H&&range(a.score,b.score)&&rbits(a.scaled,b.scaled)&&
         a.tick40==b.tick40&&q::bits(a.v40)==q::bits(b.v40)&&a.second==b.second,
         "unchanged_machine_output");
    for(int j=0;j<3;++j)need(rbits(a.second_colour[j],b.second_colour[j]),"unchanged_second_colour");
}
struct Checked { Plan p;Diagnostic d;q::Inspection proof; };

Checked positive(std::string_view label,const Input& in,std::string_view raw) {
    Checked out;
    out.proof=inspect_mask(in,raw,&out.d,&out.p);
    const auto old_plan=q::read_board(raw,in);
    agree_plan(out.p,old_plan);
    const auto old=q::inspect(in,raw);
    const auto& z=out.proof;
    need(z.complete&&old.complete&&z.ideal.H==old.ideal.H&&z.ideal.V==old.ideal.V&&
         z.ideal.O==old.ideal.O&&range(z.ideal.score,old.ideal.score),
         "unchanged_integer_proof");
    unchanged_machine(z.parsed,old.parsed);
    unchanged_machine(z.both,old.both);
    need(out.d.checked==out.p.O+1,"step_count");
    int walls=out.d.joins+out.d.splits+out.d.neutral_open+out.d.neutral_close;
    need(walls==out.p.O-z.ideal.V-z.ideal.H,"wall_event_count");
    std::cout<<"CASE "<<label<<" O="<<z.ideal.O<<" V="<<z.ideal.V<<" H="<<z.ideal.H
             <<" frames="<<out.d.checked<<" checked_cells="<<out.d.checked*Cells
             <<" integer_lo="<<z.ideal.score.lo<<" integer_hi="<<z.ideal.score.hi
             <<" parsed_lo="<<z.parsed.score.lo<<" parsed_hi="<<z.parsed.score.hi
             <<" both_lo="<<z.both.score.lo<<" both_hi="<<z.both.score.hi
             <<" join="<<out.d.joins<<" split="<<out.d.splits<<" neutral_open="<<out.d.neutral_open
             <<" neutral_close="<<out.d.neutral_close<<" hub0="<<out.d.initial_bus
             <<" hub_max="<<out.d.largest_bus<<" official=0\n";
    return out;
}

Input case_mixed6() {
    Input in;
    in.k=4;in.h=6;in.t=1000;in.d=120;
    in.paints={{{0,0,0}},{{100000,0,0}},{{0,100000,0}},{{0,0,100000}}};
    in.targets={{{50000,35000,0}},{{30000,50000,0}},{{65000,0,25000}},
                {{5000,45000,0}},{{0,0,100000}},{{50000,30000,0}}};
    return in;
}
std::string prefix(std::string_view raw) {
    std::size_t j=0;
    for(int row=0;row<39;++row){
        j=raw.find('\n',j);
        need(j!=std::string_view::npos,"fixture_wall_header");
        ++j;
    }
    return std::string(raw.substr(0,j));
}
std::string toggled_header(const std::string& head) {
    std::istringstream f(head);
    std::array<int,Edges> walls={};
    for(int& w:walls)w=q::number(f,"fixture_wall_header");
    const int a=q::edge(q::cell(0,6),q::cell(1,6));
    const int b=q::edge(q::cell(0,0),q::cell(0,1));
    need(walls[a]==0&&walls[b]==1,"fixture_count_preserving_mutation");
    std::swap(walls[a],walls[b]);
    std::ostringstream o;
    for(int i=0;i<Edges;++i){
        const int col=i<q::Horizontal?i%(N-1):(i-q::Horizontal)%N;
        const int width=i<q::Horizontal?N-1:N;
        o<<walls[i]<<(col+1==width?'\n':' ');
    }
    return o.str();
}
const std::string TinyServe="1 0 6 0\n2 0 6\n";

void all_checks(const std::string& authentic) {
    const auto six=positive("saved_mixed6",case_mixed6(),authentic);
    need(six.p.O==74&&six.proof.ideal.V==8&&six.proof.both.score.lo==241&&six.proof.both.score.hi==241,
         "saved_mixed6_expected");

    const std::string head=prefix(authentic);
    Input one=case_mixed6();one.h=1;one.t=100;
    one.targets={one.paints[0]};
    // Independently named physical edges in lane 0, not consumed from Support.
    constexpr std::string_view Right="4 2 5 2 6\n",Left="4 1 5 1 6\n";
    constexpr std::string_view Gap="4 2 3 2 4\n",Turn="4 1 0 2 0\n";
    std::string cycle=head;
    for(auto s:{Gap,Left,Turn,Right,Right,Turn,Left,Gap})cycle+=s;
    cycle+=TinyServe;
    const auto circ=positive("cycle_two_gates",one,cycle);
    const auto& cd=circ.d;
    need(cd.neutral_open==2&&cd.neutral_close==2&&cd.joins==2&&cd.splits==2&&
         cd.initial_bus==100&&cd.largest_bus==110&&circ.p.final_cap[6]==100,
         "explicit_cycle_expected");

    constexpr std::array<std::string_view,6> select{
        Gap,Turn,Left,Right,"4 2 8 2 9\n","4 1 6 1 7\n"
    };
    std::bitset<64> seen;seen.set(0);
    std::string subset=head;
    unsigned last=0;
    for(unsigned j=1;j<=64;++j) {
        const unsigned a=j==64?0:(j^(j>>1));
        need(std::popcount(a^last)==1,"synthetic_gray");
        subset+=select[std::countr_zero(a^last)];
        seen.set(a);last=a;
    }
    subset+=TinyServe;
    need(seen.count()==64&&last==0,"synthetic_all_subsets");
    const auto seq=positive("two_lanes_gray64",one,subset);
    need(seq.p.O==66&&seq.p.final_cap==circ.p.final_cap&&seq.d.splits==seq.d.joins&&
         seq.d.neutral_open+seq.d.neutral_close>0,"synthetic_subset_expected");

    // Artificial strict-improvement control; no real output is published.
    const std::string old=q::plain(19,19,1);
    const auto old_pf=q::inspect(one,old);
    need(old_pf.complete&&q::math_and_source_agree(old_pf)&&old_pf.both.score.lo==10001,
         "old_synthetic_certificate");
    const auto strict=q::toy_compare(old,cycle,circ.proof,old_pf.both.score,true,true);
    need(strict.bytes==&cycle&&std::string_view(strict.reason)=="strict_artificial",
         "positive_guard_control");

    struct Negative {const char* label;std::string data;const char* reason;int cap=100;};
    const std::vector<Negative> neg={
        {"initial_same_count",toggled_header(head)+TinyServe,"shape_initial_mismatch"},
        {"padding",head+"4 19 0 19 1\n"+TinyServe,"shape_padding_off"},
        {"permanent_bus",head+"4 0 6 1 6\n"+TinyServe,"shape_wall_off"},
        {"out_of_lane",head+"4 0 0 0 1\n"+TinyServe,"shape_wall_off"},
        {"nonadjacent",head+"4 0 0 0 2\n"+TinyServe,"nonadjacent_wall"},
        {"serve_off",head+"1 0 6 0\n2 1 6\n","shape_serve_off"},
        {"pour_off",head+"1 19 19 0\n2 0 6\n","shape_pour_off"},
        {"head_aliased_hub",head+std::string(Left)+"1 1 5 0\n2 0 6\n","shape_head_to_bus"},
        {"empty_serve",head+"2 0 6\n","integer_serve_units"},
        {"not_dry",head+"1 0 6 0\n1 0 6 0\n2 0 6\n","integer_not_dry"},
        {"operation_cap",head+TinyServe+std::string(Gap),"operation_cap",2},
    };
    for(const auto& n:neg){
        auto protocol=one;protocol.t=n.cap;
        const auto valid_old=q::inspect(protocol,old);
        need(valid_old.complete&&q::math_and_source_agree(valid_old)&&
             range(valid_old.both.score,old_pf.both.score),"old_valid_under_refused_input_cap");
        const auto y=inspect_mask(protocol,n.data);
        const auto chosen=q::toy_compare(old,n.data,y,old_pf.both.score,true,true);
        need(!y.complete&&std::string_view(y.reason)==n.reason&&chosen.bytes==&old&&
             *chosen.bytes==old&&n.data!=old&&std::string_view(chosen.reason)==n.reason,
             "negative_keeps_old");
        std::cout<<"REJECT "<<n.label<<" phase="<<y.phase<<" reason="<<y.reason<<" old_kept=1\n";
    }
    std::cout<<"TOPOLOGY_SELFTEST positives=3 step_frames="<<six.d.checked+circ.d.checked+seq.d.checked
             <<" subsets=64 neutral_explicit=4 old_kept="<<neg.size()
             <<" positive_control=1 adopted=0 official=0\n";
}

} // namespace q20mask_lab

int main(int argc,char** argv) try {
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    q20mass_lab::need(argc==3&&std::string_view(argv[1])=="test","artificial_usage");
    q20mass_lab::platform();
    q20mask_lab::all_checks(q20mass_lab::bytes(argv[2]));
    return 0;
} catch(const q20mass_lab::Refuse& e) {
    std::cerr<<"Q20_MASK_ABORT "<<e.why<<'\n';return 2;
} catch(const std::exception& e) {
    std::cerr<<"Q20_MASK_ABORT "<<e.what()<<'\n';return 2;
}
