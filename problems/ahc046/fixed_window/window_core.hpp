#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <limits>
#include <optional>
#include <tuple>
#include <utility>
#include <vector>

namespace frozen_window {
constexpr int H=20,V=H*H,BAD=V,FAR=30000;
using Clock=std::chrono::steady_clock;
using Rows=std::array<uint32_t,H>;
using Action=std::pair<char,int>;
using Path=std::vector<Action>;
constexpr int offset[4]={-H,H,-1,1};

inline int adjacent(int p,int d) {
    if((d==0&&p<H)||(d==1&&p>=V-H)||(d==2&&p%H==0)||(d==3&&p%H==H-1)) return BAD;
    return p+offset[d];
}
inline bool blocked(const Rows& w,int p) {
    return ((w[p/H]>>(p%H))&1u)!=0;
}
inline void flip(Rows& w,int p) {w[p/H]^=1u<<(p%H);}

struct Grid {
    Rows rows{},cols{};
    std::array<std::array<uint16_t,8>,V> edge{};
    static constexpr uint32_t full=(1u<<H)-1;
    static int before(uint32_t word,int p) {
        word&=(1u<<p)-1;
        return word?31-std::countl_zero(word):-1;
    }
    static int after(uint32_t word,int p) {
        word&=full&~((1u<<(p+1))-1);
        return word?std::countr_zero(word):H;
    }
    void horizontal(int r) {
        const auto w=rows[r];
        for(int c=0;c<H;++c) {
            auto& e=edge[r*H+c];
            if(w>>c&1u) {e[4]=e[5]=e[6]=e[7]=BAD;continue;}
            const int lo=before(w,c), hi=after(w,c);
            e[4]=(lo==c-1)?BAD:r*H+c-1;
            e[5]=r*H+lo+1;
            e[6]=(hi==c+1)?BAD:r*H+c+1;
            e[7]=r*H+hi-1;
        }
    }
    void vertical(int c) {
        const auto w=cols[c];
        for(int r=0;r<H;++r) {
            auto& e=edge[r*H+c];
            if(w>>r&1u) {e[0]=e[1]=e[2]=e[3]=BAD;continue;}
            const int lo=before(w,r),hi=after(w,r);
            e[0]=(lo==r-1)?BAD:(r-1)*H+c;
            e[1]=(lo+1)*H+c;
            e[2]=(hi==r+1)?BAD:(r+1)*H+c;
            e[3]=(hi-1)*H+c;
        }
    }
    void reset(const Rows& r) {
        rows=r;cols.fill(0);
        for(int i=0;i<H;++i) {
            for(uint32_t x=rows[i];x;x&=x-1) cols[std::countr_zero(x)]|=1u<<i;
            horizontal(i);
        }
        for(int j=0;j<H;++j) vertical(j);
    }
    void toggle(int p) {
        const int r=p/H,c=p%H;
        rows[r]^=1u<<c;
        cols[c]^=1u<<r;
        horizontal(r);vertical(c);
    }

