#ifndef AHC017_COMPOUND
#define AHC017_COMPOUND 0  // 1: 2/1/1 assignment; 2: directed three-cycle
#endif
#ifndef AHC017_COMPOUND_REFIT
#define AHC017_COMPOUND_REFIT 0
#endif
#ifndef AHC017_COMPOUND_EVAL_CAP
#define AHC017_COMPOUND_EVAL_CAP 0
#endif
#ifndef AHC017_COMPOUND_INTERVAL
#define AHC017_COMPOUND_INTERVAL 40
#endif
#ifndef AHC017_COMPOUND_START
#define AHC017_COMPOUND_START 2900
#endif
namespace compound17 {
struct Metrics {
    int calls=0,eligible=0,evals=0,disconnected=0,guesses=0,certified=0,
        accepted=0,three=0,timeout=0, replay_terms=0,anchors=0;
    I64 gain=0,nanoseconds=0;
};
struct Packing {
    std::array<int,3> day{};
    std::array<int,4> edge{};
    int mode=0;
    static constexpr int occupied(int mode,int d){
        return mode==1 ? (d==0?3:d==1?4:8) : (1<<d);
    }
};
struct Cost {
    I64 delta=0;
    bool ok=true;
};
struct Choice {
    int mask[3]{};
    I64 delta=0;
    bool changed()const{return delta<0;}
};
template<class Lookup>
Choice select(int arm,Lookup price,Metrics& log){
    Choice out;
    auto add=[&](int a,int b,int c){
        ++log.guesses;
        const Cost x=price(0,a),y=price(1,b),z=price(2,c);
        if(!x.ok||!y.ok||!z.ok)return;
        ++log.certified;
        const I64 score=x.delta+y.delta+z.delta;
        if(score<out.delta)out={ {a,b,c},score};
    };
    if(arm==1){
        for(int a=1;a<16;++a)if(__builtin_popcount(unsigned(a))==2)
            for(int b=1;b<16;b*=2)if(!(a&b))add(a,b,15^a^b);
    }else{
        add(2,4,1);add(4,1,2);
    }
    return out;
}

struct Work {
    const Graph& g;
    const Sites& sources;
    std::vector<int>& x;
    std::vector<Tree>& trees;
    Distances& system;
    bundle17::Bucket& slots;
    const sparse17::Price& guide;
    std::vector<::Patch> temporary,replay;
    std::vector<I64> day_total;
    Metrics& stats;
    SearchRng rng{0x6317052f841a96d3ULL};
    std::vector<std::vector<int>> bypass;
    std::vector<unsigned char> precomputed;
    std::vector<int> distance,parents,settled;
    DualDayIndex dual;
    std::vector<int> path_parent,path_in;
    std::vector<int> path(int day,int incoming,int omitted=-1){
        const auto [s,t]=dual.faces[incoming];
        if(s==t)return {-1}; // A dual loop is a primal bridge: cannot reassign.
        ++dual.stamp;
        dual.seen[s]=dual.stamp;dual.queue[0]=s;int end=1;
        for(int i=0;i<end;++i){
            const int u=dual.queue[i];
            for(auto [v,e]:dual.adj[u])if(e!=omitted&&x[e]==day&&dual.seen[v]!=dual.stamp){
                dual.seen[v]=dual.stamp;path_parent[v]=u;path_in[v]=e;
                if(v==t){
                    std::vector<int> out;
                    for(int w=t;w!=s;w=path_parent[w])out.push_back(path_in[w]);
                    return out;
                }
                dual.queue[end++]=v;
            }
        }
        return {};
    }
    Work(const Graph& graph,const Sites& s,std::vector<int>& day,std::vector<Tree>& c,Distances& sys,
         bundle17::Bucket& bucket,const sparse17::Price& gp,Metrics& log,
         const std::vector<std::pair<int,int>>& xy)
         :g(graph),sources(s),x(day),trees(c),system(sys),slots(bucket),guide(gp),
          temporary(s.count),replay(3*s.count),day_total(g.d),stats(log){
        if(AHC017_COMPOUND_REFIT==1){bypass.resize(g.m);precomputed.resize(g.m);}
        if(AHC017_COMPOUND_REFIT>=2)dual.build(g.e,xy);
        if(AHC017_COMPOUND_REFIT==3){
            path_parent.resize(dual.adj.size());path_in.resize(dual.adj.size());
        }
        for(int d=0;d<g.d;++d)for(int j=0;j<s.count;++j)day_total[d]+=I64(s.weight[j])*trees[d*s.count+j].sum;
    }
    I64 pressure(int day,int id)const{
        // Both arms use the same live distance violation × weight criterion.
        return guide.open_gain(day,id);
    }
    int shared_detour(int day,int anchor){
        if(!precomputed[anchor]){
            precomputed[anchor]=1;
            const auto& r=guide.r;
            const auto v=g.e[anchor];
            r.shortest(v.a,v.b,anchor,distance,parents,settled);
            for(int u=v.b;u!=v.a&&parents[u]>=0;){
                int e=parents[u];bypass[anchor].push_back(e);u=r.other(u,e);
            }
        }
        int result=-1;I64 best=-1;
        for(int e:bypass[anchor])if(x[e]==day){
            I64 z=pressure(day,e);
            if(z>best){best=z;result=e;}
        }
        return result;
    }
    bool short_cut(int d,int old,int replacement) const{
        if(dual.faces.empty())return false;
        auto [s,t]=dual.faces[replacement];
        if(s==t)return true;
        // An existing closed dual path of length <= 2 is enough to know this
        // incoming closure is a bad seed for a connected repair day.
        for(auto [v,e]:dual.adj[s])if(e!=old&&x[e]==d){
            if(v==t)return true;
            for(auto [w,f]:dual.adj[v])if(f!=old&&w==t&&x[f]==d)return true;
        }
        return false;
    }
    void choose_three(Packing& out,const int old[3],SearchRng& flow){
        int best[3]{old[0],old[1],old[2]};
        I64 range=std::numeric_limits<I64>::min();
        for(int k=0;k<5;++k){
            int e[3]{old[0],old[1],old[2]};
            if(k!=0){
                e[1]=slots.random(out.day[1],flow);
                e[2]=slots.random(out.day[2],flow);
            }
            I64 open=0;for(int i=0;i<3;++i)open+=pressure(out.day[i],e[i]);
            for(int f:{1,2}){
                bool safe=true;I64 close=0;
                for(int i=0;i<3;++i){
                    int incoming=e[(i+f)%3];
                    if(short_cut(out.day[i],e[i],incoming)){safe=false;break;}
                    close+=guide.close_risk(out.day[i],incoming);
                }
                if(!safe)continue;
                const I64 price=open-close*11000;
                if(price>range){std::copy_n(e,3,best);range=price;}
            }
        }
        if(best[1]!=old[1]||best[2]!=old[2])++stats.anchors;
        out.edge={best[0],best[1],best[2],-1};
    }
    Packing circuit(Packing s,int first,SearchRng& rr){
        if(dual.faces.empty())return {};
        const int owner=s.day[0];
        I64 best=std::numeric_limits<I64>::min();
        Packing keep{};
        // Test both initial day orderings, but keep only certified cycles
        // where a real current closure obstruction forces an exchange.
        for(int dir=0;dir<2;++dir){
            if(dir)std::swap(s.day[1],s.day[2]);
            const int b=s.day[1],c=s.day[2];
            const auto circuit_b=path(b,first);
            if(circuit_b.size()==1&&circuit_b[0]<0)continue;
            int second[6],extent=0;
            if(circuit_b.empty()){
                for(int j=0;j<4;++j)second[extent++]=slots.random(b,rr);
            }else{
                for(int j=0;j<int(circuit_b.size())&&extent<6;++j)second[extent++]=circuit_b[j];
            }
            for(int k=0;k<extent;++k){
                const int e=second[k];
                if(e<0)continue;
                const auto circuit_c=path(c,e);
                if(circuit_c.size()==1&&circuit_c[0]<0)continue;
                if(circuit_b.empty()&&circuit_c.empty())continue;
                int third[6],num=0;
                if(circuit_c.empty()){
                    for(int j=0;j<4;++j)third[num++]=slots.random(c,rr);
                }else{
                    for(int j=0;j<int(circuit_c.size())&&num<6;++j)third[num++]=circuit_c[j];
                }
                for(int z=0;z<num;++z){
                    const int f=third[z];
                    if(f<0||!path(owner,f,first).empty())continue;
                    I64 estimate=pressure(b,e)+pressure(c,f)-11000*
                        (guide.close_risk(b,first)+guide.close_risk(c,e)+guide.close_risk(owner,f));
                    if(estimate>best){
                        best=estimate;keep=s;keep.edge={first,e,f,-1};
                    }
                }
            }
        }
        stats.anchors+=keep.mode!=0;
        return keep;
    }
    Packing offer(int arm) {
        SearchRng p{(std::uint64_t(rng.next())<<32)|rng.next()},q{0x0d22bd7542ce507aULL^p.state};
        Packing s; s.mode=arm;
        const auto avail=[&](int d){return !slots.lists[d].empty();};
        int a=p.next()%g.d;
        for(int i=0;i<2;++i){
            int b=p.next()%g.d;if(avail(b)&&(!avail(a)||day_total[b]>day_total[a]))a=b;
        }
        if(!avail(a))return {};
        s.day[0]=a;
        unsigned taken=1u<<a;
        for(int k=1;k<3;++k){
            int d=p.next()%g.d,steps=0;
            for(;steps<g.d&&(!avail(d)||(taken&(1u<<d)));++steps)d=(d+1)%g.d;
            if(steps==g.d)return {};
            s.day[k]=d;taken|=1u<<d;
        }
        auto pick=[&](int day,int excluded,SearchRng& flow){
            const auto& list=slots.lists[day];
            if(list.empty()||(list.size()==1&&list[0]==excluded))return -1;
            int e=-1; I64 best=-1;
            for(int i=0;i<4;++i){
                int f=list[flow.next()%list.size()];
                if(f==excluded)continue;
                const I64 v=pressure(day,f);
                if(v>best){best=v;e=f;}
            }
            if(e<0)e=list[0]==excluded?list[1]:list[0];
            return e;
        };
        int first[3];
        for(int i=0;i<3;++i)first[i]=pick(s.day[i],-1,p);
        if(arm==1){
            int second=-1;
            if(AHC017_COMPOUND_REFIT==1){
                second=shared_detour(s.day[0],first[0]);
                stats.anchors+=second>=0;
            }
            if(second<0)second=pick(s.day[0],first[0],q);
            s.edge={first[0],second,first[1],first[2]};
            if(s.edge[1]<0)return {};
        }else if(AHC017_COMPOUND_REFIT==3)return circuit(s,first[0],q);
        else if(AHC017_COMPOUND_REFIT==2)choose_three(s,first,q);
        else s.edge={first[0],first[1],first[2],-1};
        return s;
    }
    Cost evaluate(const Packing& s,int j,int mask,::Patch* patches) {
        const int current=s.occupied(s.mode,j),d=s.day[j];
        if(mask==current)return {};
        int opened[2],closed[2],no=0,nc=0;
        for(int k=0;k<(s.mode==1?4:3);++k){
            if(!(current&(1<<k))&&(mask&(1<<k))) {
                closed[nc++]=s.edge[k];x[s.edge[k]]=d;
            }
            if((current&(1<<k))&&!(mask&(1<<k))){
                opened[no++]=s.edge[k];x[s.edge[k]]=-1;
            }
        }
        assert(no==nc&&no>=1&&no<=2);
        Cost score{};
        UpdateStats st;
        for(int i=0;i<sources.count;++i){
            const auto& tree=trees[d*sources.count+i]; auto& patch=patches[i];
            if(no==1)sparse17::ledger(system,tree,d,opened[0],closed[0],patch,st);
            else bundle17::update(system,tree,d,opened,no,closed,nc,patch,st);
            if(!patch.connected){score.ok=false;break;}
            score.delta+=I64(sources.weight[i])*(patch.sum-tree.sum);
        }
        for(int f=0;f<(s.mode==1?4:3);++f){
            const int owner=s.mode==1?(f<2?0:f-1):f;
            x[s.edge[f]]=s.day[owner];
        }
        return score;
    }
    bool attempt(int arm,TP stop,std::vector<unsigned>& epoch,I64& total){
        const int terms=arm==1?11:AHC017_COMPOUND_REFIT==3?3:6;
        if(AHC017_COMPOUND_EVAL_CAP&&stats.evals+terms>AHC017_COMPOUND_EVAL_CAP)return false;
        const TP began=SearchClock::now();
        if(stop-began<std::chrono::milliseconds(5))return false;
        ++stats.calls;
        const auto pool=offer(arm);
        if(!pool.mode)return false;
        ++stats.eligible;
        Cost v[3][16]{};
        for(int j=0;j<3;++j){
            const int old=Packing::occupied(arm,j);
            for(int mask=1;mask<(arm==1?16:8);++mask){
                if(__builtin_popcount(unsigned(mask))!=(arm==1&&j==0?2:1)||mask==old)continue;
                if(AHC017_COMPOUND_REFIT==3&&mask!=(1<<((j+2)%3)))continue;
                if(SearchClock::now()>=stop){++stats.timeout;return false;}
                ++stats.evals;
                v[j][mask]=evaluate(pool,j,mask,temporary.data());
                stats.disconnected+=!v[j][mask].ok;
            }
        }
        Choice best;
        if(AHC017_COMPOUND_REFIT==3){
            ++stats.guesses;
            const Cost a=v[0][4],b=v[1][1],c=v[2][2];
            assert(a.ok&&b.ok&&c.ok);++stats.certified;
            if(a.delta+b.delta+c.delta<0)best={{4,1,2},a.delta+b.delta+c.delta};
        }else best=select(arm,[&](int d,int mask){return v[d][mask];},stats);
        if(best.changed()){
            int n=0;
            for(int j=0;j<3;++j)if(best.mask[j]!=Packing::occupied(arm,j)){
                if(SearchClock::now()>=stop){++stats.timeout;return false;}
                ++n;++stats.replay_terms;
                const auto again=evaluate(pool,j,best.mask[j],replay.data()+j*sources.count);
                assert(again.ok&&again.delta==v[j][best.mask[j]].delta);
            }
            bundle17::Set p;
            for(int j=0;j<3;++j)for(int f=0;f<(arm==1?4:3);++f)
                if((best.mask[j]&(1<<f))&&!(Packing::occupied(arm,j)&(1<<f))) {
                    assert(x[pool.edge[f]]!=pool.day[j]);
                    p.add(pool.edge[f],x[pool.edge[f]],pool.day[j]);
                }
            p.apply(x);slots.move(p);
            for(int j=0;j<3;++j)if(best.mask[j]!=Packing::occupied(arm,j)){
                ++epoch[pool.day[j]];day_total[pool.day[j]]+=v[j][best.mask[j]].delta;
                for(int i=0;i<sources.count;++i)
                    system.commit(trees[pool.day[j]*sources.count+i],replay[j*sources.count+i]);
            }
            total+=best.delta;
            ++stats.accepted;stats.three+=n==3; stats.gain-=best.delta;
        }
        stats.nanoseconds+=(SearchClock::now()-began).count();
        return best.changed();
    }
};
}
