#ifndef AHC017_PLATOON
#define AHC017_PLATOON 0
#endif
#ifndef AHC017_PLATOON_SIZE
#define AHC017_PLATOON_SIZE 12
#endif
#ifndef AHC017_PLATOON_RATE
#define AHC017_PLATOON_RATE 659
#endif
#ifndef AHC017_PLATOON_ORDER
#define AHC017_PLATOON_ORDER 1
#endif
namespace platoon17 {
struct Meter {int offered=0,tried=0,committed=0,changed=0,abort=0,no_improvement=0,bad=0,
    update=0,rerouted=0,greedy=0,connections=0;I64 gain=0;} met;
struct Live {
    std::vector<Tree> current;
    std::vector<::Patch> cand,saved;
    SearchRng rng{0xfaa9c029a5dd7612ULL};
    explicit Live(int n):current(AHC017_PLATOON?3*n:0),cand(AHC017_PLATOON?n:0),saved(AHC017_PLATOON?n:0) {}
    bool attempt(const Roads& r,const Graph& g,const Sites& sites,std::vector<Tree>& tree,Distances& sys,
        const sparse17::Price& guide,std::vector<int>& x,std::vector<int>& load,bundle17::Bucket& ind,
        std::vector<unsigned>& timestamp,const Proposal& p,TP stop,SearchStats& stats,I64& cost,std::vector<int>& best){
        ++met.offered;
        if(p.da==p.db)return false;
        constexpr int max_size=16;
        static_assert(AHC017_PLATOON_SIZE<=max_size);
        std::array<int,max_size> edge{},former{},insertion{},result{};
        int days[3]{p.da,p.db,-1},nd=2,count=0;
        auto insert=[&](int e){
            if(e<0||count>=AHC017_PLATOON_SIZE)return false;
            if(std::find(edge.begin(),edge.begin()+count,e)!=edge.begin()+count)return false;
            if(std::find(days,days+nd,x[e])==days+nd)return false;
            edge[count]=e;former[count]=x[e];++count;return true;
        };
        insert(p.a);if(p.swap)insert(p.b);
        int length=0;
        if(AHC017_PLATOON>=2){
            I64 price=std::numeric_limits<I64>::max();
            for(int i=0;i<8;++i){
                const int d=rng.next()%r.d;
                if(d==p.da||d==p.db||load[d]>=r.k)continue;
                const I64 q=guide.close_risk(d,p.a)+(p.swap?guide.close_risk(d,p.b):0);
                if(q<price){price=q;days[2]=d;}
            }
            if(days[2]>=0)++nd;
        }
        // Take a coherent two-hop pocket; ordinary warm start and repair
        // do not move this many positions simultaneously.
        for(int q=0;q<count&&count<AHC017_PLATOON_SIZE;++q){
            auto e=g.e[edge[q]];
            for(int v:{e.a,e.b}){
                const int n=g.off[v+1]-g.off[v];
                if(!n)continue;
                const int at=rng.next()%n;
                for(int j=0;j<n&&count<AHC017_PLATOON_SIZE;++j){
                    const auto a=g.adj[g.off[v]+(at+j)%n];
                    if(insert(a.id))++length;
                }
            }
        }
        for(int i=0;i<18&&count<AHC017_PLATOON_SIZE;++i)
            insert(ind.random(days[i%nd],rng));
        if(count<5)return false;
        ++met.tried;
        auto expired=[&]{return !AHC017_FIXED_PROPOSALS&&SearchClock::now()>=stop;};
        auto restore=[&] {for(int i=0;i<count;++i)x[edge[i]]=former[i];};
        if(expired())return false;
        int cap[3]{};
        for(int j=0;j<nd;++j)cap[j]=r.k-load[days[j]];
        std::array<std::pair<I64,int>,max_size> priority{};
        for(int i=0;i<count;++i){
            I64 val=guide.open_gain(former[i],edge[i]);
            const auto e=g.e[edge[i]];
            const int concentration=(g.off[e.a+1]-g.off[e.a])+(g.off[e.b+1]-g.off[e.b]);
            if constexpr(AHC017_PLATOON_ORDER==2)
                val=(I64(1'000'000)/(concentration+1))*50+std::min<I64>(val,1'000'000);
            if constexpr(AHC017_PLATOON_ORDER==3)
                val*=I64(1+rng.next()%8);
            priority[i]={val,i};
        }
        std::sort(priority.begin(),priority.begin()+count,std::greater<>());
        for(int i=0;i<count;++i){insertion[i]=priority[i].second;x[edge[i]]=-1;}
        I64 delta_before=0,relative=0;
        for(int j=0;j<nd;++j){
            int from[16],q=0;
            for(int i=0;i<count;++i)if(former[i]==days[j])from[q++]=edge[i];
            cap[j]+=q;
            for(int i=0;i<sites.count;++i){
                if((i%4)==0&&expired()){++met.abort;restore();return false;}
                const auto& cache=tree[days[j]*sites.count+i];auto& live=current[j*sites.count+i];
                live=cache;
                delta_before+=I64(sites.weight[i])*cache.sum;
                if(q){
                    ::Patch p;
                    bundle17::update(sys,cache,days[j],from,q,nullptr,0,p,stats.update);
                    assert(p.connected);
                    sys.commit(live,p);
                    ++met.update;
                }
                relative+=I64(sites.weight[i])*live.sum;
            }
        }
        for(int p=0;p<count;++p){
            if(expired()){++met.abort;restore();return false;}
            const int k=insertion[p],e=edge[k];
            I64 score=std::numeric_limits<I64>::max();int pick=-1;
            for(int j=0;j<nd;++j)if(cap[j]>0){
                x[e]=days[j];
                I64 delta=0;bool valid=true;
                for(int i=0;i<sites.count;++i){
                    const auto& live=current[j*sites.count+i];auto& z=cand[i];
                    sparse17::ledger(sys,live,days[j],-1,e,z,stats.update);
                    ++met.greedy;
                    if(!z.connected){++met.connections;valid=false;break;}
                    delta+=I64(sites.weight[i])*(z.sum-live.sum);
                    if(delta>score){valid=false;break;}
                }
                if(valid&&(pick<0||std::tuple(delta,-cap[j],j)<std::tuple(score,-cap[pick],pick))){
                    score=delta;pick=j;cand.swap(saved);
                    if(score==0)break;
                }
            }
            if(pick<0){++met.bad;restore();return false;}
            --cap[pick];x[e]=result[k]=days[pick];relative+=score;
            for(int i=0;i<sites.count;++i)sys.commit(current[pick*sites.count+i],saved[i]);
        }
        if(relative>=delta_before||expired()){
            ++met.no_improvement;restore();return false;
        }
        I64 check=0;
        for(int j=0;j<nd;++j)for(int i=0;i<sites.count;++i)
            check+=I64(sites.weight[i])*current[j*sites.count+i].sum;
        assert(check==relative);
        int touched[3]{};
        for(int i=0;i<count;++i)if(result[i]!=former[i]){
            const int from=std::find(days,days+nd,former[i])-days;
            const int to=std::find(days,days+nd,result[i])-days;
            touched[from]=touched[to]=1;
            --load[former[i]];++load[result[i]];bundle17::Set single;
            single.add(edge[i],former[i],result[i]);ind.move(single);
            ++met.changed;
        }
        for(int j=0;j<nd;++j)if(touched[j]){
            ++timestamp[days[j]];
            assert(0<=load[days[j]]&&load[days[j]]<=r.k);
            for(int i=0;i<sites.count;++i)
                tree[days[j]*sites.count+i]=current[j*sites.count+i];
        }
        ++met.committed;met.rerouted+=length;
        ++stats.accepted;cost+=relative-delta_before;met.gain+=delta_before-relative;best=x;
        return true;
    }
};
}
