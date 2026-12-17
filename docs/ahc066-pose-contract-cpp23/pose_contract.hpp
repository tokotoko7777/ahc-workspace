#ifndef POSE_CONTRACT_HPP
#define POSE_CONTRACT_HPP
// Synthetic AHC066 prototype. Rules: https://atcoder.jp/contests/ahc066/tasks/ahc066_a
#include <algorithm>
#include <array>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <queue>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace pose_contract {
using Pose = int;
constexpr std::string_view MOVES = "FLR";
constexpr std::string_view ROUTE_MOVES = "FLRP";

struct Board {
    const int height, width;
    const std::set<std::pair<int, int>> walls;
    const std::vector<std::array<Pose, 3>> next;

    Board(int h, int w, std::set<std::pair<int, int>> e = {})
        : height(h), width(w), walls(std::move(e)), next(make_table(h, w, walls)) {}
    int cells() const { return height * width; }
    bool valid(Pose p) const { return p >= 0 && p < 4 * cells(); }
    Pose walk(Pose at, std::string_view word) const {
        if (!valid(at)) throw std::invalid_argument("pose");
        for (const char c : word) {
            const auto op = MOVES.find(c);
            if (op == MOVES.npos) throw std::invalid_argument("word");
            at = next[static_cast<std::size_t>(at)][op];
        }
        return at;
    }
private:
    static std::vector<std::array<Pose, 3>> make_table(
            int h, int w, const std::set<std::pair<int, int>>& barriers) {
        if (h < 1 || w < 1 || h > 20 || w > 20) throw std::invalid_argument("board");
        for (const auto& [a, b] : barriers) {
            if (a < 0 || a >= b || b >= h * w ||
                !((b - a == 1 && a / w == b / w) || b - a == w))
                throw std::invalid_argument("wall");
        }
        constexpr int dr[] = {0,1,0,-1};
        constexpr int dc[] = {1,0,-1,0};
        std::vector<std::array<Pose, 3>> out(static_cast<std::size_t>(4 * h * w));
        for (Pose p = 0; p < 4 * h * w; ++p) {
            const int cell = p / 4;
            const int dir = p % 4;
            const int r = cell / w + dr[dir], c = cell % w + dc[dir];
            Pose f = p;
            if (r >= 0 && c >= 0 && r < h && c < w) {
                const int to = r*w+c;
                if (!barriers.contains({std::min(cell,to),std::max(cell,to)})) f=4*to+dir;
            }
            out[static_cast<std::size_t>(p)] = {f, 4*cell+(dir+3)%4, 4*cell+(dir+1)%4};
        }
        return out;
    }
};

struct Scenario {
    Pose start = 0;
    int T = 0;
    std::vector<int> balls, baskets;  // Cell index, ordered by ball ID.
    auto operator<=>(const Scenario&) const = default;
};
struct Limits {
    std::size_t buttons = 1024;
    std::size_t basic_steps = 4096;
    std::size_t max_word = 32;
    std::size_t rounds = 6;
    std::size_t search_pops = 50000;
    std::size_t search_states = 50000; // Total discoveries across all refinements.
    std::size_t route_pops = 8192;
    std::size_t route_states = 8192;
    std::size_t memo_entries = 64; // Per cache; no re-use outside the board context.
};

enum class Stop { clean, invalid, printed, truncated, work, open_recording };
struct Snapshot {
    Pose at = 0;
    std::size_t expanded = 0;
    int active = -1, completed = -1;
};
struct Swap {
    int cell = 0, hand_before = -1, hand_after = -1;
    auto operator<=>(const Swap&) const = default;
};
struct Play {
    std::size_t button = 0;
    int source = -1, recording = -1;
    Pose before = 0, after = 0;
    bool complete = false;
};
struct Epoch {
    std::size_t open = 0, close = 0;
    Pose registration = 0;
    std::string word;
    bool body_has_swap = false, body_has_play = false, inherited_elsewhere = false;
};
struct Replay {
    Stop stop = Stop::invalid;
    bool solved = false;
    std::size_t expanded = 0;
    Pose end = 0;
    int hand = -1;
    std::vector<int> board_balls;
    std::vector<Swap> swaps;
    std::vector<Play> plays;
    std::vector<Epoch> epochs;
    std::vector<Snapshot> before; // Full execution only: size A + 1 (terminal snapshot).
    std::vector<std::size_t> executed_by_literal_epoch;
};

