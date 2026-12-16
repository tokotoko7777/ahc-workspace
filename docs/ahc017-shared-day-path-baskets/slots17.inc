#ifndef AHC017_SLOTS
#define AHC017_SLOTS 0
#endif
#ifndef AHC017_SLOTS_RATE
#define AHC017_SLOTS_RATE 583
#endif
#ifndef AHC017_SLOTS_BUDGET
#define AHC017_SLOTS_BUDGET 35
#endif
namespace slots17 {
constexpr I64 INF=share17::INF;
struct State {
    int n=0,k=0;
    std::array<int,6> edges{},was{};
    std::array<int,4> days{},old{},slots{};
    unsigned full()const{return (1u<<n)-1;}
    bool valid(int d,unsigned mask)const{return __builtin_popcount(mask)==slots[d];}
};
struct Best {
    I64 cost=INF;
    std::array<unsigned,4> masks{};
};
struct Cell {I64 lower=0,value=INF;bool done=false;};
using Cost=std::array<std::array<Cell,64>,4>;
struct Stats{
    int trigger=0,proposed=0,total=0,full=0,abort=0,cap=0,reroute=0,same=0,three=0,four=0,exact=0,roots=0,cut=0,early=0,loop=0,relaxed=0;
    I64 gain=0;
} stat;
Best optimize(const State& state,const Cost& cost,bool optimistic){
    std::array<I64,64> dp{},next{};
    std::array<std::array<int,64>,4> step{};
    dp.fill(INF);dp[0]=0;
    for(int i=0;i<state.k;++i){
        next.fill(INF);step[i].fill(-1);
        for(unsigned mask=0;mask<=state.full();++mask)if(dp[mask]<INF){
            const unsigned left=state.full()^mask;
            for(unsigned add=left;add;add=(add-1)&left){
                if(!state.valid(i,add))continue;
                const auto& node=cost[i][add];
                const I64 v=node.done?node.value:(optimistic?node.lower:INF);
                if(v>=INF)continue;
                if(dp[mask]+v<next[mask|add]){next[mask|add]=dp[mask]+v;step[i][mask|add]=add;}
            }
        }
        dp=next;
    }
    Best out;
    out.cost=dp[state.full()];
    if(out.cost<INF){
        unsigned mask=state.full();
        for(int i=state.k;i--;){
            int here=step[i][mask];assert(here>=0);
            out.masks[i]=here;mask^=here;
        }
        assert(!mask);
    }
    return out;
}
template<class Eval> Best exact_slots(const State& s,Cost& cost,Eval evaluate,int budget){
    for(int d=0;d<s.k;++d)
        for(unsigned j=0;j<=s.full();++j)
            if(!s.valid(d,j))cost[d][j]={INF,INF,true};
    while(true){
        auto plan=optimize(s,cost,true);++stat.loop;
        if(plan.cost>=0){++stat.full;return plan;}
        int which=-1;std::tuple<int,I64> merit{};
        for(int d=0;d<s.k;++d){
            const unsigned j=plan.masks[d];const auto& v=cost[d][j];
            if(v.done)continue;
            const auto m=std::tuple(__builtin_popcount(j&~unsigned(s.old[d])),-v.lower);
            if(which<0||m>merit){which=d;merit=m;}
        }
        if(which<0){++stat.full;return plan;}
        if(budget--<=0){++stat.cap;return optimize(s,cost,false);}
        auto& v=cost[which][plan.masks[which]];
        const auto x=evaluate(which,plan.masks[which]);if(!x){++stat.abort;return {};}
        assert(*x>=v.lower);
        v.value=*x;v.done=true;
    }
}
struct Transaction{
    const State& s;
    std::vector<int>& time;
    explicit Transaction(const State& p,std::vector<int>& t):s(p),time(t) {}
    ~Transaction(){for(int i=0;i<s.n;++i)time[s.edges[i]]=s.was[i];}
    void apply(int j,unsigned mask){
        for(int k=0;k<s.n;++k)time[s.edges[k]]=(mask>>k&1u)?s.days[j]:-1;
    }
};
struct Model {
    const State& s;
    const Sites& sites;
    const std::vector<Tree>& trees;
    Distances& sys;
    Transaction& tx;
    UpdateStats& stat_update;
    TP stop;bool observe=true;bool timed=true;
    std::optional<I64> exact(int row,unsigned mask,::Patch* keep=nullptr){
        if(mask==unsigned(s.old[row]))return 0;
        const int day=s.days[row];
        int op[4],cl[4],no=0,nc=0;
        for(unsigned b=unsigned(s.old[row])&~mask;b;b&=b-1)op[no++]=s.edges[__builtin_ctz(b)];
        for(unsigned b=mask&~unsigned(s.old[row]);b;b&=b-1)cl[nc++]=s.edges[__builtin_ctz(b)];
        assert(no<=2&&nc<=2);
        tx.apply(row,mask);
        if(observe)++stat.exact;
        I64 value=0;::Patch temp;
        for(int k=0;k<sites.count;++k){
            if(timed&&(k%4)==0&&SearchClock::now()>=stop)return std::nullopt;
            if(observe)++stat.roots;
            const auto& tree=trees[day*sites.count+k];
            auto& stage=keep?keep[k]:temp;
            if(no<=1&&nc<=1)
                sparse17::ledger(sys,tree,day,no?op[0]:-1,nc?cl[0]:-1,stage,stat_update);
            else bundle17::update(sys,tree,day,op,no,cl,nc,stage,stat_update);
            if(!stage.connected){if(observe)++stat.cut;return INF;}
            value+=I64(sites.weight[k])*(stage.sum-tree.sum);
        }
        return value;
    }
    bool init(Cost& c,bool accurate){
        for(int d=0;d<s.k;++d){
            I64 release[64]{},individual[6]{};
            const unsigned full=s.old[d];
            unsigned choices=full;
            for(int j=0;j<s.n;++j)if(full>>j&1u)
                individual[j]=share17::single_release_floor(sys.g,sites,trees.data()+s.days[d]*sites.count,s.edges[j]);
            for(unsigned b=choices;;b=(b-1)&choices){
                for(unsigned q=full&~b;q;q&=q-1)release[b]+=individual[__builtin_ctz(q)];
                if(accurate&&b!=full){
                    auto z=exact(d,b);if(!z)return false;
                    assert(*z>=release[b]&&*z<=0);
                    release[b]=*z;if(observe)++stat.relaxed;
                }
                if(!b)break;
            }
            for(unsigned mask=0;mask<=s.full();++mask){
                c[d][mask]={release[mask&full],INF,false};
            }
            c[d][full]={0,0,true};
        }
        return true;
    }
};
struct Live {
    std::vector<::Patch> pending;
    SearchRng rng{0xd79f9a0029946f2dull};
    explicit Live(int n):pending(AHC017_SLOTS?4*n:0){}
    State make(const Roads& r,const Graph& g,const std::vector<int>& x,const bundle17::Bucket& index,
               const sparse17::Price& guide,const Proposal& p){
        State out;
        if(p.da==p.db)return out;
        auto add_day=[&](int d){
            if(out.k<4&&std::find(out.days.begin(),out.days.begin()+out.k,d)==out.days.begin()+out.k)
                out.days[out.k++]=d;
        };
        add_day(p.da);add_day(p.db);
        std::array<I64,32> local{};
        for(const int e:{p.a,p.swap?p.b:p.a}){
            auto a=g.e[e];
            for(int v:{a.a,a.b})for(int j=g.off[v];j<g.off[v+1];++j){
                const auto f=g.adj[j];
                if(f.id==e)continue;
                ++local[x[f.id]];
            }
        }
        for(int i=0;i<2;++i){
            int day=-1;I64 best=std::numeric_limits<I64>::min();
            for(int d=0;d<r.d;++d){
                if(index.lists[d].empty()||std::find(out.days.begin(),out.days.begin()+out.k,d)!=out.days.begin()+out.k)continue;
                const I64 m=local[d]*I64(100'000)-guide.close_risk(d,p.a);
                if(m>best){best=m;day=d;}
            }
            if(day>=0)add_day(day);
        }
        if(out.k<4){out.k=0;return out;}
        for(int j=0;j<out.k;++j)out.slots[j]=(j==0||j==1&&AHC017_SLOTS>=2)?2:1;
        auto insert=[&](int d,int e){
            if(e<0||x[e]!=out.days[d]||std::find(out.edges.begin(),out.edges.begin()+out.n,e)!=out.edges.begin()+out.n)
                return false;
            out.edges[out.n]=e;out.was[out.n]=x[e];out.old[d]|=1<<out.n;
            ++out.n;return true;
        };
        insert(0,p.a);if(p.swap)insert(1,p.b);
        for(int d=0;d<out.k;++d){
            const int day=out.days[d];const auto& bucket=index.lists[day];
            if(int(bucket.size())<out.slots[d]){out.k=0;return out;}
            while(__builtin_popcount(unsigned(out.old[d]))<out.slots[d]){
                int win=-1;I64 high=std::numeric_limits<I64>::min();
                const auto consider=[&](int e,int local){
                    if(x[e]!=day||std::find(out.edges.begin(),out.edges.begin()+out.n,e)!=out.edges.begin()+out.n)return;
                    I64 worth=guide.open_gain(day,e)+I64(local)*200'000;
                    const int opposite=out.days[d==0?1:0];
                    worth-=1200*guide.close_risk(opposite,e);
                    if(worth>high){high=worth;win=e;}
                };
                for(int j=0;j<5;++j)consider(bucket[rng.next()%bucket.size()],0);
                for(int i=0;i<std::min(3,out.n);++i){
                    auto e=g.e[out.edges[i]];
                    for(int v:{e.a,e.b})for(int j=g.off[v];j<g.off[v+1];++j)
                        consider(g.adj[j].id,1);
                }
                if(win<0)for(int e:bucket){consider(e,0);if(win>=0)break;}
                if(!insert(d,win)){out.k=0;return out;}
            }
        }
        return out;
    }
    bool propose(const Roads& r,const Graph& g,const Sites& sites,std::vector<Tree>& trees,Distances& sys,
                 const sparse17::Price& guide,std::vector<int>& x,bundle17::Bucket& index,
                 std::vector<unsigned>& epoch,const Proposal& p,TP stop,SearchStats& stats,I64& cost,std::vector<int>& best){
        ++stat.trigger;
        const auto w=make(r,g,x,index,guide,p);
        if(w.k==0)return false;
        ++stat.proposed;
        Best found;
        {
            Transaction tx(w,x);
            Model score{w,sites,trees,sys,tx,stats.update,stop,true,!AHC017_FIXED_PROPOSALS};
            Cost t;
            if(!score.init(t,true)){++stat.abort;return false;}
            found=exact_slots(w,t,[&](int d,unsigned mask){return score.exact(d,mask);},AHC017_SLOTS_BUDGET);
            if(found.cost>=0)return false;
            I64 total=0;
            for(int d=0;d<w.k;++d)if(found.masks[d]!=unsigned(w.old[d])){
                auto v=score.exact(d,found.masks[d],pending.data()+d*sites.count);
                if(!v){++stat.abort;return false;}
                assert(*v<INF);total+=*v;
            }
            assert(total==found.cost);
        }
        if(!AHC017_FIXED_PROPOSALS&&SearchClock::now()>=stop){++stat.abort;return false;}
        int moves=0;
        for(int d=0;d<w.k;++d)if(found.masks[d]!=unsigned(w.old[d])){
            const int date=w.days[d];++epoch[date];
            stat.same+=w.slots[d]>1;
            for(unsigned b=found.masks[d];b;b&=b-1){
                const int i=__builtin_ctz(b),e=w.edges[i];
                if(x[e]!=date){
                    bundle17::Set one;
                    one.add(e,x[e],date);one.apply(x);index.move(one);
                    ++moves;
                }
            }
            for(int i=0;i<sites.count;++i)sys.commit(trees[date*sites.count+i],pending[d*sites.count+i]);
        }
        assert(moves>=2);stat.reroute+=moves;stat.three+=moves>=3;stat.four+=moves>=4;
        ++stat.total;stat.gain-=found.cost;
        ++stats.accepted;cost+=found.cost;best=x;
        return true;
    }
};
}
