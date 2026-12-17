static void room_soft23(Clock::time_point begin, Clock::time_point stop, int root, int t,
                       const Calendar23& C, const std::vector<Room23>& rooms,
                       const std::vector<int>& city, const std::vector<int>& stock,
                       const std::vector<Crop>& crop, const std::vector<std::vector<int>>& adj,
                       std::vector<Task>& answer) {
    struct Profile {
        std::vector<std::pair<int,int>> bins;
        std::vector<int> days;
        int alone=0;
    };
    const int B=C.B, K=rooms.size();
    std::vector<std::vector<Profile>> profile(K);
    std::vector<int> need(B*B), have(B*B), dayval(B);
    for(int d=2; d<B; ++d) for(int s=1; s<d; ++s) have[d*B+s]=stock[s*B+d];
    int score=0;
    auto update=[&](const Profile& p, int sign) {
        for(auto [i,x]:p.bins) { need[i]+=sign*x; assert(need[i]>=0); }
        for(int d:p.days) {
            int waiting=0,value=0;
            for(int s=1; s<d; ++s) {
                waiting+=need[d*B+s];
                const int a=std::min(waiting,have[d*B+s]);
                waiting-=a; value+=a*(d-s+1);
            }
            score+=value-dayval[d]; dayval[d]=value;
        }
    };
    int old=0;
    for(int i=0; i<K; ++i) {
        old+=rooms[i].plan[0].req.value;
        for(const auto& R:rooms[i].plan) {
            Profile p;
            std::vector<int> bins;
            for(auto q:R.jobs) {
                const int d=C.e(q.type);
                assert(1<=q.day && q.day<d);
                bins.push_back(d*B+q.day);
            }
            std::sort(bins.begin(),bins.end());
            for(int l=0,r; l<int(bins.size()); l=r) {
                const int bin=bins[l], d=bin/B;
                r=l+1; while(r<int(bins.size()) && bins[r]==bin) ++r;
                p.bins.emplace_back(bin,r-l);
                if(p.days.empty() || p.days.back()!=d) p.days.push_back(d);
            }
            update(p,1); p.alone=score; update(p,-1);
            profile[i].push_back(std::move(p));
        }
    }
    for(int i=0; i<K; ++i) update(profile[i][0],1);
    const int fixed=score;
    assert(fixed>=old);
    for(int i=0; i<K; ++i) update(profile[i][0],-1);
    auto greedy=[&](const std::vector<int>& order) {
        std::vector<int> c(K);
        for(int i=0; i<K; ++i) update(profile[i][0],1);
        for(int i:order) {
            int best=score;
            update(profile[i][0],-1);
            for(int j=1; j<int(profile[i].size()); ++j) {
                update(profile[i][j],1);
                if(score>best) {best=score; c[i]=j;}
                update(profile[i][j],-1);
            }
            update(profile[i][c[i]],1); assert(score==best);
        }
        const int result=score;
        for(int i=0; i<K; ++i) update(profile[i][c[i]],-1);
        assert(score==0);
        return std::pair{result,c};
    };
    std::vector<int> order(K);
    std::iota(order.begin(),order.end(),0);
    auto strong=greedy(order);
    const int one=strong.first;
    const auto order_stop=std::min(stop,Clock::now()+std::chrono::milliseconds(3));
    while(std::next_permutation(order.begin(),order.end())) {
        if(!ROOM_STOCK_PREFIX && Clock::now()>=order_stop) break;
        auto a=greedy(order);
        if(a.first>strong.first) strong=std::move(a);
    }
    auto best=strong;
    std::iota(order.begin(),order.end(),0);
    std::sort(order.begin(),order.end(),[&](int a,int b) {
        return std::pair{profile[a].size(),a}<std::pair{profile[b].size(),b};
    });
    std::vector<int> upper(K+1), idx(K);
    std::vector<std::vector<int>> ids(K);
    for(int j=K-1; j>=0; --j) {
        const int i=order[j];
        auto& z=ids[j];
        z.resize(profile[i].size());
        std::iota(z.begin(),z.end(),0);
        std::sort(z.begin(),z.end(),[&](int a,int b) {
            return std::pair{-profile[i][a].alone,a}<std::pair{-profile[i][b].alone,b};
        });
        upper[j]=upper[j+1]+profile[i][z[0]].alone;
    }
    int nodes=0;
    bool full=true;
    auto dfs=[&](auto&& self,int at)->void {
        if(score+upper[at]<=best.first || !full) return;
        if((nodes++&31)==0 && !ROOM_STOCK_PREFIX && Clock::now()>=stop) {full=false;return;}
        if(at==K) {best={score,idx};return;}
        const int i=order[at];
        for(int j:ids[at]) {
            const auto& p=profile[i][j];
            if(score+p.alone+upper[at+1]<=best.first) break;
            idx[i]=j;
            update(p,1); self(self,at+1); update(p,-1);
            if(!full) return;
        }
    };
    dfs(dfs,0);
    assert(score==0 && best.first>=strong.first);
    const auto& final=ROOM_STOCK_MODE==1 ? strong : best;
    int changes=0,discarded=0;
    if(ROOM_STOCK_MODE!=3 && final.first>old) {
        std::vector<Task> next;
        std::vector<unsigned char> used(crop.size());
        for(auto a:answer) if(city[a.cell]<0) {next.push_back(a); used[a.crop]=1;}
        std::vector<std::vector<R23Slot>> slots(B);
        for(int i=0; i<K; ++i) {
            changes+=final.second[i]!=0;
            for(auto a:rooms[i].plan[final.second[i]].jobs) slots[C.e(a.type)].push_back(a);
        }
        int points=0;
        for(int d=2; d<B; ++d) {
            auto& q=slots[d];
            std::sort(q.begin(),q.end(),[](auto a,auto b){
                return std::pair{a.day,a.cell}<std::pair{b.day,b.cell};
            });
            int s=1,at=0;
            for(auto x:q) {
                if(s<x.day) {s=x.day; at=0;}
                bool done=false;
                for(; s<d; ++s,at=0) {
                    const auto& g=C.ids[s*B+d];
                    while(at<int(g.size()) && used[g[at]]) ++at;
                    if(at==int(g.size())) continue;
                    const int j=g[at++];
                    used[j]=1;
                    next.push_back({j,x.cell,x.day});
                    points+=d-s+1;
                    done=true;
                    break;
                }
                discarded+=!done;
            }
        }
        assert(points==final.first && gate_lns::exact_valid(root,t,crop,adj,next));
        answer=std::move(next);
    }
#ifdef AHC023_ROOM_AUDIT
    std::cerr<<"SOFTROOM "<<K<<' '<<old<<' '<<fixed<<' '<<one<<' '<<strong.first<<' '<<best.first<<' '
        <<nodes<<' '<<full<<' '<<changes<<' '<<discarded<<' '
        <<std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-begin).count()<<'\n';
#endif
}