inline Replay replay(const Board& b, const Scenario& sc, std::string_view tape, const Limits& lim) {
    Replay out;
    out.end = sc.start;
    if (sc.T < 0 || !b.valid(sc.start) || sc.balls.size() != sc.baskets.size() ||
        sc.balls.size() > static_cast<std::size_t>(b.cells())) return out;
    if (tape.size() > static_cast<std::size_t>(sc.T)) { out.stop=Stop::printed; return out; }
    if (tape.size() > lim.buttons) { out.stop=Stop::work; return out; }
    if (tape.find_first_not_of("FLRSMP") != tape.npos) return out;
    out.board_balls.assign(static_cast<std::size_t>(b.cells()), -1);
    std::set<int> destinations;
    for (std::size_t i=0; i<sc.balls.size(); ++i) {
        const int src=sc.balls[i], dst=sc.baskets[i];
        if (src<0 || src>=b.cells() || dst<0 || dst>=b.cells() ||
            out.board_balls[static_cast<std::size_t>(src)]!=-1 || !destinations.insert(dst).second) return out;
        out.board_balls[static_cast<std::size_t>(src)]=static_cast<int>(i);
    }
    struct Atom { char op; int origin; };
    std::vector<Atom> stored, recording;
    int active=-1, completed=-1;
    const auto epoch = [&](int id) -> Epoch& { return out.epochs[static_cast<std::size_t>(id)]; };
    out.stop=Stop::clean;
    const auto basic = [&](Atom atom) -> bool {
        if (out.expanded == static_cast<std::size_t>(sc.T)) { out.stop=Stop::truncated; return false; }
        if (out.expanded == lim.basic_steps) { out.stop=Stop::work; return false; }
        if (atom.op=='S') {
            const int before_hand=out.hand;
            std::swap(out.hand,out.board_balls[static_cast<std::size_t>(out.end/4)]);
            out.swaps.push_back({out.end/4,before_hand,out.hand});
        } else out.end=b.next[static_cast<std::size_t>(out.end)][MOVES.find(atom.op)];
        ++out.expanded;
        if (atom.origin>=0) ++out.executed_by_literal_epoch[static_cast<std::size_t>(atom.origin)];
        if (active>=0) recording.push_back(atom);
        return true;
    };
    for (std::size_t i=0; i<tape.size(); ++i) {
        out.before.push_back({out.end,out.expanded,active,completed});
        const char op=tape[i];
        if (op=='M') {
            if (active<0) {
                active=static_cast<int>(out.epochs.size());
                out.epochs.push_back(Epoch{i,0,out.end,{},false,false,false});
                out.executed_by_literal_epoch.push_back(0);
                recording.clear();
            } else {
                epoch(active).close=i;
                completed=active;
                active=-1;
                stored.swap(recording);
            }
        } else if (op=='P') {
            const Pose begin=out.end;
            if (active>=0) {
                epoch(active).body_has_play=true;
                if (completed>=0) epoch(completed).inherited_elsewhere=true;
                for (const auto& atom : stored)
                    if (atom.origin>=0) epoch(atom.origin).inherited_elsewhere=true;
            }
            for (const auto& atom : stored) if (!basic(atom)) break;
            out.plays.push_back({i,completed,active,begin,out.end,out.stop==Stop::clean});
        } else {
            if (active>=0) {
                epoch(active).word.push_back(op);
                if (op=='S') epoch(active).body_has_swap=true;
            }
            basic({op,active});
        }
        if (out.stop!=Stop::clean) break;
    }
    if (out.stop==Stop::clean && active>=0) out.stop=Stop::open_recording;
    if (out.stop==Stop::clean) {
        out.before.push_back({out.end,out.expanded,active,completed});
        out.solved=out.hand<0;
        for (std::size_t i=0; i<sc.baskets.size(); ++i)
            out.solved=out.solved && out.board_balls[static_cast<std::size_t>(sc.baskets[i])]==static_cast<int>(i);
    }
    return out;
}

