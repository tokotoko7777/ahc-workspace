static std::optional<Board> repair(const Layout& h,const std::vector<char>& fixed,
          const std::vector<std::vector<int>>& loc,const std::vector<Pair>& pairs,
          const std::vector<std::pair<int,int>>& offs,const Board& board,const Space& now,
          int s,int amp,double target,Steady::time_point stop){
    const int N=loc.size(),D=offs.size(),M=h.M;
    if(target<=0)return {};
    Levels lv;lv.build(amp,s,true,&board.palette);
    std::array<int,1001> color;color.fill(-1);
    for(int i=0;i<lv.k;++i)color[lv.t[i]]=i;
    std::vector<int> t=board.t;
    std::vector<std::vector<std::pair<int,int>>> rev(M);
    for(int i=0;i<N;++i)for(int d=0;d<D;++d)rev[loc[i][d]].emplace_back(i,d);
    std::vector<double> val(N*N),diff(N*N),weight;
    for(auto [x,y]:offs)weight.push_back(11./(10+abs(x)+abs(y)));
    auto key=[&](int a,int b){return std::max(a,b)*N+std::min(a,b);};
    for(int i=0;i<int(pairs.size());++i)val[key(pairs[i].i,pairs[i].j)]=now.pair[i];
    auto penalty=[&](double v){const double z=std::max(0.,1-v/target);return z*z;};
    const long long cap=board.e;long long current=cap;
    int candidates=0,applied=0;
    std::vector<unsigned char> marked(N*N),offered(M*2);
    std::vector<int> touched,offers,focus;
    auto scan=[&](int v,int next){
        touched.clear();
        const int prev=color[t[v]];
        for(auto [i,d]:rev[v])for(int j=0;j<N;++j)if(i!=j){
            const int e=key(i,j),b=color[t[loc[j][d]]];
            assert(prev>=0&&b>=0);
            if(!marked[e]){marked[e]=1;touched.push_back(e);diff[e]=0;}
            diff[e]+=weight[d]*(lv.distance[next][b]-lv.distance[prev][b]);
        }
    };
    for(int round=0;round<24;++round){
        if(Steady::now()>=stop)return {};
        focus.clear();
        for(const auto& p:pairs){
            const int e=key(p.i,p.j);
            if(val[e]<target-1e-12)focus.push_back(e);
        }
        const int m=std::min(12,int(focus.size()));
        if(!m)break;
        std::partial_sort(focus.begin(),focus.begin()+m,focus.end(),[&](int a,int b){
            return std::pair{val[a],a}<std::pair{val[b],b};
        });
        offers.clear();
        auto offer=[&](int id){if(!offered[id])offered[id]=1,offers.push_back(id);};
        for(int k=0;k<m;++k){
            const int i=focus[k]/N,j=focus[k]%N;
            for(int d=0;d<D;++d){
                const int a=loc[i][d],b=loc[j][d];
                if(t[a]>=t[b])offer(2*a+1),offer(2*b);
                if(t[a]<=t[b])offer(2*a),offer(2*b+1);
            }
        }
        double best=1e-12;int at=-1,cBest=-1;long long change=0;
        for(int id:offers){
            offered[id]=0;
            const int p=id/2,prev=color[t[p]],q=prev+(id&1?1:-1);
            assert(prev>=0);
            if(q<0||q>=lv.k)continue;
            long long e=0;
            for(int x:h.near[p]){
                const long long a=lv.t[q]-t[x],b=t[p]-t[x];
                e+=a*a-b*b;
            }
            if(current+e>cap)continue;
            if((candidates++&31)==0&&Steady::now()>=stop)return {};
            scan(p,q);
            double gain=0;
            for(int f:touched){gain+=penalty(val[f])-penalty(val[f]+diff[f]);marked[f]=0;}
            if(gain>best||(at>=0&&gain==best&&e<change)){best=gain;at=p;cBest=q;change=e;}
        }
        if(at<0)break;
        scan(at,cBest);
        for(int e:touched){val[e]+=diff[e];marked[e]=0;}
        t[at]=lv.t[cBest];current+=change;++applied;
    }
#ifdef AHC022_DIP_TRACE
    std::cerr<<"DIP_REPAIR "<<applied<<' '<<candidates<<' '<<cap<<' '<<current<<'\n';
#endif
    if(!applied)return {};
    auto z=palette(h,fixed,amp,std::vector<double>(t.begin(),t.end()));
    assert(z.e<=cap);
    return z;
}
