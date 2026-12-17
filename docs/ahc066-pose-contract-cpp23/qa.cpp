#pragma GCC optimize("O3")
#include "pose_contract.hpp"
#include <functional>
#include <iostream>
#include <type_traits>

namespace pc=pose_contract;
namespace independent {
using Pose=std::tuple<int,int,int>; // row/col/compass, not core's indexed transition table
using Cell=std::pair<int,int>;
struct WallGrid {
    int h,w;
    std::set<std::pair<int,int>> shut;
    Pose pose_from_raw(int p) const { return {p/4/w,p/4%w,p%4}; }
    int pose_to_raw(Pose p) const {
        const auto [y,x,d]=p;
        return 4*(y*w+x)+d;
    }
    Pose move(Pose p,std::string_view word) const {
        auto [r,c,d]=p;
        for (const char op : word) {
            if (op=='L') d=d==0?3:d-1;
            else if (op=='R') d=d==3?0:d+1;
            else if (op=='F') {
                int y=r,x=c;
                switch(d) {
                    case 0: ++x; break;
                    case 1: ++y; break;
                    case 2: --x; break;
                    case 3: --y; break;
                    default: throw std::logic_error("reference direction");
                }
                if (y<0 || y>=h || x<0 || x>=w) continue;
                int a=r*w+c,b=y*w+x;
                if (b<a) std::swap(a,b);
                if (!shut.contains({a,b})) { r=y; c=x; }
            } else throw std::logic_error("reference nonmovement");
        }
        return {r,c,d};
    }
};
struct Readback {
    bool printed_over=false,cut=false,open=false,solved=false;
    int expanded=0,hand=-1;
    Pose end;
    std::vector<std::tuple<Cell,int,int>> swaps;
    std::vector<std::pair<Pose,Pose>> plays;
    std::map<Cell,int> balls;
};
Readback run(const WallGrid& grid,const pc::Scenario& scene,std::string_view printed) {
    Readback out;
    out.end=grid.pose_from_raw(scene.start);
    for (std::size_t i=0;i<scene.balls.size();++i)
        out.balls.emplace(Cell{scene.balls[i]/grid.w,scene.balls[i]%grid.w},static_cast<int>(i));
    if (printed.size()>static_cast<std::size_t>(scene.T)) { out.printed_over=true; return out; }
    std::string last_complete;
    std::optional<std::string> pending;
    const auto execute=[&](std::string_view ops) {
        for (const auto op : ops) {
            if (out.expanded==scene.T) { out.cut=true; return; }
            ++out.expanded;
            if (op=='S') {
                const auto [r,c,d]=out.end;
                (void)d;
                const Cell xy{r,c};
                const auto old_cell=out.balls.find(xy);
                const int taken=old_cell==out.balls.end()?-1:old_cell->second;
                if (old_cell!=out.balls.end()) out.balls.erase(old_cell);
                if (out.hand>=0) out.balls.emplace(xy,out.hand);
                out.swaps.emplace_back(xy,out.hand,taken);
                out.hand=taken;
            } else {
                out.end=grid.move(out.end,std::string_view(&op,1));
            }
            if (pending) pending->push_back(op);
        }
    };
    for (const char command : printed) {
        if (command=='M') {
            if (!pending) pending=std::string();
            else { last_complete=*pending; pending.reset(); }
        } else if (command=='P') {
            const auto origin=out.end;
            execute(last_complete); // never the pending recording
            out.plays.emplace_back(origin,out.end);
        } else execute(std::string_view(&command,1));
        if (out.cut) break;
    }
    out.open=pending.has_value();
    out.solved=out.hand==-1;
    for (std::size_t i=0;i<scene.baskets.size();++i) {
        const auto it=out.balls.find(Cell{scene.baskets[i]/grid.w,scene.baskets[i]%grid.w});
        out.solved=out.solved && it!=out.balls.end() && it->second==static_cast<int>(i);
    }
    return out;
}
std::vector<std::string> words(std::string_view alphabet,std::size_t max_depth) {
    std::vector<std::string> all{""};
    std::vector<std::string> layer{""};
    for (std::size_t len=1;len<=max_depth;++len) {
        std::vector<std::string> next;
        for (const auto& p : layer)
            for (const char a : alphabet) next.push_back(p+a);
        all.insert(all.end(),next.begin(),next.end());
        layer.swap(next);
    }
    return all;
}
struct BrutePath { std::string tape; std::size_t expanded; };
std::optional<BrutePath> path(const WallGrid& g,Pose start,Pose end,std::string_view macro,
                              std::size_t keys,std::size_t budget,const std::vector<std::string>& universe) {
    std::optional<BrutePath> best;
    // Test all words independently. The sequence already orders equal-length ties as F/L/R/P.
    for (const auto& move : universe) {
        if (move.size()>keys || (best && move.size()>best->tape.size())) break;
        std::string expanded;
        for (const char op : move) {
            if (op=='P') expanded.append(macro);
            else expanded.push_back(op);
        }
        if (expanded.size()>budget || (best && expanded.size()>=best->expanded)) continue;
        if (g.move(start,expanded)==end) best=BrutePath{move,expanded.size()};
    }
    return best;
}
} // namespace independent