struct Row {
    Pose start = 0, end = 0;
    auto operator<=>(const Row&) const = default;
};
struct ContractKey {
    Scenario scenario;
    std::string canonical;
    int epoch = -1;
    std::string original;
    std::vector<Row> anchors; // Dedup, in chronological encounter order.
    auto operator<=>(const ContractKey&) const = default;
};
enum class Collect { ready, incumbent_not_complete, not_literal, inherited, not_played, work };
struct Contract {
    Collect status = Collect::incumbent_not_complete;
    ContractKey key;
    std::size_t begin = 0, end = 0, occurrences = 0;
};
inline Contract collect(const Scenario& scenario, std::string_view tape,
                        const Replay& trace, int id, const Limits& lim) {
    Contract c;
    if (trace.stop!=Stop::clean || !trace.solved || trace.before.size()!=tape.size()+1) return c;
    c.status=Collect::not_literal;
    if (id<0 || static_cast<std::size_t>(id)>=trace.epochs.size()) return c;
    const auto& e=trace.epochs[static_cast<std::size_t>(id)];
    if (e.body_has_swap || e.body_has_play || e.close<=e.open) return c;
    c.status=Collect::inherited;
    if (e.inherited_elsewhere) return c;
    c.status=Collect::work;
    if (e.word.size()>lim.max_word) return c;
    c.begin=e.open+1; c.end=e.close;
    c.occurrences=1; // registration executes the body too
    const Row reg{e.registration,trace.before[e.close].at};
    c.key={scenario,std::string(tape),id,e.word,{reg}};
    for (const auto& call : trace.plays) {
        if (call.source!=id) continue;
        if (!call.complete || call.recording>=0) return c;
        ++c.occurrences;
        const Row row{call.before,call.after};
        const auto found=std::find_if(c.key.anchors.begin(),c.key.anchors.end(),[&](Row x){return x.start==row.start;});
        if (found==c.key.anchors.end()) c.key.anchors.push_back(row);
        else if (found->end!=row.end) return c;
    }
    if (c.occurrences==1) { c.status=Collect::not_played; return c; }
    if (c.occurrences*e.word.size()!=trace.executed_by_literal_epoch[static_cast<std::size_t>(id)]) return c;
    c.status=Collect::ready;
    return c;
}

enum class Search { found, no_shorter, unresolved };
struct Proof {
    Search status = Search::unresolved;
    std::string word;
    std::vector<std::string> tested;
    std::vector<std::size_t> added_indices;
    std::size_t popped = 0, discovered = 0;
};
struct SearchBudget {
    std::size_t popped=0, discovered=0;
};
struct WordResult { Search status; std::string word; };
inline WordResult product_bfs(const Board& b, const std::vector<Row>& obs,
                              std::size_t depth_limit, const Limits& lim, SearchBudget& cnt) {
    if (obs.empty() || cnt.discovered>=lim.search_states || cnt.popped>=lim.search_pops)
        return {Search::unresolved,{}};
    std::vector<Pose> start, end;
    for (const auto& a : obs) {
        if (!b.valid(a.start)||!b.valid(a.end)) return {Search::unresolved,{}};
        start.push_back(a.start); end.push_back(a.end);
    }
    struct Node { std::vector<Pose> poses; std::size_t parent, depth; char op; };
    std::vector<Node> queue{{start,0,0,0}};
    std::set<std::vector<Pose>> visited{start};
    ++cnt.discovered;
    for (std::size_t i=0; i<queue.size(); ++i) {
        if (cnt.popped>=lim.search_pops) return {Search::unresolved,{}};
        ++cnt.popped;
        const Node here=queue[i]; // queue growth may invalidate a reference
        if (here.poses==end) {
            std::string found;
            for (auto j=i; j!=0; j=queue[j].parent) found.push_back(queue[j].op);
            std::reverse(found.begin(),found.end());
            return {Search::found,found};
        }
        if (here.depth==depth_limit) continue;
        for (std::size_t a=0; a<MOVES.size(); ++a) {
            auto next=here.poses;
            for (auto& p : next) p=b.next[static_cast<std::size_t>(p)][a];
            if (visited.contains(next)) continue;
            if (cnt.discovered>=lim.search_states) return {Search::unresolved,{}};
            visited.insert(next);
            ++cnt.discovered;
            queue.push_back({std::move(next),i,here.depth+1,MOVES[a]});
        }
    }
    return {Search::no_shorter,{}};
}
inline Proof prove(const Board& b, const std::vector<Row>& anchors, std::string_view old, const Limits& lim) {
    Proof out;
    if (anchors.empty() || old.size()>lim.max_word || old.find_first_not_of(MOVES)!=old.npos) return out;
    for (const auto& a : anchors)
        if (!b.valid(a.start)||!b.valid(a.end)||b.walk(a.start,old)!=a.end) return out;
    if (old.empty()) { out.status=Search::no_shorter; return out; }
    std::vector<Row> live(anchors.begin(),anchors.begin()+static_cast<std::ptrdiff_t>(std::min<std::size_t>(2,anchors.size())));
    SearchBudget cnt;
    for (std::size_t round=0; round<lim.rounds; ++round) {
        const auto r=product_bfs(b,live,old.size()-1,lim,cnt);
        out.popped=cnt.popped; out.discovered=cnt.discovered;
        if (r.status!=Search::found) { out.status=r.status; return out; }
        out.tested.push_back(r.word);
        std::optional<std::size_t> mismatch;
        for (std::size_t i=0; i<anchors.size(); ++i)
            if (b.walk(anchors[i].start,r.word)!=anchors[i].end) { mismatch=i; break; }
        if (!mismatch) { out.status=Search::found; out.word=r.word; return out; }
        if (std::find(live.begin(),live.end(),anchors[*mismatch])!=live.end()) return out;
        out.added_indices.push_back(*mismatch);
        live.push_back(anchors[*mismatch]);
    }
    return out;
}

