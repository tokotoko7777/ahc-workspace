#ifndef AHC066_COMPACT_REGISTRATION_HPP
#define AHC066_COMPACT_REGISTRATION_HPP
#include "registration_window.hpp"
#include <cstdint>
#include <optional>

namespace compact_reg {
namespace parent=regmove;
constexpr int FAR=1'000'000;
using PoseGraph=std::vector<std::vector<int>>;

struct Limit {
    int B=96;
    std::size_t states=200000;
    std::size_t slots=1200000;
};
struct State { int e,phase,stage,p; };
struct Run {
    parent::Status status=parent::Status::bounded;
    std::size_t allocated=0,scanned=0,attempts=0,feasible=0,updates=0;
    int plays=-1;
    std::string keys;
};

inline std::vector<int> distances(const PoseGraph& graph,int root) {
    std::vector<int> d(graph.size(),FAR),q{root};
    d[static_cast<std::size_t>(root)]=0;
    for (std::size_t i=0;i<q.size();++i) {
        const auto u=static_cast<std::size_t>(q[i]);
        for (const int v : graph[u]) if (d[static_cast<std::size_t>(v)]==FAR) {
            d[static_cast<std::size_t>(v)]=d[u]+1;
            q.push_back(v);
        }
    }
    return d;
}

class Common {
    parent::Job job;
    std::array<std::string,2> word;
    Limit lim;
    std::vector<std::array<int,3>> step;
    std::array<std::vector<int>,2> go;
    std::array<std::vector<unsigned char>,2> starts;
    int V=0;
    std::vector<int> dense_id;
    std::vector<State> reached; // lex order: e, phase, stage, pose
    int terminal=-1;
    std::array<std::size_t,2> sites{};
    std::size_t padded_map_slots=0;
    std::string reason;

