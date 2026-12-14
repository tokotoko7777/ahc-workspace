using Clock=std::chrono::steady_clock;
using Pair=std::array<int,2>;
struct Interval {
    int lo[2]{},hi[2]{};
    int score() const {return std::max(lo[0],lo[1]);}
    int min_unmatched() const {return std::max({0,lo[0]-hi[1],lo[1]-hi[0]});}
};

int ray_bound(const Fill& remain,int s,int z) {
    return std::max(std::popcount(remain.front[s][z]),std::popcount(remain.right[s][z]));
}

Interval interval(const Puzzle& p,const Fill& need,const Answer& a) {
    Interval r;
    for(int s=0;s<2;++s) {
        for(int z=0;z<p.d;++z) r.lo[s]+=ray_bound(need,s,z);
        for(int i:p.voxels[s]) r.hi[s]+=(a.b[s][i]==0);
        assert(r.hi[s]>=r.lo[s]);
    }
    return r;
}

// The prefix contains only shared labels. Pad the smaller singleton completion
// up to the larger lower bound (when possible): same score, minimum unmatched.
Interval finish_balanced(const Puzzle& p,const Fill& need,Answer& a) {
    const Interval r=interval(p,need,a);
    std::array<std::vector<int>,2> cells;
    for(int s=0;s<2;++s) {
        for(int z=0;z<p.d;++z) {
            unsigned xx=need.front[s][z],yy=need.right[s][z];
            const int dx=std::countr_zero(p.front[s][z]),dy=std::countr_zero(p.right[s][z]);
            while(xx||yy) {
                int x=xx?std::countr_zero(xx):dx,y=yy?std::countr_zero(yy):dy;
                int i=p.id(x,y,z);
                assert(a.b[s][i]==0);
                a.b[s][i]=-1; cells[s].push_back(i);
                if(xx) xx&=xx-1;
                if(yy) yy&=yy-1;
            }
        }
        assert(int(cells[s].size())==r.lo[s]);
        int t=std::min(r.score(),r.hi[s]);
        for(int i:p.voxels[s]) {
            if(int(cells[s].size())>=t) break;
            if(a.b[s][i]==0) {a.b[s][i]=-1; cells[s].push_back(i);}
        }
        assert(int(cells[s].size())==t);
    }
    assert(int(std::max(cells[0].size(),cells[1].size()))==r.score());
    assert(std::abs(int(cells[0].size())-int(cells[1].size()))==r.min_unmatched());
    for(int i=0;i<r.score();++i) {
        ++a.used;
        for(int s=0;s<2;++s) if(i<int(cells[s].size())) a.b[s][cells[s][i]]=a.used;
    }
    a.cost+=r.score();
    return r;
}

struct Growth {
    int label=0,oldsize=0,rot=-1;
    long double gain=0;
    Interval rest;
    std::vector<Pair> add;
};

struct Counters {
    std::uint64_t warm=0;
    int trials=0,anchored=0,growth_arms=0,frame_matches=0,prefixes=0,
        blocked=0,commits=0,voxels=0,grew_bests=0;
    int original_unmatched=0,final_unmatched=0;
};

std::uint64_t fingerprint(const Answer& a) {
    std::uint64_t h=1469598103934665603ULL;
    for(const auto& row:a.b) for(int v:row) h=(h^std::uint64_t(v))*1099511628211ULL;
    return h;
}