struct GlobalMap {
    const Board* board = nullptr; // Non-owning; only valid while its immutable atlas context lives.
    std::size_t expanded = 0;
    std::vector<Pose> end;
    auto operator<=>(const GlobalMap&) const = default;
};
class GlobalAtlas;
class GlobalId {
    const GlobalAtlas* atlas;
    std::size_t value;
    GlobalId(const GlobalAtlas* a,std::size_t i):atlas(a),value(i){}
    friend class GlobalAtlas;
public:
    auto operator<=>(const GlobalId&) const = default;
};
class GlobalAtlas {
    const Board& board;
    std::map<std::string,GlobalId,std::less<>> words;
    std::map<GlobalMap,GlobalId> complete;
    std::vector<const GlobalMap*> entries; // Key addresses remain stable; atlas is non-copyable.
public:
    explicit GlobalAtlas(const Board& b):board(b){}
    GlobalAtlas(const GlobalAtlas&)=delete;
    GlobalAtlas& operator=(const GlobalAtlas&)=delete;
    std::optional<GlobalId> intern(std::string_view word,const Limits& lim) {
        if (word.size()>lim.max_word || word.find_first_not_of(MOVES)!=word.npos) return {};
        if (const auto it=words.find(word);it!=words.end()) return it->second;
        if (words.size()>=lim.memo_entries) return {};
        GlobalMap g{&board,word.size(),{}};
        g.end.reserve(board.next.size());
        for (Pose p=0;p<static_cast<Pose>(board.next.size());++p) g.end.push_back(board.walk(p,word));
        const auto [it,added]=complete.emplace(std::move(g),GlobalId{this,entries.size()});
        if (added) entries.push_back(&it->first);
        words.emplace(std::string(word),it->second);
        return it->second;
    }
    const GlobalMap& get(GlobalId id) const {
        if (id.atlas!=this) throw std::invalid_argument("foreign atlas ID");
        return *entries.at(id.value);
    }
};

// A proof is never assignable to GlobalId and can't supply a live routing transition.
class ScopeMemo {
    std::map<ContractKey,Proof> entries;
public:
    const Proof* find(const ContractKey& key) const {
        const auto it=entries.find(key); return it==entries.end()?nullptr:&it->second;
    }
    void remember(const ContractKey& k,const Proof& p,const Limits& lim) {
        if (p.status==Search::found && entries.size()<lim.memo_entries) entries.emplace(k,p);
    }
    std::size_t size() const { return entries.size(); }
};

