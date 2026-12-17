#ifndef AHC066_REGISTRATION_MOVE_TOY_HPP
#define AHC066_REGISTRATION_MOVE_TOY_HPP
// Synthetic diagnostic only. https://atcoder.jp/contests/ahc066/tasks/ahc066_a
#include <algorithm>
#include <array>
#include <cstddef>
#include <limits>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace regmove {
constexpr int E=0, S=1, W=2, N=3;
constexpr int HUGE=1'000'000;
constexpr std::string_view BASIC="FLR";
constexpr std::string_view LABELS="FLRPSM";

struct Board {
    int h,w;
    std::set<std::pair<int,int>> walls;
    int pose(int r,int c,int d) const { return (r*w+c)*4+d; }
    int count() const { return 4*h*w; }
};
struct Job {
    Board board;
    int start, pickup, drop, basics;
    std::set<int> install;
    unsigned install_stages; // bit 0: before pickup; bit 1: after pickup, before drop.
};
enum class Status { optimal, impossible, bounded };
struct Answer {
    Status status=Status::impossible;
    std::string keys;
    std::size_t states=0, slots=0, map_slots=0, map_real_steps=0, feasible_arc_slots=0, finite_relax_slots=0;
};
struct Arc {
    int timing, phase, stage, to, cost;
};
struct Limits {
    std::size_t max_slots=300000;
    std::size_t map_width=8; // same value for both arms; padding is computational, not execution
};
inline void demand(bool cond,const char* message) {
    if (!cond) throw std::logic_error(message);
}
inline std::vector<std::array<int,3>> base(const Board& b) {
    std::vector<std::array<int,3>> g(static_cast<std::size_t>(b.count()));
    constexpr int dy[]={0,1,0,-1},dx[]={1,0,-1,0};
    for (int p=0;p<b.count();++p) {
        const int cell=p/4,d=p%4;
        const int r=cell/b.w+dy[d],c=cell%b.w+dx[d];
        int f=p;
        if (r>=0&&r<b.h&&c>=0&&c<b.w) {
            const int z=b.pose(r,c,d);
            if (!b.walls.contains({std::min(cell,z/4),std::max(cell,z/4)})) f=z;
        }
        g[static_cast<std::size_t>(p)]={f,p-d+(d+3)%4,p-d+(d+1)%4};
    }
    return g;
}
inline bool fits_job(const Job& q) {
    if (q.board.h<1||q.board.h>20||q.board.w<1||q.board.w>20||q.basics<0||q.basics>64) return false;
    if (q.pickup/4==q.drop/4||q.install_stages>3U) return false;
    for (const int p : {q.start,q.pickup,q.drop}) if (p<0||p>=q.board.count()) return false;
    for (const int p : q.install) if (p<0||p>=q.board.count()) return false;
    return true;
}
inline Answer visit(const Job& q,std::string_view word,Limits lim={}) {
    demand(fits_job(q),"invalid job");
    demand(word.size()<=lim.map_width&&lim.map_width<=32&&word.find_first_not_of(BASIC)==word.npos,"invalid FRL word");
    Answer ans;
    const std::size_t width=static_cast<std::size_t>(q.board.count());
    const std::size_t all=static_cast<std::size_t>(q.basics+1)*2U*3U*width;
    if (all>lim.max_slots/LABELS.size()) { ans.status=Status::bounded; return ans; }
    const auto steps=base(q.board);
    std::vector<int> macro(width);
    for (int p=0;p<q.board.count();++p) {
        int at=p;
        for (std::size_t i=0;i<lim.map_width;++i) {
            ++ans.map_slots;
            if (i<word.size()) {
                at=steps[static_cast<std::size_t>(at)][BASIC.find(word[i])];
                ++ans.map_real_steps;
            }
        }
        macro[static_cast<std::size_t>(p)]=at;
    }
    const int len=static_cast<int>(word.size());
    using Node=std::pair<int,std::string>;
    std::vector<Node> dist(all,Node{HUGE,{}});
    const auto index=[&](int time,int phase,int stage,int p) {
        return ((static_cast<std::size_t>(time)*2U+static_cast<std::size_t>(phase))*3U+
                static_cast<std::size_t>(stage))*width+static_cast<std::size_t>(p);
    };
    dist[index(0,0,0,q.start)]={0,std::string{}};
    const std::string registration="M"+std::string(word)+"M";
    const auto arc=[&](int time,int phase,int stage,int p,std::size_t event) -> Arc {
        if (stage==2) return {-1,0,0,0,0}; // window ends immediately after its second S
        if (event<3) return {time+1,phase,stage,steps[static_cast<std::size_t>(p)][event],1};
        if (event==3) {
            if (phase==0||len==0) return {-1,0,0,0,0}; // empty P adds only a key
            return {time+len,phase,stage,macro[static_cast<std::size_t>(p)],1};
        }
        if (event==4) {
            if ((stage==0&&q.pickup==p)||(stage==1&&q.drop==p)) return {time+1,phase,stage+1,p,1};
            return {-1,0,0,0,0};
        }
        if (phase==0&&((q.install_stages>>static_cast<unsigned>(stage))&1U)&&q.install.contains(p)) {
            return {time+len,1,stage,macro[static_cast<std::size_t>(p)],len+2};
        }
        return {-1,0,0,0,0};
    };
    // At equal time, phase 0 before phase 1 is essential for an empty registration edge.
    // Visit the same dense grid and all six slots in each arm, even when a state is unreachable.
    for (int time=0;time<=q.basics;++time) for (int phase=0;phase<=1;++phase)
        for (int stage=0;stage<=2;++stage) for (int p=0;p<q.board.count();++p) {
            ++ans.states;
            const auto& old=dist[index(time,phase,stage,p)];
            for (std::size_t a=0;a<LABELS.size();++a) {
                ++ans.slots;
                const Arc v=arc(time,phase,stage,p,a);
                if (v.timing<0||v.timing>q.basics) continue;
                ++ans.feasible_arc_slots;
                if (old.first==HUGE) continue;
                ++ans.finite_relax_slots;
                auto& dest=dist[index(v.timing,v.phase,v.stage,v.to)];
                const int ng=old.first+v.cost;
                if (ng>dest.first) continue;
                std::string keys=old.second;
                if (a==5) keys+=registration; else keys+=LABELS[a];
                if (ng<dest.first||keys<dest.second) dest={ng,std::move(keys)};
            }
        }
    const auto& last=dist[index(q.basics,1,2,q.drop)];
    if (last.first!=HUGE) { ans.status=Status::optimal; ans.keys=last.second; }
    return ans;
}
} // namespace regmove
#endif