void must(bool ok,std::string_view why) { if (!ok) throw std::runtime_error(std::string(why)); }
constexpr int E=0,S=1,W=2,N=3;
constexpr int pos(int width,int y,int x,int dir) { return 4*(width*y+x)+dir; }

independent::Readback cross(const independent::WallGrid& ref,const pc::Board& b,const pc::Scenario& scene,
                           std::string_view tape,pc::Stop stop) {
    const auto r=independent::run(ref,scene,tape);
    const auto o=pc::replay(b,scene,tape,{});
    must(o.stop==stop,"exact expected replay stop");
    if (stop==pc::Stop::printed) {
        must(r.printed_over,"independent printed cap");
        return r;
    }
    must(r.cut==(stop==pc::Stop::truncated),"independent expansion cap");
    if (stop==pc::Stop::open_recording) must(r.open,"independent open recording");
    must(static_cast<std::size_t>(r.expanded)==o.expanded&&r.hand==o.hand&&ref.pose_to_raw(r.end)==o.end,
         "independent basics/hand/end");
    must(r.plays.size()==o.plays.size()&&r.swaps.size()==o.swaps.size(),"independent ledger size");
    for (std::size_t i=0;i<r.plays.size();++i)
        must(ref.pose_to_raw(r.plays[i].first)==o.plays[i].before&&ref.pose_to_raw(r.plays[i].second)==o.plays[i].after,
             "independent P endpoints");
    for (std::size_t i=0;i<r.swaps.size();++i) {
        const auto& [cell,on_before,on_after]=r.swaps[i];
        must(cell.first*ref.w+cell.second==o.swaps[i].cell&&on_before==o.swaps[i].hand_before&&on_after==o.swaps[i].hand_after,
             "independent S effects");
    }
    for (int i=0;i<ref.h*ref.w;++i) {
        const auto j=r.balls.find({i/ref.w,i%ref.w});
        must(o.board_balls[static_cast<std::size_t>(i)]==(j==r.balls.end()?-1:j->second),"independent inventory");
    }
    if (stop==pc::Stop::clean) must(r.solved==o.solved,"independent delivery");
    return r;
}