    int early_distance(int start,int end) const {
        if(start==end)return 0;
        std::array<uint16_t,V+1> dist;
        dist.fill(FAR);dist[BAD]=0;
        std::array<uint16_t,V> q;
        int head=0,tail=1;
        q[0]=start;dist[start]=0;
        while(head<tail) {
            int p=q[head++],d=dist[p]+1;
            for(int v:edge[p]) if(dist[v]==FAR) {
                if(v==end) return d;
                dist[v]=d;q[tail++]=v;
            }
        }
        return FAR;
    }
    struct Forward {
        std::array<uint16_t,V+1> dist{},prev{},op{};
        Path trace(int p) const {
            assert(p!=BAD&&dist[p]<FAR);
            Path res;
            while(prev[p]!=BAD) {
                res.emplace_back((op[p]&1)?'S':'M',op[p]/2);
                p=prev[p];
            }
            std::reverse(res.begin(),res.end());
            return res;
        }
    };
    Forward from(int start) const {
        Forward a;
        a.dist.fill(FAR);a.dist[BAD]=0;
        std::array<uint16_t,V> q;
        int head=0,tail=1;
        q[0]=start;a.dist[start]=0;a.prev[start]=BAD;
        while(head<tail) {
            int p=q[head++],d=a.dist[p]+1;
            for(int j=0;j<8;++j) {
                int v=edge[p][j];
                if(a.dist[v]!=FAR) continue;
                a.dist[v]=d;a.prev[v]=p;a.op[v]=j;
                q[tail++]=v;
            }
        }
        return a;
    }
    std::array<uint16_t,V+1> to(int end) const {
        std::array<uint16_t,V+1> dist;
        dist.fill(FAR);dist[BAD]=0;
        if(blocked(rows,end)) return dist;
        std::array<uint16_t,V> q;
        std::array<std::array<bool,V>,2> expanded{};
        int head=0,tail=1;
        q[0]=end;dist[end]=0;
        while(head<tail) {
            const int v=q[head++],d=dist[v]+1;
            auto add=[&](int x) {
                if(dist[x]==FAR) {dist[x]=d;q[tail++]=x;}
            };
            for(int i=0;i<4;++i) {
                add(edge[v][2*i]); // Moves are reversible.
                if(edge[v][2*i+1]!=v || expanded[i/2][v]) continue;
                const int opposite=edge[v][2*(i^1)+1];
                expanded[i/2][v]=expanded[i/2][opposite]=true;
                // Only corridor endpoints admit incoming slides. The first
                // endpoint dequeued already reaches every position in its
                // corridor as cheaply as a later opposite endpoint could.
                if(opposite!=v) {
                    for(int p=v;;) {
                        p+=offset[i^1];add(p);
                        if(p==opposite) break;
                    }
                }
            }
        }
        return dist;
    }
    Path toward(int a,int b,const std::array<uint16_t,V+1>& dist) const {
        assert(dist[a]<FAR && dist[b]==0);
        Path out;
        while(a!=b) {
            for(int j=0;j<8;++j) {
                int c=edge[a][j];
                if(c!=BAD&&dist[c]+1==dist[a]) {
                    out.emplace_back((j&1)?'S':'M',j/2);
                    a=c;break;
                }
                assert(j!=7);
            }
        }
        return out;
    }
};

struct Snapshots {
    std::vector<Rows> layout;
    std::vector<int> cut;
    explicit Snapshots(const std::vector<int>& goal,const Path& commands) {
        Rows w{};
        layout.emplace_back(w);cut.push_back(0);
        int p=goal[0],j=1;
        for(int t=0;t<int(commands.size());++t) {
            const auto [op,d]=commands[t];
            int x=adjacent(p,d);
            if(op=='A') {
                assert(x!=BAD);flip(w,x);continue;
            }
            if(op=='M') {
                assert(x!=BAD&&!blocked(w,x));p=x;
            } else if(op=='S') {
                while(x!=BAD&&!blocked(w,x)) p=x,x=adjacent(p,d);
            } else assert(false);
            if(j<int(goal.size())&&p==goal[j]) {
                layout.push_back(w);cut.push_back(t+1);++j;
            }
        }
        assert(j==int(goal.size()));
    }
};

struct Counts {
    uint64_t windows=0,found=0,accepted=0,expanded=0,cap=0,timer=0,saved=0;
};

// Exact A* for choosing where and when to do the net edits, each once,
// between two protected checkpoints. No final board outside the window moves.
class Window {
    static constexpr int max_edits=5,max_visits=12;
    static constexpr int n_masks=1<<max_edits,n_stages=16,n_pos=512;
    static constexpr int ids=n_masks*n_stages*n_pos;
    static constexpr int state_id(int mask,int prog,int p) {return (mask*n_stages+prog)*n_pos+p;}
    struct Node {
        int stamp=0,prev=0;
        uint16_t len=0;
        uint8_t action=0;
    };
    std::vector<Node> memory=std::vector<Node>(ids);
    std::vector<Grid> by_mask=std::vector<Grid>(n_masks);
    std::array<bool,n_masks> live{};
    std::array<std::vector<uint16_t>,V> incoming;
    std::array<std::array<uint16_t,V>,max_visits+1> distance{};
    std::array<int,max_visits+1> goals{},suffix{};
    std::array<int,max_edits> edit{};
    std::array<int,V+1> is_edit{};
    std::vector<std::vector<int>> bucket;
    int run_id=0,layers=0;