    static bool valid(const parent::Job& j) {
        if(j.board.h<1||j.board.h>20||j.board.w<1||j.board.w>20||j.basics<0||j.basics>32000) return false;
        if(j.pickup/4==j.drop/4||j.install_stages==0||j.install_stages>3U) return false;
        for(const auto p:{j.start,j.pickup,j.drop}) if(p<0||p>=j.board.count()) return false;
        for(const auto p:j.install) if(p<0||p>=j.board.count()) return false;
        return true;
    }
    std::size_t index(int e,int phase,int stage,int p) const {
        return ((static_cast<std::size_t>(e)*2U+static_cast<std::size_t>(phase))*2U+
                static_cast<std::size_t>(stage))*static_cast<std::size_t>(V)+static_cast<std::size_t>(p);
    }
    int lookup(int e,int phase,int stage,int p) const {
        if(e>job.basics)return -1;
        return dense_id[index(e,phase,stage,p)];
    }
    bool phase_fits(int phase,int stage) const {
        if(job.install_stages==1&&stage==1&&phase==0)return false;
        if(job.install_stages==2&&stage==0&&phase==1)return false;
        return true;
    }
public:
    Common(parent::Job j,std::string old,std::string replacement,Limit fixed={})
       :job(std::move(j)),word{{std::move(old),std::move(replacement)}},lim(fixed) {
        parent::demand(valid(job)&&lim.B>=0&&lim.B<=96,"invalid job or limit");
        for(const auto& w:word) if(w.size()>32||w.find_first_not_of("FLR")!=w.npos) {
            reason="word_cap_or_nonliteral"; return;
        }
        if(job.basics>lim.B) { reason="exact_E_cap";return; }
        V=job.board.count(); step=parent::base(job.board);
        PoseGraph forward(static_cast<std::size_t>(V)),reverse(static_cast<std::size_t>(V));
        for(int p=0;p<V;++p)for(const int z : step[static_cast<std::size_t>(p)]) {
            forward[static_cast<std::size_t>(p)].push_back(z);
            reverse[static_cast<std::size_t>(z)].push_back(p);
        }
        const auto initial=distances(forward,job.start);
        const auto from_pick=distances(forward,job.pickup);
        const auto to_pick=distances(reverse,job.pickup);
        const auto to_drop=distances(reverse,job.drop);
        std::array<std::vector<int>,2> pre{initial,from_pick},post{to_pick,to_drop};
        for(int p=0;p<V;++p) {
            const auto k=static_cast<std::size_t>(p);
            pre[1][k]+=initial[static_cast<std::size_t>(job.pickup)]+1;
            post[0][k]+=to_drop[static_cast<std::size_t>(job.pickup)]+2;
            post[1][k]+=1;
        }
        const auto size=static_cast<std::size_t>(V);
        const std::size_t width=std::max(word[0].size(),word[1].size());
        for(std::size_t arm=0;arm<2;++arm) {
            go[arm].resize(size);
            for(int p=0;p<V;++p) {
                int u=p;
                for(std::size_t i=0;i<width;++i)
                    if(i<word[arm].size())u=step[static_cast<std::size_t>(u)][parent::BASIC.find(word[arm][i])];
                go[arm][static_cast<std::size_t>(p)]=u;
            }
        }
        padded_map_slots=width*size;
        for(std::size_t stage=0;stage<2;++stage) {
            starts[stage].assign(size,0);
            if(!((job.install_stages>>static_cast<unsigned>(stage))&1U))continue;
            for(const int p:job.install) {
                const auto k=static_cast<std::size_t>(p);
                bool any=false;
                for(std::size_t a=0;a<2;++a) {
                    const int tail=post[stage][static_cast<std::size_t>(go[a][k])];
                    if(pre[stage][k]+static_cast<int>(word[a].size())+tail<=job.basics)any=true;
                }
                if(any) { starts[stage][k]=1; ++sites[stage]; }
            }
        }
        dense_id.assign(static_cast<std::size_t>(job.basics+1)*4U*size,-1);
        const std::size_t stop=std::min(lim.states,lim.slots/6U);
        for(int e=0;e<=job.basics;++e)for(int phase=0;phase<=1;++phase)for(int stage=0;stage<2;++stage) {
            if(!phase_fits(phase,stage))continue;
            const auto s=static_cast<std::size_t>(stage);
            for(int p=0;p<V;++p) {
                const auto k=static_cast<std::size_t>(p);
                if(pre[s][k]>e||post[s][k]>job.basics-e)continue;
                dense_id[index(e,phase,stage,p)]=static_cast<int>(reached.size());
                reached.push_back({e,phase,stage,p});
                if(reached.size()+1>stop) { reason="common_state_or_slot_cap";return; }
            }
        }
        if(reached.size()+1>stop) { reason="common_state_or_slot_cap";return; }
        terminal=static_cast<int>(reached.size());
        reached.push_back({job.basics,1,2,job.drop});
    }
    const std::string& stop_reason() const {return reason;}
    std::size_t layout_size() const {return reached.size();}
    const std::array<std::size_t,2>& allowed_counts() const {return sites;}
    Run solve(std::size_t arm,std::optional<int> pin={}) const {
        parent::demand(arm<2,"invalid form");
        Run out;out.allocated=reached.size();
        if(!reason.empty())return out;
        out.status=parent::Status::impossible;
        const int q=static_cast<int>(word[arm].size());
        std::vector<std::int16_t> plays(reached.size(),-1);
        std::vector<int> predecessor(reached.size(),-1);
        std::vector<unsigned char> edge(reached.size(),0);
        const int home=lookup(0,0,0,job.start);
        if(home>=0)plays[static_cast<std::size_t>(home)]=0;
        const auto transition=[&](State state,std::size_t a)->int {
            const auto [e,phase,stage,p]=state;
            const auto pi=static_cast<std::size_t>(p);
            if(stage==2)return -1;
            if(a<3)return lookup(e+1,phase,stage,step[pi][a]);
            if(a==3) {
                if(phase==0||q==0)return -1;
                return lookup(e+q,phase,stage,go[arm][pi]);
            }
            if(a==4) {
                if(stage==0&&p==job.pickup)return lookup(e+1,phase,1,p);
                if(stage==1&&p==job.drop&&phase==1&&e+1==job.basics)return terminal;
                return -1;
            }
            if(phase!=0||(pin&&p!=*pin)||!starts[static_cast<std::size_t>(stage)][pi])return -1;
            return lookup(e+q,1,stage,go[arm][pi]);
        };
        for(std::size_t i=0;i<reached.size();++i) {
            ++out.scanned;
            for(std::size_t a=0;a<6;++a) {
                ++out.attempts;
                const int j=transition(reached[i],a);
                if(j<0)continue;
                ++out.feasible;
                parent::demand(static_cast<std::size_t>(j)>i,"not a forward exact-E edge");
                if(plays[i]<0)continue;
                const auto dst=static_cast<std::size_t>(j);
                const auto v=static_cast<std::int16_t>(plays[i]+(a==3?1:0));
                if(v<=plays[dst])continue;
                ++out.updates;
                plays[dst]=v;predecessor[dst]=static_cast<int>(i);edge[dst]=static_cast<unsigned char>(a);
            }
        }
        if(plays[static_cast<std::size_t>(terminal)]<0)return out;
        out.status=parent::Status::optimal;
        out.plays=plays[static_cast<std::size_t>(terminal)];
        std::vector<std::string> tail;
        for(int i=terminal;i!=home;) {
            const auto k=static_cast<std::size_t>(i);
            const auto a=static_cast<std::size_t>(edge[k]);
            if(a==5)tail.push_back("M"+word[arm]+"M");
            else tail.emplace_back(1,parent::LABELS[a]);
            i=predecessor[k];
            parent::demand(i>=0,"broken predecessor");
        }
        for(auto it=tail.rbegin();it!=tail.rend();++it)out.keys+=*it;
        const int predicted=job.basics+2-(q>0?(q-1)*out.plays:0);
        parent::demand(static_cast<int>(out.keys.size())==predicted,"exact-E/P algebra broken");
        return out;
    }
    std::size_t map_slots() const { return padded_map_slots; }
};
} // namespace compact_reg
#endif