struct Route {
    Search status=Search::unresolved;
    std::string word;
    std::size_t expanded=0,popped=0,discovered=0;
};
inline Route route(const Board& b, const GlobalMap& g, Pose from, Pose to,
                   std::size_t max_buttons, std::size_t max_expanded, const Limits& lim) {
    Route out;
    if (g.board!=&b||!b.valid(from)||!b.valid(to)||g.end.size()!=b.next.size()||lim.route_states==0) return out;
    // A lex order on the encoded ordinal string implements F<L<R<P, not ASCII.
    using Item=std::tuple<std::size_t,std::size_t,std::string,Pose>;
    using State=std::pair<Pose,std::size_t>; // cannot merge different expanded usage under T.
    std::priority_queue<Item,std::vector<Item>,std::greater<>> q;
    std::map<State,std::string> best;
    q.emplace(0,0,std::string{},from); best.emplace(State{from,0},""); ++out.discovered;
    while (!q.empty()) {
        if (out.popped>=lim.route_pops) return out;
        auto [n,used,path,at]=q.top(); q.pop(); ++out.popped;
        if (best.at({at,used})!=path) continue;
        if (at==to) {
            out.status=Search::found; out.expanded=used;
            for (const char c : path) out.word.push_back(ROUTE_MOVES[static_cast<std::size_t>(c-'0')]);
            return out;
        }
        if (n==max_buttons) continue;
        for (std::size_t a=0;a<ROUTE_MOVES.size();++a) {
            const bool is_play=a==3;
            const Pose dest=is_play?g.end[static_cast<std::size_t>(at)]:b.next[static_cast<std::size_t>(at)][a];
            const std::size_t cost=is_play?g.expanded:1;
            if (!b.valid(dest)||dest==at||cost>max_expanded-used) continue;
            const State state{dest,used+cost};
            std::string candidate=path+static_cast<char>('0'+a);
            const auto it=best.find(state);
            if (it!=best.end() && (candidate.size()>it->second.size() ||
                                  (candidate.size()==it->second.size() && candidate>=it->second))) continue;
            // Also counts improvements of an existing state, so total heap insertions are bounded.
            if (out.discovered>=lim.route_states) return out;
            best.insert_or_assign(state,candidate);
            ++out.discovered;
            q.emplace(n+1,used+cost,std::move(candidate),dest);
        }
    }
    out.status=Search::no_shorter; // Here: no feasible route within BOTH caps.
    return out;
}

enum class Decision { improved, incumbent_invalid, contract_refused, no_shorter, unresolved, replay_rejected, tied_or_worse };
struct Proposal {
    Decision decision=Decision::incumbent_invalid;
    std::string tape;
    std::size_t inputs=0,occurrences=0,novel_plays=0,changed_new_edges=0;
    bool cache_hit=false;
    Collect collect_status=Collect::incumbent_not_complete;
    Proof proof;
    Route path;
};
inline bool same_checkpoints(const Replay& original,const Replay& alternative) {
    return original.stop==Stop::clean && alternative.stop==Stop::clean && original.solved && alternative.solved &&
           original.swaps==alternative.swaps && original.end==alternative.end &&
           original.hand==alternative.hand && original.board_balls==alternative.board_balls;
}
inline Decision select(const Board& b,const Scenario& s,std::string_view incumbent,std::string_view alternative,const Limits& lim) {
    const auto old=replay(b,s,incumbent,lim);
    if (old.stop!=Stop::clean || !old.solved) return Decision::incumbent_invalid;
    const auto alt=replay(b,s,alternative,lim);
    if (!same_checkpoints(old,alt)) return Decision::replay_rejected;
    return alternative.size()<incumbent.size()?Decision::improved:Decision::tied_or_worse;
}

