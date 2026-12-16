#ifndef AHC017_PAIR_RESET
#define AHC017_PAIR_RESET 0
#endif
#ifndef AHC017_PAIR_RESET_RATE
#define AHC017_PAIR_RESET_RATE 3509
#endif
#ifndef AHC017_PAIR_RESET_SORT
#define AHC017_PAIR_RESET_SORT 0
#endif
namespace reset17 {
struct Profile{int attempt=0,legal=0,wins=0,moved=0,unplaced=0,expired=0,root_stop=0,
    branch=0,cuts=0,growth=0,base_build=0,chosen_late=0;I64 gain=0;} profile;
struct Reset {
    std::vector<Tree> base,work;
    std::vector<::Patch> trial,chosen;
    std::array<int,20> labels{};
    SearchRng rng{0x693eda77ae55bac1ull};
    explicit Reset(int n):base(AHC017_PAIR_RESET?n:0),work(AHC017_PAIR_RESET?2*n:0),
        trial(AHC017_PAIR_RESET?n:0),chosen(AHC017_PAIR_RESET?n:0){labels.fill(-1);}
    bool sync(Distances& sys,const Sites& s,TP stop){
        for(int i=0;i<s.count;++i)if(labels[i]!=s.source[i]){
            if(!AHC017_FIXED_PROPOSALS&&SearchClock::now()>=stop)return false;
            assert(sys.initialize(base[i],s.source[i],-20));
            labels[i]=s.source[i];++profile.base_build;
        }
        return true;
    }
    bool try_for(const Roads& r,const Graph& g,const Sites& s,std::vector<Tree>& trees,Distances& sys,
        sparse17::Price& guide,std::vector<int>& x,std::vector<int>& load,bundle17::Bucket& bucket,
        std::vector<unsigned>& epoch,const Proposal& p,TP stop,SearchStats& stats,I64& cost,std::vector<int>& best){
        ++profile.attempt;
        auto expired=[&]{return !AHC017_FIXED_PROPOSALS&&SearchClock::now()>=stop;};
        if(!sync(sys,s,stop))return false;
        int days[]{p.da,p.db};
        if(days[0]==days[1])return false;
        if constexpr(AHC017_PAIR_RESET>=2){
            // Pick costly workers rather than retrying arbitrary local swaps.
            I64 day_score[32]{};
            for(int d=0;d<r.d;++d)for(int i=0;i<s.count;++i)
                day_score[d]+=I64(s.weight[i])*(trees[d*s.count+i].sum-base[i].sum);
            for(int j=0;j<6;++j){
                const int d=rng.next()%r.d;
                const int k=j&1;
                if(d!=days[k^1]&&day_score[d]>day_score[days[k]])days[k]=d;
            }
        }
        const int a=bucket.lists[days[0]].size(),b=bucket.lists[days[1]].size();
        const int limits[2]{AHC017_PAIR_RESET==3?a:r.k,AHC017_PAIR_RESET==3?b:r.k};
        if(a==0||b==0)return false;
        struct Item {I64 key;int edge,old;};
        std::vector<Item> items;items.reserve(a+b);
        for(int k=0;k<2;++k)for(int e:bucket.lists[days[k]]){
            I64 price=guide.open_gain(days[k],e);
            const auto q=g.e[e];
            if constexpr(AHC017_PAIR_RESET_SORT) {
                I64 cap=0;
                for(int i=0;i<s.count;++i){
                    const auto& t=base[i];
                    const int child=t.parent[q.a]==e?q.a:t.parent[q.b]==e?q.b:-1;
                    if(child>=0)cap+=I64(s.weight[i])*(t.tout[child]-t.tin[child]);
                }
                price=350*cap+std::min<I64>(2'000'000,price);
            }
            items.push_back({price,e,days[k]});
        }
        std::sort(items.begin(),items.end(),[](const Item& x,const Item& y){
            return std::pair(x.key,x.edge)>std::pair(y.key,y.edge);
        });
        auto restore=[&]{for(const auto& e:items)x[e.edge]=e.old;};
        for(const auto& e:items)x[e.edge]=-1;
        int size[2]{};
        I64 baseline=0,new_cost=0;
        for(int k=0;k<2;++k)for(int i=0;i<s.count;++i){
            baseline+=I64(s.weight[i])*trees[days[k]*s.count+i].sum;
            work[k*s.count+i]=base[i];
            new_cost+=I64(s.weight[i])*base[i].sum;
        }
        if(new_cost>=baseline){++profile.growth;restore();return false;}
        for(const auto& item:items){
            if(expired()){++profile.expired;restore();return false;}
            const int e=item.edge;
            I64 better=std::numeric_limits<I64>::max();int d=-1;
            int first=size[1]<size[0]?1:0;
            for(int j=0;j<2;++j){
                const int k=first^j;
                if(size[k]>=limits[k])continue;
                x[e]=days[k];
                I64 inc=0;bool legal=true;
                ++profile.branch;
                for(int i=0;i<s.count;++i){
                    const Tree& t=work[k*s.count+i];auto& out=trial[i];
                    sparse17::ledger(sys,t,days[k],-1,e,out,stats.update);
                    if(!out.connected){++profile.cuts;legal=false;break;}
                    inc+=I64(s.weight[i])*(out.sum-t.sum);
                    if(inc>better||new_cost+inc>=baseline){++profile.root_stop;legal=false;break;}
                }
                if(legal&&(d<0||std::pair(inc,size[k])<std::pair(better,size[d]))){
                    better=inc;d=k;trial.swap(chosen);
                    if(better==0)break;
                }
            }
            if(d<0){++profile.unplaced;restore();return false;}
            ++size[d];x[e]=days[d];new_cost+=better;
            for(int i=0;i<s.count;++i)sys.commit(work[d*s.count+i],chosen[i]);
        }
        ++profile.legal;
        if(new_cost>=baseline||expired()){++profile.growth;restore();return false;}
        I64 check=0;
        for(int j=0;j<2;++j)for(int i=0;i<s.count;++i)check+=I64(s.weight[i])*work[j*s.count+i].sum;
        assert(check==new_cost);
        for(const auto& item:items)if(x[item.edge]!=item.old){
            bundle17::Set row;row.add(item.edge,item.old,x[item.edge]);bucket.move(row);++profile.moved;
        }
        for(int j=0;j<2;++j){
            const int day=days[j];++epoch[day];load[day]=size[j];assert(size[j]<=r.k);
            for(int i=0;i<s.count;++i)trees[day*s.count+i]=work[j*s.count+i];
        }
        ++profile.wins;profile.gain+=baseline-new_cost;++stats.accepted;
        cost+=new_cost-baseline;best=x;return true;
    }
};
}