std::pair<std::size_t,std::size_t> corpus() {
    using namespace independent;
    const std::vector<WallGrid> grids{{2,2,{}},{2,2,{{0,1}}},{2,2,{{0,2}}},{2,2,{{1,3}}},{2,2,{{2,3}}}};
    const std::array<Pose,4> poses{Pose{0,0,E},Pose{0,1,W},Pose{1,1,N},Pose{1,0,S}};
    const std::vector<std::vector<std::size_t>> shape{{0},{1},{0,2},{1,3},{0,1},{0,1,2},{1,2,3}};
    const auto opts=words("FLR",4), moves=words("FLRP",4);
    std::size_t shortens=0, routes=0;
    for (const auto& board : grids) {
        const pc::Board b(board.h,board.w,board.shut);
        for (const auto& ids : shape) {
            std::vector<Pose> origins;
            for (const auto i : ids) origins.push_back(poses[i]);
            std::vector<std::vector<Pose>> endpoints;
            std::map<std::vector<Pose>,std::string> brute;
            for (const auto& word : opts) {
                std::vector<Pose> endpoints_here;
                for (const auto& p : origins) endpoints_here.push_back(board.move(p,word));
                brute.try_emplace(endpoints_here,word);
                endpoints.push_back(std::move(endpoints_here));
            }
            for (std::size_t i=0;i<opts.size();++i) {
                std::vector<pc::Row> obs;
                for (std::size_t j=0;j<origins.size();++j)
                    obs.push_back({board.pose_to_raw(origins[j]),board.pose_to_raw(endpoints[i][j])});
                const std::string& expected=brute.at(endpoints[i]);
                const auto got=pc::prove(b,obs,opts[i],{});
                if (expected.size()<opts[i].size()) {
                    must(got.status==pc::Search::found&&got.word==expected,"CEGIS vs exhaustive lex shortest");
                } else {
                    must(got.status==pc::Search::no_shorter,"CEGIS vs exhaustive exact no-shorter");
                }
                ++shortens;
            }
        }
        pc::GlobalAtlas atlas(b);
        for (const auto word : {"","FF","FLF"}) {
            const auto id=atlas.intern(word,{});
            must(id.has_value(),"atlas build");
            for (const auto& from : poses)
                for (int dst=0;dst<16;++dst)
                    for (std::size_t ee=0;ee<=4;++ee) {
                        const auto expected=path(board,from,board.pose_from_raw(dst),word,4,ee,moves);
                        const auto got=pc::route(b,atlas.get(*id),board.pose_to_raw(from),dst,4,ee,{});
                        if (expected) {
                            must(got.status==pc::Search::found&&got.word==expected->tape&&got.expanded==expected->expanded,
                                 "route vs exhaustive (keys, basics, lex)");
                        } else must(got.status==pc::Search::no_shorter,"route exact infeasibility");
                        ++routes;
                    }
        }
    }
    return {shortens,routes};
}

void counterexample_and_caches() {
    using namespace independent;
    const WallGrid ref{3,3,{{0,1},{4,5}}};
    const pc::Board b(ref.h,ref.w,ref.shut);
    const std::vector<Pose> starts{{0,0,E},{0,0,W},{0,1,E}};
    const auto rows=[&](std::string_view word) {
        std::vector<pc::Row> o;
        for (const auto& p : starts) o.push_back({ref.pose_to_raw(p),ref.pose_to_raw(ref.move(p,word))});
        return o;
    };
    const auto small=pc::prove(b,rows("FFRR"),"FFRR",{});
    must(small.tested==std::vector<std::string>{"LL","FLL"}&&small.word=="FLL"&&
         small.added_indices==std::vector<std::size_t>{2},"FFRR refinement");
    const auto long_old=pc::prove(b,rows("LFRFL"),"LFRFL",{});
    must(long_old.tested==std::vector<std::string>{"LF","FLF"}&&long_old.word=="FLF"&&
         long_old.added_indices==std::vector<std::size_t>{2},"LFRFL refinement");
    std::set<std::string> deletions;
    constexpr std::string_view literal="LFRFL";
    for (unsigned mask=0;mask<31;++mask) {
        std::string a;
        for (unsigned i=0;i<5;++i) if ((mask>>i)&1U) a.push_back(literal[i]);
        deletions.insert(a);
    }
    for (const auto& a : deletions) must(rows(a)!=rows(literal),"nondeletion witness");
    must(deletions.size()==26,"deletion enumeration cardinality");
    pc::GlobalAtlas full(b), unrelated(b);
    const auto old=full.intern(literal,{}), alt=full.intern("FLF",{}),
               ll=full.intern("LL",{}), rr=full.intern("RR",{}),
               l=full.intern("L",{}), rrr=full.intern("RRR",{});
    must(old&&alt&&ll&&rr&&l&&rrr,"global map construction");
    const auto outside=static_cast<std::size_t>(pos(3,0,0,S));
    must(*old!=*alt&&full.get(*old).end[outside]!=full.get(*alt).end[outside],"scope never aliases a different global map");
    const auto verify_table=[&](pc::GlobalId id,std::string_view word) {
        for (std::size_t p=0;p<b.next.size();++p)
            must(full.get(id).end[p]==ref.pose_to_raw(ref.move(ref.pose_from_raw(static_cast<int>(p)),word)),
                 "global exact full mapping");
    };
    verify_table(*old,literal); verify_table(*alt,"FLF");
    must(*ll==*rr,"equal map and expanded length dedup");
    must(*l!=*rrr&&full.get(*l).end==full.get(*rrr).end&&full.get(*l).expanded!=full.get(*rrr).expanded,
         "expanded charge part of identity");
    const auto bad=unrelated.intern("FLF",{});
    must(bad.has_value(),"foreign map");
    bool caught=false;
    try { (void)full.get(*bad); } catch (const std::invalid_argument&) { caught=true; }
    must(caught,"cross-atlas id refused");
    const pc::Board other(3,3);
    must(pc::route(other,full.get(*alt),0,4,1,3,{}).status==pc::Search::unresolved,
         "different wall context cannot use even equal-size atlas");
    static_assert(!std::is_convertible_v<pc::Proof,pc::GlobalId>);
    std::cout<<"3x3: FFRR -> LL !third -> FLL; LFRFL -> LF !third -> FLF; rejected deletions="<<deletions.size()
             <<"; global identity=separate; foreign cache=refused\n";
}

