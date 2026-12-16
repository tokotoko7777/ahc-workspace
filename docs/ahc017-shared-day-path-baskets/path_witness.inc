#ifndef AHC017_SHARE_PATH
#define AHC017_SHARE_PATH 0
#endif
namespace share17 {
struct PathGuide {
    std::array<int,20> sampled{};
    std::vector<Tree> unrestricted;
    explicit PathGuide(int n):unrestricted(AHC017_SHARE_PATH?n:0){sampled.fill(-1);}
    bool sync(Distances& sys,const Sites& s,TP stop){
        for(int i=0;i<s.count;++i)if(sampled[i]!=s.source[i]){
            if(!AHC017_FIXED_PROPOSALS&&SearchClock::now()>=stop)return false;
            const bool good=sys.initialize(unrestricted[i],s.source[i],-10);
            assert(good);sampled[i]=s.source[i];
        }
        return true;
    }
    Window offer(const Roads& r,const Graph& g,const Sites& s,const std::vector<Tree>& current,
        const std::vector<int>& x,const std::vector<int>& load,const bundle17::Bucket& index,
        const sparse17::Price& guide,const Proposal& p,SearchRng& rng){
        Window w;
        int src=-1,selected=0;
        std::array<int,4> previous{};
        I64 best=0;
        for(int i=0;i<13;++i){
            const int day=i<7?p.da:rng.next()%r.d;
            const int k=rng.next()%s.count;
            const int target=rng.next()%g.n;
            const auto& reference=unrestricted[k];
            const int excess=current[day*s.count+k].dist[target]-reference.dist[target];
            if(excess<=0)continue;
            std::array<int,4> blocked{};int count=0;
            for(int v=target;v!=reference.source;){
                const int e=reference.parent[v];assert(e>=0);
                if(x[e]==day){
                    if(count>=4){++count;break;}
                    blocked[count++]=e;
                }
                const auto f=g.e[e];v^=f.a^f.b;
            }
            // If no edge on a fixed unrestricted geodesic is closed,
            // that path witnesses zero excess (up to no floating point).
            assert(count>0);
            if(count<2||count>3)continue;
            const I64 merit=I64(excess)*s.weight[k]*(count==2?3:2);
            if(merit>best){best=merit;src=day;previous=blocked;selected=count;}
        }
        if(src<0)return w;
        ++profile.path_witness;
        profile.path_excess+=best;
        w.date[w.q++]=src;
        for(int i=0;i<selected;++i)w.edge[w.n++]=previous[i];
        int day[2]{-1,-1};I64 prices[2]{INF,INF};
        auto price_day=[&](int d){
            if(d==src)return;
            for(int j=0;j<2;++j)if(day[j]==d)return;
            I64 risk=0;for(int k=0;k<selected;++k)risk+=guide.close_risk(d,w.edge[k]);
            const int s=r.k-load[d];
            // Prefer sufficiently open receivers when otherwise comparable;
            // a full date remains eligible through its victim edge.
            risk+=I64(std::max(0,selected-s))*r.n/3;
            if(risk<prices[0]){day[1]=day[0];prices[1]=prices[0];day[0]=d;prices[0]=risk;}
            else if(risk<prices[1]){day[1]=d;prices[1]=risk;}
        };
        price_day(p.db);
        for(int j=0;j<9;++j)price_day(rng.next()%r.d);
        for(int j=0;j<2;++j)if(day[j]>=0)w.date[w.q++]=day[j];
        if(w.q<2){w.q=0;return w;}
        // Include a potential victim in each tight receiver; adjust the
        // number of opened source roads only through exact selected masks.
        for(int j=1;j<w.q&&w.n<4;++j){
            const int d=w.date[j];
            int e=-1;I64 aux=std::numeric_limits<I64>::min();
            for(int k=0;k<5;++k){
                const int f=sample(index,d,w,rng);if(f<0)continue;
                const I64 q=guide.open_gain(d,f)-I64(1800)*guide.close_risk(src,f);
                if(q>aux){aux=q;e=f;}
            }
            if(e>=0)w.edge[w.n++]=e;
        }
        if(w.n<3){w.q=0;return w;}
        for(int j=0;j<w.q;++j){
            int d=w.date[j];
            for(int k=0;k<w.n;++k)if(x[w.edge[k]]==d)w.old[j]|=1<<k;
            w.room[j]=r.k-load[d]+__builtin_popcount(unsigned(w.old[j]));
            w.allowed[j]=w.full();
        }
        return w;
    }
};
}