class Experiment {
    Board board;
    GlobalAtlas atlas;
    ScopeMemo scope; // Both caches see the same immutable Board by construction.
    Limits lim;
public:
    explicit Experiment(Board b,Limits safety={}):board(std::move(b)),atlas(board),lim(safety){}
    Experiment(const Experiment&)=delete;
    Experiment& operator=(const Experiment&)=delete;
    std::size_t scoped_size() const { return scope.size(); }
    const Board& walls() const { return board; }
    Proposal substitute(const Scenario& sc,std::string_view incumbent,int epoch) {
        Proposal p;
        p.tape=incumbent;
        const Replay old=replay(board,sc,incumbent,lim);
        if (old.stop!=Stop::clean || !old.solved) return p;
        const Contract c=collect(sc,incumbent,old,epoch,lim);
        p.collect_status=c.status;
        if (c.status!=Collect::ready) {
            p.decision=c.status==Collect::work?Decision::unresolved:Decision::contract_refused;
            return p;
        }
        p.inputs=c.key.anchors.size(); p.occurrences=c.occurrences;
        if (const auto* cached=scope.find(c.key)) { p.cache_hit=true; p.proof=*cached; }
        else {
            p.proof=prove(board,c.key.anchors,c.key.original,lim);
            scope.remember(c.key,p.proof,lim);
        }
        if (p.proof.status!=Search::found) {
            p.decision=p.proof.status==Search::unresolved?Decision::unresolved:Decision::no_shorter;
            return p;
        }
        if (p.proof.word.size()>=c.key.original.size()) { p.decision=Decision::tied_or_worse; return p; }
        std::string alternative(incumbent);
        alternative.replace(c.begin,c.end-c.begin,p.proof.word);
        const auto alt=replay(board,sc,alternative,lim);
        const std::size_t decrease=(c.key.original.size()-p.proof.word.size())*c.occurrences;
        bool same_calls=old.plays.size()==alt.plays.size()&&alt.epochs.size()==old.epochs.size();
        for (std::size_t i=0;same_calls&&i<old.plays.size();++i) {
            const auto& x=old.plays[i]; const auto& y=alt.plays[i];
            same_calls=x.source==y.source&&x.recording==y.recording&&x.before==y.before&&x.after==y.after&&x.complete&&y.complete;
        }
        if (!same_checkpoints(old,alt) || !same_calls || decrease>old.expanded ||
            alt.expanded!=old.expanded-decrease ||
            alt.epochs[static_cast<std::size_t>(epoch)].registration!=old.epochs[static_cast<std::size_t>(epoch)].registration) {
            p.decision=Decision::replay_rejected; return p;
        }
        p.tape=std::move(alternative); p.decision=Decision::improved;
        return p;
    }
    // The span identifies a leg in the exact original tape. The body edit adjusts offsets;
    // the rerouting certificate comes from the candidate's table and a new full replay.
    Proposal substitute_and_reroute(const Scenario& sc,std::string_view incumbent,int epoch,
                                    std::size_t first,std::size_t last) {
        Proposal p=substitute(sc,incumbent,epoch);
        if (p.decision!=Decision::improved) return p;
        const auto decline=[&](Decision d) {
            p.tape=incumbent; p.decision=d; return p;
        };
        const auto old=replay(board,sc,incumbent,lim);
        const auto c=collect(sc,incumbent,old,epoch,lim);
        const auto fixed=replay(board,sc,p.tape,lim);
        if (c.status!=Collect::ready || first>=last || last>incumbent.size() || first<=c.end ||
            fixed.stop!=Stop::clean || !fixed.solved) return decline(Decision::replay_rejected);
        const std::size_t delta=c.key.original.size()-p.proof.word.size();
        first-=delta; last-=delta;
        const Snapshot a=fixed.before[first], z=fixed.before[last];
        if (a.active>=0 || z.active>=0 || a.completed!=epoch || z.completed!=epoch ||
            std::string_view(p.tape).substr(first,last-first).find_first_not_of(ROUTE_MOVES)!=std::string_view::npos)
            return decline(Decision::replay_rejected);
        const auto id=atlas.intern(p.proof.word,lim);
        const auto old_id=atlas.intern(c.key.original,lim);
        if (!id || !old_id) return decline(Decision::unresolved);
        const auto& global=atlas.get(*id);
        const std::size_t other_keys=p.tape.size()-(last-first),other_ops=fixed.expanded-(z.expanded-a.expanded);
        p.path=route(board,global,a.at,z.at,static_cast<std::size_t>(sc.T)-other_keys,
                     static_cast<std::size_t>(sc.T)-other_ops,lim);
        if (p.path.status!=Search::found) return decline(p.path.status==Search::unresolved?Decision::unresolved:Decision::no_shorter);
        if (p.path.word.size()>=last-first) return decline(Decision::tied_or_worse);
        auto alt=p.tape;
        alt.replace(first,last-first,p.path.word);
        const auto live=replay(board,sc,alt,lim);
        if (!same_checkpoints(old,live) || live.expanded!=other_ops+p.path.expanded ||
            live.before[first].at!=a.at || live.before[first+p.path.word.size()].at!=z.at ||
            live.epochs[static_cast<std::size_t>(epoch)].registration!=c.key.anchors.front().start)
            return decline(Decision::replay_rejected);
        for (const auto& call : live.plays) {
            if (call.button<first || call.button>=first+p.path.word.size()) continue;
            if (!call.complete || call.source!=epoch || call.recording>=0 ||
                call.after!=global.end[static_cast<std::size_t>(call.before)])
                return decline(Decision::replay_rejected);
            const bool known=std::any_of(c.key.anchors.begin(),c.key.anchors.end(),[&](Row row){return row.start==call.before;});
            if (!known) {
                ++p.novel_plays;
                p.changed_new_edges+=static_cast<std::size_t>(
                    atlas.get(*old_id).end[static_cast<std::size_t>(call.before)]!=call.after);
            }
        }
        p.tape=std::move(alt); p.decision=Decision::improved;
        return p;
    }
};
} // namespace pose_contract
#endif