std::string prefix(std::string_view word) { return "FFFM"+std::string(word)+"MRFRFRRPRFRFFRRPRFRFFFRRS"; }
std::string nested(std::string_view word) { return "FFFM"+std::string(word)+"MRFRFRRMPMRFFRFFFRRP"; }

void live_leg_and_rollback() {
    using namespace independent;
    using pc::Decision;
    using pc::Search;
    using pc::Stop;
    const independent::WallGrid ref{4,4,{}};
    const pc::Board b(4,4);
    const pc::Scenario s{0,37,{12},{14}};
    const std::string old=prefix("FFF")+"FFS";
    const std::string expected_fixed=prefix("FF")+"FFS";
    const std::string expected_new=prefix("FF")+"PS";
    pc::Experiment engine(b);
    const auto f=engine.substitute(s,old,0);
    const auto p=engine.substitute_and_reroute(s,old,0,old.size()-3,old.size()-1);
    must(f.decision==Decision::improved&&f.tape==expected_fixed&&f.occurrences==3&&f.inputs==3&&
         f.proof.tested==std::vector<std::string>{"F","FF"}&&f.proof.added_indices==std::vector<std::size_t>{2},
         "actual registration and P trace contract");
    must(p.decision==Decision::improved&&p.tape==expected_new&&p.cache_hit&&p.novel_plays==1&&p.changed_new_edges==1&&
         p.path.word=="P"&&p.path.expanded==2,"fresh route really uses new P edge");
    const auto a0=cross(ref,b,s,old,Stop::clean),
               a1=cross(ref,b,s,f.tape,Stop::clean),
               a2=cross(ref,b,s,p.tape,Stop::clean);
    must(a0.solved&&a1.solved&&a2.solved&&a0.swaps==a1.swaps&&a0.swaps==a2.swaps&&
         a2.swaps==std::vector<std::tuple<Cell,int,int>>{{{3,0},-1,0},{{3,2},0,-1}},"delivery actual inventory equivalence");
    must(old.size()==35&&a0.expanded==37&&f.tape.size()==34&&a1.expanded==34&&
         p.tape.size()==33&&a2.expanded==34,"35/37 -> 34/34 -> 33/34");
    const auto x0=pc::replay(b,s,old,{});
    const auto x1=pc::replay(b,s,f.tape,{});
    const auto x2=pc::replay(b,s,p.tape,{});
    must(x0.executed_by_literal_epoch.at(0)==9&&x1.executed_by_literal_epoch.at(0)==6&&
         x2.executed_by_literal_epoch.at(0)==8,"all executed copies incl new P");
    const pc::Scenario roomy{0,38,{12},{14}};
    const auto fresh_cap=engine.substitute(roomy,old,0);
    const auto fresh_raw=engine.substitute(s,"P"+old,0);
    must(engine.scoped_size()==3&&fresh_cap.decision==Decision::improved&&!fresh_cap.cache_hit&&
         fresh_raw.decision==Decision::improved&&!fresh_raw.cache_hit,"different T/raw bytes invalidate cache");
    pc::Experiment another_board(pc::Board(4,4,{{1,2}}));
    auto different=another_board.substitute(s,old,0);
    must(!different.cache_hit,"no scope cache leaks across boards");

    const auto bad=prefix("FFF")+"PS";
    const auto capped=cross(ref,b,s,bad,Stop::truncated), wrong=cross(ref,b,roomy,bad,Stop::clean);
    must(capped.swaps.size()==1&&!capped.solved&&wrong.swaps.size()==2&&!wrong.solved&&
         std::get<0>(wrong.swaps[1])==Cell{3,3},"old P substitution: cutoff vs wrong basket");
    must(pc::select(b,s,old,bad,{})==Decision::replay_rejected&&
         pc::select(b,roomy,old,bad,{})==Decision::replay_rejected,"bad candidate never improves");
    auto thin=s; thin.T=34;
    (void)cross(ref,b,thin,old,Stop::printed);
    thin.T=36;
    (void)cross(ref,b,thin,old,Stop::truncated);
    const auto illegal_parent=engine.substitute(thin,old,0);
    must(illegal_parent.decision==Decision::incumbent_invalid&&illegal_parent.tape==old,"truncated source remains untouched");
    (void)cross(ref,b,roomy,"P"+old+"M",Stop::open_recording);

    const pc::Scenario as{0,60,{},{}};
    const auto n0=cross(ref,b,as,nested("FFF"),Stop::clean), n1=cross(ref,b,as,nested("FF"),Stop::clean);
    must(n0.plays.size()==2&&n1.plays.size()==2&&n0.plays[0]==n1.plays[0]&&n0.plays[1]!=n1.plays[1],
         "descendant replay escapes direct-play scope");
    const auto anc=engine.substitute(as,nested("FFF"),0);
    const auto inheriting=engine.substitute(as,nested("FFF"),1);
    must(anc.decision==Decision::contract_refused&&anc.collect_status==pc::Collect::inherited&&anc.tape==nested("FFF")&&
         inheriting.decision==Decision::contract_refused&&inheriting.collect_status==pc::Collect::not_literal,
         "refuse ancestors and nonliteral descendants");
    const auto empirical_n0=pc::replay(b,as,nested("FFF"),{}), empirical_n1=pc::replay(b,as,nested("FF"),{});
    must(empirical_n0.executed_by_literal_epoch.at(0)==9&&empirical_n1.executed_by_literal_epoch.at(0)==6,
         "ancestor provenance executed by descendent P");
    must(engine.substitute(as,"MFM",0).collect_status==pc::Collect::not_played,"literal unused");
    must(engine.substitute(as,"MSMP",0).collect_status==pc::Collect::not_literal,"swap can never use displacement proof");
    const auto never_shorter=engine.substitute(as,"MFMP",0);
    must(never_shorter.decision==Decision::no_shorter&&never_shorter.tape=="MFMP","no shortcut retains exact old bytes");
    const auto duplicated=engine.substitute(as,"FFFMFFFMPP",0);
    must(duplicated.decision==Decision::improved&&duplicated.proof.word.empty()&&duplicated.inputs==1&&
         duplicated.occurrences==3&&duplicated.tape=="FFFMMPP","empty word and occurrences are not unique origins");
    const auto dup_core=pc::replay(b,as,duplicated.tape,{});
    const auto dup_read=cross(ref,b,as,duplicated.tape,Stop::clean);
    must(dup_core.expanded==3&&dup_read.expanded==3,"empty P appends no basics");

    const pc::Scenario tie_scene{0,30,{2},{3}};
    const std::string tie_old="FFFMFFFMLLFLLSPS", tie_alt="FFFMFFFMLLFLLSFS";
    const auto t0=cross(ref,b,tie_scene,tie_old,Stop::clean),t1=cross(ref,b,tie_scene,tie_alt,Stop::clean);
    must(t0.solved&&t1.solved&&t0.swaps==t1.swaps&&t0.expanded>t1.expanded&&tie_old.size()==tie_alt.size()&&
         pc::select(b,tie_scene,tie_old,tie_alt,{})==Decision::tied_or_worse,"same printed score keeps old despite E gain");
    const auto no_leg_gain=engine.substitute_and_reroute(s,old,0,8,9);
    must(no_leg_gain.decision==Decision::tied_or_worse&&no_leg_gain.path.word=="R"&&no_leg_gain.tape==old,
         "a tied reroute returns canonical incumbent rather than silently taking fixed arm");
    const auto bad_leg=engine.substitute_and_reroute(s,old,0,old.size()-3,old.size());
    must(bad_leg.decision==Decision::replay_rejected&&bad_leg.tape==old,"reject a leg containing S");
    pc::GlobalAtlas limit_atlas(b);
    const auto raw_id=limit_atlas.intern("FFF",{});
    must(raw_id.has_value(),"T route fixture");
    const pc::GlobalMap& raw=limit_atlas.get(*raw_id);
    const auto tight=pc::route(b,raw,pos(4,0,1,E),pos(4,0,3,E),2,2,{});
    const auto wider=pc::route(b,raw,pos(4,0,1,E),pos(4,0,3,E),2,3,{});
    must(tight.status==Search::found&&tight.word=="FF"&&tight.expanded==2&&
         wider.status==Search::found&&wider.word=="P"&&wider.expanded==3,"shortest printed forced to respect E cap");

    std::size_t caps=0;
    const auto bounded_fixed=[&](pc::Limits cap,Decision expected) {
        pc::Experiment exp(b,cap);
        const auto ret=exp.substitute(s,old,0);
        must(ret.decision==expected&&ret.tape==old&&exp.scoped_size()==0,
             "bounded substitute preserves exact old and does not publish partial scope");
        ++caps;
        return ret;
    };
    pc::Limits cap;
    cap.rounds=1;
    const auto pending=bounded_fixed(cap,Decision::unresolved);
    must(pending.proof.tested==std::vector<std::string>{"F"}&&pending.proof.added_indices==std::vector<std::size_t>{2},
         "round cap stops after counterexample, does not accept pair-only answer");
    cap={}; cap.search_states=1; bounded_fixed(cap,Decision::unresolved);
    cap={}; cap.search_pops=0; bounded_fixed(cap,Decision::unresolved);
    cap={}; cap.max_word=2; bounded_fixed(cap,Decision::unresolved);
    cap={}; cap.buttons=34; bounded_fixed(cap,Decision::incumbent_invalid);
    cap={}; cap.basic_steps=36; bounded_fixed(cap,Decision::incumbent_invalid);
    const auto bounded_leg=[&](pc::Limits l) {
        pc::Experiment exp(b,l);
        const auto ret=exp.substitute_and_reroute(s,old,0,old.size()-3,old.size()-1);
        must(ret.decision==Decision::unresolved&&ret.tape==old,"bounded reroute retains canonical incumbent");
        ++caps;
    };
    cap={}; cap.route_pops=0; bounded_leg(cap);
    cap={}; cap.route_states=1; bounded_leg(cap);
    cap={}; cap.memo_entries=1; bounded_leg(cap); // cannot install both exact atlas mappings
    std::cout<<"4x4: old "<<old.size()<<'/'<<a0.expanded<<", fixed "<<f.tape.size()<<'/'<<a1.expanded
             <<", route "<<p.tape.size()<<'/'<<a2.expanded<<"; new P="<<p.novel_plays<<", changed edges="<<p.changed_new_edges<<'\n';
    std::cout<<"ancestor rejected; cutoff T37 / wrong basket T38; tied print E "<<t0.expanded<<" -> "<<t1.expanded
             <<" held old; limit fallbacks="<<caps<<"; scope misses on T/raw/other board\n";
}