    void prep_dist(const Rows& fixed) {
        for(auto& z:incoming) z.clear();
        for(int u=0;u<V;++u) if(!blocked(fixed,u)) {
            for(int d=0;d<4;++d) {
                int v=adjacent(u,d),p=u;
                if(v!=BAD&&!blocked(fixed,v)) incoming[v].push_back(u);
                while(v!=BAD&&!blocked(fixed,v)) {
                    if(v!=BAD&&is_edit[v]>=0&&p!=u) incoming[p].push_back(u);
                    p=v;v=adjacent(v,d);
                }
                if(p!=u) incoming[p].push_back(u);
            }
        }
        for(int t=1;t<=layers;++t) {
            auto& dist=distance[t];dist.fill(FAR);
            std::array<uint16_t,V> q;
            int head=0,tail=1;
            dist[goals[t]]=0;q[0]=goals[t];
            while(head<tail) {
                int v=q[head++],d=dist[v]+1;
                for(int x:incoming[v]) if(dist[x]==FAR) {dist[x]=d;q[tail++]=x;}
            }
        }
        suffix[layers]=0;
        for(int t=layers-1;t>=1;--t) suffix[t]=suffix[t+1]+distance[t+1][goals[t]];
    }
    const Grid& maze(int mask) {
        if(!live[mask]) {
            int low=std::countr_zero(uint32_t(mask));
            const Grid& parent=maze(mask&(mask-1));
            by_mask[mask]=parent;
            by_mask[mask].toggle(edit[low]);live[mask]=true;
        }
        return by_mask[mask];
    }
    int bound(int mask,int m,int p,int edits) const {
        const int rem=edits-std::popcount(uint32_t(mask));
        if(m==layers) return distance[layers][p]+rem;
        return distance[m+1][p]+suffix[m+1]+rem;
    }
public:
    std::optional<Path> solve(const std::vector<int>& target,int l,int r,const Rows& a,const Rows& b,
                              int best,Clock::time_point deadline,uint64_t work_limit,Counts& stat) {
        const int q=r-l;assert(1<=q&&q<=max_visits);
        ++stat.windows;
        layers=q;++run_id;
        Rows fixed=a;
        int n=0;
        is_edit.fill(-1);
        for(int row=0;row<H;++row) for(uint32_t mask=a[row]^b[row];mask;mask&=mask-1) {
            const int col=std::countr_zero(mask);
            if(n==max_edits) return std::nullopt;
            const int tile=row*H+col;
            assert(tile!=BAD);
            edit[n]=tile;is_edit[tile]=n++;
            fixed[row]&=~(1u<<col);
        }
        if(Clock::now()>=deadline) {++stat.timer;return std::nullopt;}
        for(int g=0;g<=q;++g) goals[g]=target[l+g];
        prep_dist(fixed);
        const int initial_lower=bound(0,0,goals[0],n);
        if(initial_lower>=best) return std::nullopt;
        live.fill(false);by_mask[0].reset(a);live[0]=true;
        bucket.resize(best);
        for(auto& x:bucket)x.clear();
        const int full=(1<<n)-1,start=state_id(0,0,goals[0]);
        const int finish=state_id(full,q,goals[q]);
        memory[start]={run_id,-1,0,0};
        bucket[initial_lower].push_back(start);
        uint64_t work=0;
        for(int f=initial_lower;f<best;++f) {
            auto& ready=bucket[f];
            while(!ready.empty()) {
                const int u=ready.back();ready.pop_back();
                const auto cur=memory[u];
                const int p=u%512,prog=u/512%16,mask=u/(512*16);
                if(cur.len+bound(mask,prog,p,n)!=f) continue;
                if(u==finish) {
                    Path out;
                    for(int v=u;memory[v].prev>=0;v=memory[v].prev) {
                        const int action=memory[v].action;
                        out.emplace_back(action>=8?'A':(action&1)?'S':'M',
                                         action>=8?action-8:action/2);
                    }
                    std::reverse(out.begin(),out.end());
                    stat.expanded+=work;++stat.found;
                    return out;
                }
                if(work>=work_limit || (((work++)&127)==0&&Clock::now()>=deadline)) {
                    if(work>=work_limit) ++stat.cap;else ++stat.timer;
                    stat.expanded+=work;return std::nullopt;
                }
                const auto& g=maze(mask);
                auto add=[&](int ns,int m,int v,int op) {
                    const int derived=cur.len+1;
                    const int s=state_id(ns,m,v);
                    auto& o=memory[s];
                    if(o.stamp==run_id&&o.len<=derived) return;
                    const int rank=derived+bound(ns,m,v,n);
                    assert(rank>=f);
                    if(rank>=best)return;
                    o={run_id,u,uint16_t(derived),uint8_t(op)};
                    bucket[rank].push_back(s);
                };
                for(int op=0;op<8;++op) {
                    int v=g.edge[p][op];if(v==BAD||v==p)continue;
                    int k=prog+(prog<q&&v==goals[prog+1]);
                    add(mask,k,v,op);
                }
                for(int d=0;d<4;++d) {
                    int e=is_edit[adjacent(p,d)];
                    if(e>=0&&(mask>>e&1)==0) add(mask|(1<<e),prog,p,8+d);
                }
            }
        }
        stat.expanded+=work;
        return std::nullopt;
    }
};

inline int edits_between(const Rows& x,const Rows& y) {
    int n=0;for(int i=0;i<H;++i)n+=std::popcount(x[i]^y[i]);
    return n;
}

inline uint64_t signature(const Rows& a,const Rows& b,const Path& path,int l,int r) {
    uint64_t h=0x243f6a8885a308d3ull;
    for(uint32_t x:a) h=(h^x)*0x100000001b3ull;
    for(uint32_t x:b) h=(h^x)*0x100000001b3ull;
    for(int i=l;i<r;++i) h=(h^(unsigned(path[i].first)*4+path[i].second))*0x100000001b3ull;
    return h;
}

template<class Seen=std::vector<std::tuple<int,int,uint64_t>>>
Path reconnect(const std::vector<int>& goal,Path answer,Clock::time_point deadline,Counts& stat) {
    Window exact;
    Snapshots s(goal,answer);
    answer.resize(s.cut.back());
    Seen seen;
    for(int pass=0;pass<2&&Clock::now()<deadline;++pass) {
        struct Trial {int l,r,key;};
        std::vector<Trial> windows;
        for(int k:{3,6,9,12}) for(int l=0;l+k<int(goal.size());++l) {
            int r=l+k,diff=edits_between(s.layout[l],s.layout[r]);
            if(diff>5) continue;
            int easy=0;
            for(int t=l;t<r;++t)
                easy+=1+(goal[t]/H!=goal[t+1]/H&&goal[t]%H!=goal[t+1]%H);
            const int slack=s.cut[r]-s.cut[l]-diff-easy;
            if(slack<1)continue;
            windows.push_back({l,r,5*slack-7*diff-k});
        }
        std::sort(windows.begin(),windows.end(),[](const Trial& a,const Trial& b){
            return std::tuple(-a.key,a.r-a.l,a.l)<std::tuple(-b.key,b.r-b.l,b.l);
        });
        int wins=0;
        for(const auto t:windows) {
            if(Clock::now()>=deadline) break;
            int l=t.l,r=t.r,begin=s.cut[l],end=s.cut[r];
            if(edits_between(s.layout[l],s.layout[r])>5)continue;
            const auto memo=std::tuple(l,r,signature(s.layout[l],s.layout[r],answer,begin,end));
            if(std::find(seen.begin(),seen.end(),memo)!=seen.end()) continue;
            seen.push_back(memo);
            auto candidate=exact.solve(goal,l,r,s.layout[l],s.layout[r],end-begin,deadline,24000,stat);
            if(!candidate)continue;
            assert(int(candidate->size())<end-begin);
            Path next;
            next.reserve(answer.size());
            next.insert(next.end(),answer.begin(),answer.begin()+begin);
            next.insert(next.end(),candidate->begin(),candidate->end());
            next.insert(next.end(),answer.begin()+end,answer.end());
            Snapshots checked(goal,next);
            next.resize(checked.cut.back());
            stat.saved+=answer.size()-next.size();
            ++stat.accepted;++wins;
            answer.swap(next);s=std::move(checked);
        }
        if(!wins)break;
    }
    return answer;
}
}
