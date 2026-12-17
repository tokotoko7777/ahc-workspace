// AHC022 separate post-layout risk-tail experiment.
#ifndef AHC022_POST_TAIL
#define AHC022_POST_TAIL 0
#endif
#ifndef AHC022_POST_MS
#define AHC022_POST_MS 20
#endif
static_assert(0<=AHC022_POST_TAIL && AHC022_POST_TAIL<=2);
#if AHC022_POST_TAIL
struct PostStats22 { double weak=0,row_debt=0,pool_tail=0,rate_tail=0; };
struct PostMetric22 { double pool=0,rate_debt=0; };
struct PostUse22{ int pair,offset,other; };
static PostStats22 addPostTail(const Layout& h,const std::vector<std::vector<int>>& loc,
        const std::vector<Pair>& pairs,const std::vector<std::pair<int,int>>& offs,
        Board& board,const Board& flat,const Space& baseline,const Space& uniform,
        int s,int amp,Steady::time_point stop){
    const int N=int(loc.size()),D=int(offs.size()),P=int(pairs.size());
    assert(D>=9&&D<=32&&P>=12&&N<=100);
    PostStats22 finish{baseline.weakest,baseline.debt,0.,0.};
    if(Steady::now()>=stop||board.palette.size()!=17)return finish;
    Levels lv;lv.build(amp,s,true,&board.palette);
    std::array<int,1001> paletteMap;paletteMap.fill(-1);
    for(int c=0;c<lv.k;++c)paletteMap[lv.t[c]]=c;
    const double INF=1e90;
    constexpr double goal=6.907755278982137052;
    std::array<double,32> poolFee{},invFee{};
    for(int k=0;k<D;++k){
        auto [y,x]=offs[k];const double fee=10+std::abs(y)+std::abs(x);
        poolFee[k]=11./fee;invFee[k]=.01/fee;
    }
    std::vector<std::array<double,32>> dist(P);
    std::vector<PostMetric22> m(P);
    auto eval=[&](int e){
        double q=0.,w=0.,b=0.;
        for(int k=0;k<D;++k){
            const double a=dist[e][k];q+=a*poolFee[k];
            if(k<9)w+=a;
            b=std::max(b,a*invFee[k]);
        }
        m[e]={q,b>0.?std::max(0.,goal-2*w)/b:INF};
    };
    for(int e=0;e<P;++e){
        const int a=pairs[e].i,b=pairs[e].j;
        for(int k=0;k<D;++k){
            const int x=paletteMap[board.t[loc[a][k]]],y=paletteMap[board.t[loc[b][k]]];
            assert(x>=0&&y>=0);
            dist[e][k]=lv.distance[x][y];
        }
        eval(e);
    }
    std::vector<double> pbuf(P),rbuf(P);
    auto all=[&](bool only_guard=false){
        PostStats22 v{INF,0.,0.,0.};
        std::array<double,100> nearest;nearest.fill(INF);
        for(int e=0;e<P;++e){
            const auto [q,r]=m[e];
            int a=pairs[e].i,b=pairs[e].j;
            nearest[a]=std::min(nearest[a],q);nearest[b]=std::min(nearest[b],q);
            if(!only_guard){
                pbuf[e]=1/std::max(1e-9,q);rbuf[e]=r;
            }
        }
        for(int i=0;i<N;++i){
            v.weak=std::min(v.weak,nearest[i]);
            v.row_debt+=1/std::max(1e-9,nearest[i]);
        }
        if(!only_guard){
            auto tail=[](std::vector<double>& z){
                std::nth_element(z.begin(),z.end()-12,z.end());
                return std::accumulate(z.end()-12,z.end(),0.)/12.;
            };
            v.pool_tail=tail(pbuf);v.rate_tail=tail(rbuf);
        }
        return v;
    };
    finish=all();
    const auto before=finish;
    std::vector<int> ranked(P);
    std::iota(ranked.begin(),ranked.end(),0);
    std::vector<uint8_t> support(h.M);
    auto lend=[&](bool pool){
        std::partial_sort(ranked.begin(),ranked.begin()+6,ranked.end(),[&](int a,int b){
            return pool ? std::pair{m[a].pool,a}<std::pair{m[b].pool,b}
                        : std::pair{-m[a].rate_debt,a}<std::pair{-m[b].rate_debt,b};
        });
        for(int z=0;z<6;++z){
            const int e=ranked[z],a=pairs[e].i,b=pairs[e].j;
            std::array<int,32> v{};
            std::iota(v.begin(),v.begin()+D,0);
            std::partial_sort(v.begin(),v.begin()+3,v.begin()+D,[&](int k,int f){
                return std::pair{-dist[e][k]*invFee[k],k}<std::pair{-dist[e][f]*invFee[f],f};
            });
            for(int i=0;i<3;++i){
                support[loc[a][v[i]]]=1;support[loc[b][v[i]]]=1;
            }
        }
    };
    lend(true);lend(false);
    std::vector<std::vector<PostUse22>> back(h.M);
    std::vector<int> cells;
    for(int i=0;i<h.M;++i)if(support[i])cells.push_back(i);
    for(int e=0;e<P;++e){
        const int a=pairs[e].i,b=pairs[e].j;
        for(int k=0;k<D;++k){
            const int u=loc[a][k],v=loc[b][k];
            if(support[u])back[u].push_back({e,k,v});
            if(support[v])back[v].push_back({e,k,u});
        }
    }
    auto apply=[&](int p,int x){
        int prev=-1;
        for(auto [e,k,b]:back[p]){
            if(prev!=-1&&prev!=e)eval(prev);
            dist[e][k]=lv.distance[x][paletteMap[board.t[b]]];
            prev=e;
        }
        if(prev!=-1)eval(prev);
    };
    auto obj=[](const PostStats22& z){return AHC022_POST_TAIL==1?z.pool_tail:z.rate_tail;};
    const long long cap=board.e;
    int offered=0,feasible=0,changed=0;
    for(int round=0;round<4;++round){
        if(Steady::now()>=stop)break;
        int win=-1,win_color=-1;
        long long de=0;
        double best=obj(finish);
        const double eps=1e-11*std::max(1.,best);
        auto keep=finish;
        for(int p:cells){
            if(Steady::now()>=stop)break;
            const int prev=paletteMap[board.t[p]];
            assert(prev>=0);
            for(int x:{prev-1,prev+1}){
                if(x<0||x>=lv.k)continue;
                long long z=0;
                for(int q:h.near[p]){
                    const long long a=lv.t[x]-board.t[q],b=board.t[p]-board.t[q];
                    z+=a*a-b*b;
                }
                ++offered;
                if(board.e+z>cap||double(board.e+z)<.99*flat.e)continue;
                apply(p,x);
                const auto guard=all(true);
                if(guard.weak+1e-12>=.97*uniform.weakest&&guard.row_debt<=1.01*uniform.debt+1e-10){
                    ++feasible;
                    const auto a=all();
                    if(obj(a)<best-eps){
                        best=obj(a);keep=a;win=p;win_color=x;de=z;
                    }
                }
                apply(p,prev);
            }
        }
        if(win<0)break;
        apply(win,win_color);
        board.t[win]=lv.t[win_color];board.e+=de;
        finish=keep;
        ++changed;
#ifdef AHC022_POST_TAIL_AUDIT
        assert(h.energy(board.t)==board.e);
        const auto audit=information(loc,pairs,offs,board,s,amp);
        assert(std::abs(audit.weakest-finish.weak)<1e-10);
        assert(std::abs(audit.debt-finish.row_debt)<1e-8);
#endif
    }
    assert(board.e<=cap);
#ifdef AHC022_DIP_TRACE
    std::cerr<<"DIP_POST "<<AHC022_POST_TAIL<<' '<<cells.size()<<' '<<offered<<' '<<feasible<<' '<<changed
             <<' '<<cap<<' '<<board.e<<' '<<std::setprecision(15)
             <<before.pool_tail<<' '<<before.rate_tail<<' '<<finish.pool_tail<<' '<<finish.rate_tail<<'\n';
#else
    (void)before;
#endif
    return finish;
}
#endif
