// Research-only artificial driver. No official-input entry, clocks or scoring.
namespace q20mc_test {
using namespace q20pool;
namespace mc=q20morton;
using CutEdge=mc::Edge;

int compare() {
    int groups=0;
    need(bool(std::cin>>groups)&&1<=groups&&groups<=128,"artificial case count");
    for (int g=0;g<groups;++g) {
        std::string name; int K=0,H=0,reverse=0;
        need(bool(std::cin>>name>>K>>H>>reverse)&&good_name(name)&&
             1<=K&&K<=20&&1<=H&&H<=1000&&(reverse==0||reverse==1),"artificial case header");
        std::vector<V> p(K),y(H);
        for (auto& a:p) a=read_v();
        for (auto& a:y) a=read_v();
        mc::Exact3 bank;
        mc::Work bank_work;
        mc::Stop none;
        need(bank.rebuild(p,bank_work,none,reverse,true)==mc::Status::ok,"Q20 cache build");
        Budget line_work;
        Counts line_count;
        const Search exact(p,20,line_work,line_count);  // Frozen unchanged line oracle.
        std::array<int,20> caps={};caps.fill(20);
        int identities=0;
        std::ostringstream hits;
        for (int t=0;t<H;++t) {
            const auto line=exact.one(y[t],caps,line_work,line_count);
            const auto b=bank.one(y[t],bank_work,none,t);
            need(b.status==mc::Status::ok&&bool(b.hit),"Q20 synthetic missing nearest");
            const auto& h=*b.hit;
            need(mc::same(line,h.pick),"Q20 line distance or canonical tie mismatch");
            need(h.ordinal==(reverse?bank.size()-1-h.rank:h.rank),"Q20 rank not storage ordinal");
            V c{};
            for (int j=0;j<h.pick.rec.n;++j) c=c+p[h.pick.rec.k[j]]*h.pick.rec.w[j];
            need(h.p==mc::as_point(c)&&dot(c-y[t]*20,c-y[t]*20)==h.pick.d,"Q20 hit coordinate");
            if (const auto z=mc::pure0_identity(p,y[t])) {
                need(mc::same(*z,line),"Q20 pure0 identity"); ++identities;
            }
            const auto& r=h.pick.rec;
            hits<<"HIT "<<name<<' '<<t<<' '<<h.pick.d<<' '<<h.rank<<' '<<h.ordinal<<' '
                <<h.p[0]<<' '<<h.p[1]<<' '<<h.p[2]<<' '<<r.n;
            for (int j=0;j<r.n;++j) hits<<' '<<r.k[j]<<' '<<r.w[j];
            hits<<'\n';
        }
        std::cout<<"GROUP "<<name<<' '<<K<<' '<<H<<' '<<reverse<<' '<<bank.size()<<' '
                 <<bank_work.generated<<' '<<bank_work.build_units<<' '<<bank_work.query_units<<' '
                 <<bank_work.started<<' '<<bank_work.complete<<' '
                 <<line_work.ticks[Setup]<<' '<<line_work.ticks[Mix]<<' '
                 <<line_count.lines<<' '<<line_count.candidates<<' '<<identities<<'\n'
                 <<hits.str();
    }
    std::string extra;
    need(!(std::cin>>extra),"excess artificial cases");
    return 0;
}

struct Trial {
    std::string reason="not-complete";
    const Finished* chosen=nullptr;
    std::optional<Finished> candidate;
    mc::Work work;
    int drawn=0,cap_O=-1;
};
Trial compute(const std::vector<V>& p,const std::vector<V>& y,int T,const Finished& old,
              mc::Stop& stop) {
    Trial out;
    out.chosen=&old;
    mc::Exact3 bank;
    const auto prep=bank.rebuild(p,out.work,stop);
    if (prep!=mc::Status::ok) {
        out.reason=prep==mc::Status::stopped?"stopped-build":"other-build"; return out;
    }
    std::vector<Recipe> tape;
    tape.reserve(y.size());
    for (int j=0;j<int(y.size());++j) {
        const auto h=bank.one(y[j],out.work,stop,j);
        if (h.status!=mc::Status::ok) {
            out.reason=h.status==mc::Status::stopped?"stopped-query":"other-query"; return out;
        }
        need(bool(h.hit),"Q20 complete query lacks answer");
        tape.push_back(h.hit->pick.rec);
    }
    Budget draw_work;
    try {
        if (stop.here(CutEdge::draw,0,0)) {
            out.reason="stopped-draw"; return out;
        }
        Pool trial(int(p.size()),int(y.size()),T,MaxLanes,draw_work,0);
        for (int j=0;j<int(y.size());++j) {
            if (j>0&&stop.here(CutEdge::draw,U64(j),j)) {
                out.reason="stopped-draw"; return out;
            }
            trial.one(tape[j]); ++out.drawn;
        }
        Finished complete=trial.finish();
        q20fourfixed::check_exact(q20fourfixed::full_foot(tape,int(p.size())),complete,T);
        if (stop.here(CutEdge::publish,1)) {
            out.reason="stopped-publish"; return out;  // Already serialized privately.
        }
        out.candidate.emplace(std::move(complete));
        out.reason="complete";
    } catch (const Unavailable& e) {
        out.cap_O=draw_work.cap.ops;
        out.reason=e.reason;
    }
    return out;
}
void show(std::string_view label,const Trial& s) {
    const Finished& x=s.candidate?*s.candidate:*s.chosen;
    std::cout<<"BOARD "<<label<<' '<<s.reason<<' '<<x.H<<' '<<x.V<<' '<<x.O<<' '
             <<s.work.generated<<' '<<s.work.complete<<' '<<s.drawn<<' '<<s.cap_O<<'\n'
             <<x.bytes<<"END "<<label<<'\n';
}
int safety() {
    const std::vector<V> p={{0,0,0},{100000,0,0},{0,100000,0},{0,0,100000}};
    const std::vector<V> y={{50000,35000,0},{30000,50000,0},{65000,0,25000},
                            {5000,45000,0},{0,0,100000},{50000,30000,0}};
    constexpr int T=1000;
    const int H=int(y.size()),cap=2*H;
    const auto old_tape=direct_tape(p,y);
    Budget old_work; Counts line_count;
    const auto old=render(old_tape,int(p.size()),T,MaxLanes,old_work);
    q20fourfixed::check_exact(q20fourfixed::full_foot(old_tape,int(p.size())),old,cap);
    const auto near=nearest_tape(p,y,20,old_work,line_count);
    const auto reference=render(near,int(p.size()),T,MaxLanes,old_work);
    need(reference.O>cap&&old.O==cap&&old.bytes!=reference.bytes,"Q20 nontrivial old keep fixture");

    mc::Stop none;
    mc::Exact3 stable;
    mc::Work state;
    need(stable.rebuild(p,state,none)==mc::Status::ok,"Q20 initial publish");
    const auto old_hit=stable.one(y[0],state,none,0);
    auto alt=p;alt.push_back({50000,35000,0});
    mc::Stop rebuild_stop{CutEdge::index_publish,0,-1};
    need(stable.rebuild(alt,state,rebuild_stop)==mc::Status::stopped&&rebuild_stop.tripped,
         "Q20 synthetic rebuild stop");
    mc::Stop negative{CutEdge::none};
    alt[0].x=-1;
    need(stable.rebuild(alt,state,negative)==mc::Status::coordinate_out_of_range,"Q20 invalid coordinates");
    const auto kept=stable.one(y[0],state,none,0);
    need(old_hit.hit&&kept.hit&&mc::same(old_hit.hit->pick,kept.hit->pick)&&
         old_hit.hit->rank==kept.hit->rank&&stable.size()==mc::count(int(p.size()))&&
         stable.color_count==int(p.size()),"Q20 previous index and payload must stay paired");
    mc::Stop query_stop{CutEdge::query_done,0,0};
    const auto cut=stable.one(y[0],state,query_stop,0);
    need(cut.status==mc::Status::stopped&&!cut.hit,"Q20 stopped query returns no answer");
    const auto again=stable.one(y[0],state,none,0);
    need(again.hit&&mc::same(again.hit->pick,kept.hit->pick),"Q20 stopped query changed index");

    struct Scenario {
        const char* name; mc::Stop control; const char* reason;
        int actual_T,completed,drawn;
    };
    const std::vector<Scenario> keys={
        {"start",{CutEdge::index_start,0,-1},"stopped-build",T,0,0},
        {"bank",{CutEdge::enumerate,256,-1},"stopped-build",T,0,0},
        {"scatter",{CutEdge::index_scatter,1,-1},"stopped-build",T,0,0},
        {"replace",{CutEdge::index_publish,0,-1},"stopped-build",T,0,0},
        {"query_partial",{CutEdge::query_node,0,2},"stopped-query",T,2,0},
        {"query_end",{CutEdge::query_done,0,H-1},"stopped-query",T,H-1,0},
        {"draw_start",{CutEdge::draw,0,0},"stopped-draw",T,H,0},
        {"draw_partial",{CutEdge::draw,2,2},"stopped-draw",T,H,2},
        {"buffered",{CutEdge::publish,1,-1},"stopped-publish",T,H,H},
        {"hard_cap",{CutEdge::none},"operation_cap",cap,H,-1},
        {"ok",{CutEdge::none},"complete",T,H,H},
    };
    for (const auto& x:keys) {
        auto c=x.control;
        const auto s=compute(p,y,x.actual_T,old,c);
        const bool want=x.control.edge!=CutEdge::none;
        need(c.tripped==want&&s.reason==x.reason&&s.work.complete==U64(x.completed)&&
             (x.drawn<0||s.drawn==x.drawn),"Q20 synthetic cancellation stages");
        if (s.candidate) {
            need(std::string_view(x.name)=="ok"&&s.candidate->bytes==reference.bytes&&
                 s.candidate->O==reference.O,"Q20 exact physical stream after complete search");
        } else {
            need(s.chosen==&old&&s.chosen->O<=x.actual_T,"Q20 keep caller completed old output");
            if (std::string_view(x.name)=="hard_cap") need(s.cap_O==cap,"Q20 first rejected op");
        }
        need(bool(s.candidate)==(s.reason=="complete"),"Q20 completion contract");
        show(x.name,s);
    }
    return 0;
}
}  // namespace q20mc_test

int main(int argc,char** argv) try {
    std::ios::sync_with_stdio(false); std::cin.tie(nullptr);
    q20pool::need(argc==2,"usage: q20-morton-artificial --compare|--safety");
    const std::string_view mode=argv[1];
    if (mode=="--compare") return q20mc_test::compare();
    if (mode=="--safety") return q20mc_test::safety();
    q20pool::need(false,"mode");
    return 2;
} catch (const std::exception& e) {
    std::cerr<<"Q20 MORTON ARTIFICIAL: "<<e.what()<<'\n'; return 2;
}