Growth best_growth(const Puzzle& p,const Fill& need,const Answer& a,Clock::time_point stop,Counters& stats) {
    Growth winner;
    if(a.used==0) return winner;
    const Interval before=interval(p,need,a);
    winner.rest=before;
    if(before.hi[0]==0||before.hi[1]==0) return winner;
    std::array<std::vector<std::vector<int>>,2> cells;
    for(int s=0;s<2;++s) {
        cells[s].resize(a.used+1);
        for(int i:p.voxels[s]) if(a.b[s][i]) cells[s][a.b[s][i]].push_back(i);
    }
    std::vector<Pair> queue;
    queue.reserve(p.voxels[0].size());
    winner.add.reserve(p.voxels[0].size());
    std::vector<int> seen(p.n);
    int epoch=0;
    for(int label=1;label<=a.used;++label) {
        const int n=cells[0][label].size();
        assert(n>=2 && n==int(cells[1][label].size()));
        std::array<Point,2> mn{{{p.d,p.d,p.d},{p.d,p.d,p.d}}},mx{{{-1,-1,-1},{-1,-1,-1}}};
        for(int s=0;s<2;++s) for(int i:cells[s][label]) for(int k=0;k<3;++k) {
            mn[s][k]=std::min(mn[s][k],p.coord[i][k]);
            mx[s][k]=std::max(mx[s][k],p.coord[i][k]);
        }
        for(int r=0;r<24;++r) {
            if((r&3)==0&&Clock::now()>=stop) return winner;
            const auto& rot=cube_rotations::all[r];
            Point base;
            bool box=true;
            for(int k=0;k<3;++k) {
                const int axis=rot.perm[k];
                if(mx[0][axis]-mn[0][axis] != mx[1][k]-mn[1][k]) {box=false;break;}
                base[k]=mn[1][k]-(rot.sign[k]>0?mn[0][axis]:-mx[0][axis]);
            }
            if(!box) continue;
            queue.clear();
            for(int z:cells[0][label]) {
                Point q=rot(p.coord[z]);
                for(int k=0;k<3;++k) q[k]+=base[k];
                const int i=p.id(q[0],q[1],q[2]); // valid by bounding-box equality
                if(a.b[1][i]!=label) break;
                queue.push_back({z,i});
            }
            if(int(queue.size())!=n) continue;
            ++stats.frame_matches;
            ++epoch;
            Fill after=need;
            Interval tail=before;
            int best_k=-1;
            for(std::size_t j=0;j<queue.size();++j) {
                if((j&255)==255&&Clock::now()>=stop) break;
                const auto [x,y]=queue[j];
                for(int d=0;d<6;++d) {
                    const int u=p.nei[x][d],v=p.nei[y][p.rot_dir[r][d]];
                    if(u<0||v<0||seen[u]==epoch||!p.allowed[0][u]||!p.allowed[1][v]||a.b[0][u]||a.b[1][v]) continue;
                    seen[u]=epoch; queue.push_back({u,v});
                    for(int s=0;s<2;++s) {
                        const Point& at=p.coord[s?v:u];
                        const int z=at[2], old=ray_bound(after,s,z);
                        after.add(s,at);
                        tail.lo[s]-=old-ray_bound(after,s,z); --tail.hi[s];
                    }
                    ++stats.prefixes;
                    if(tail.min_unmatched()>before.min_unmatched()) {++stats.blocked;continue;}
                    const int k=int(queue.size())-n;
                    const long double gain=(before.score()-tail.score())+(1.0L/n-1.0L/(n+k));
                    const bool better=gain>winner.gain ||
                        (gain==winner.gain&&tail.min_unmatched()<winner.rest.min_unmatched());
                    if(better) {
                        winner.label=label; winner.oldsize=n; winner.rot=r;
                        winner.gain=gain; winner.rest=tail; best_k=k;
                    }
                }
            }
            if(best_k>0) winner.add.assign(queue.begin()+n,queue.begin()+n+best_k);
        }
    }
    return winner;
}

void apply_growth(const Puzzle& p,Answer& a,Fill& need,const Growth& move) {
    assert(move.label>=1 && !move.add.empty());
    for(auto [u,v]:move.add) {
        assert(a.b[0][u]==0 && a.b[1][v]==0);
        assert(p.allowed[0][u] && p.allowed[1][v]);
        a.b[0][u]=a.b[1][v]=move.label;
        need.add(0,p.coord[u]);need.add(1,p.coord[v]);
    }
    a.cost += 1.0L/(move.oldsize+move.add.size())-1.0L/move.oldsize;
}

bool absorb(const Puzzle& p,Answer& a,Fill& need,Clock::time_point stop,Counters& stats) {
    ++stats.growth_arms;
    bool changed=false;
    for(int i=0;i<2 && Clock::now()<stop;++i) {
        auto move=best_growth(p,need,a,stop,stats);
        if(move.add.empty()) break;
        apply_growth(p,a,need,move);
        ++stats.commits;
        stats.voxels+=move.add.size();
        changed=true;
    }
    return changed;
}

void balance_output(const Puzzle& p,Answer& a,Counters& stats,bool pad) {
    std::array<std::vector<int>,2> count{std::vector<int>(a.used+1),std::vector<int>(a.used+1)};
    for(int s=0;s<2;++s) for(int i:p.voxels[s]) ++count[s][a.b[s][i]];
    Answer kept(p.n); Fill need(p);
    std::vector<int> label(a.used+1);
    for(int i=1;i<=a.used;++i) {
        if(count[0][i]>=2 && count[0][i]==count[1][i]) {
            label[i]=++kept.used;
            kept.cost+=1.0L/count[0][i];
        } else {
            assert(count[0][i]<=1 && count[1][i]<=1);
            stats.original_unmatched+=std::abs(count[0][i]-count[1][i]);
        }
    }
    stats.final_unmatched=stats.original_unmatched;
    if(!pad) return;
    for(int s=0;s<2;++s) for(int i:p.voxels[s]) if(auto l=label[a.b[s][i]]) {
        kept.b[s][i]=l; need.add(s,p.coord[i]);
    }
    const Interval r=finish_balanced(p,need,kept);
    assert(std::abs(a.cost-kept.cost)<1e-8L);
    stats.final_unmatched=r.min_unmatched();
    assert(stats.final_unmatched<=stats.original_unmatched);
    a=std::move(kept);
}