std::array<std::size_t,3> grammar_corpus() {
    using namespace independent;
    const WallGrid ref{2,2,{{0,1}}};
    const pc::Board b(ref.h,ref.w,ref.shut);
    const auto tables=words("FLRSMP",5);
    std::array<std::size_t,3> count{};
    for (const auto& tape : tables) {
        for (const int slack : {0,3}) {
            const pc::Scenario s{0,static_cast<int>(tape.size())+slack,{0,3},{1,2}};
            const auto a=run(ref,s,tape);
            const auto st=a.cut?pc::Stop::truncated:a.open?pc::Stop::open_recording:pc::Stop::clean;
            (void)cross(ref,b,s,tape,st);
            ++count[a.cut?2U:a.open?1U:0U];
        }
    }
    return count;
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    try {
        counterexample_and_caches();
        live_leg_and_rollback();
        const auto [n1,n2]=corpus();
        const auto states=grammar_corpus();
        must(n1==4235&&n2==4800&&states[0]+states[1]+states[2]==18662,
             "no fixture omitted");
        std::cout<<"independent: CEGIS="<<n1<<" constrained routes="<<n2
                 <<" M/P/S replays="<<states[0]+states[1]+states[2]<<" (clean="<<states[0]
                 <<", open="<<states[1]<<", cut="<<states[2]<<")\n";
        std::cout<<"Synthetic only. No solver integration, official scoring, or timing.\n";
    } catch (const std::exception& err) {
        std::cerr<<"QA failed: "<<err.what()<<'\n';
        return 1;
    }
}

