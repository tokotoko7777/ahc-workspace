#ifndef R30_FRONTIER_RETRY
#define R30_FRONTIER_RETRY 0
#endif
namespace frontier30 {
using P=project30::P;
using project30::PairDist;
struct Atom{std::string values;std::vector<uint16_t> sites;};
struct Arc {uint32_t from,to;uint16_t atom;};
struct Layer {int field;std::vector<Atom> atoms;std::vector<Arc> edges;};
struct Graph {
    int n=0,peak=0,width=0,edge_count=0;double total=0.;
    std::vector<int> states;
    std::vector<Layer> l;
};
struct Counts {int attempts=0,completed=0,usable=0,deadline=0,limit=0,ordinary=0,paired=0,skipped=0;long long edges=0,states=0;
    int maxFront=0,maxWidth=0;long long micros=0;};
Counts st;
struct Failure {double log_mass;};
std::unordered_map<unsigned,Failure> failed;

static std::vector<int> order_of(const terminal::Component& c,const Solver& s){
    unsigned todo=0;
    for(int f:c.var)todo|=1u<<f;
    unsigned seen=0,alive=todo;
    int prev_width=0;
    std::vector<int> result;
    for(int at=0;at<int(c.var.size());++at){
        std::pair<double,int> best{1.e100,-1};unsigned chosen=0;int next_width=0;
        for(unsigned b=alive;b;b&=b-1){
            const unsigned q=b&-b; const int f=std::countr_zero(q);
            const unsigned left=seen|q,right=todo^left;
            int width=0,finish=0;
            for(const auto& e:c.cons){
                width+=bool(e.variables&left)&&bool(e.variables&right);
                finish+=bool(e.variables&q)&&!(e.variables&right);
            }
            // Prefer small residual signatures, and in ties finish equations
            // or process a smaller active position set.
            const double cost=2.*width+.02*std::log1p(s.shapes[f].active_count)-.27*finish;
            if(std::pair<double,int>{cost,f}<best){best={cost,f};chosen=q;next_width=width;}
        }
        result.push_back(best.second);seen|=chosen;alive^=chosen;prev_width=next_width;
    }
    (void)prev_width;
    return result;
}
std::shared_ptr<Graph> make(const Solver& s,const terminal::Component& c,Clock::time_point stop,int cap=18000){
    auto g=std::make_shared<Graph>();
    const int m=g->n=c.var.size(),d=c.cons.size();
    const auto ord=order_of(c,s);
    std::vector<std::vector<int8_t>> lo(m+1,std::vector<int8_t>(d)),hi=lo;
    for(int i=m-1;i>=0;--i){
        lo[i]=lo[i+1];hi[i]=hi[i+1];
        const int f=ord[i];const auto& sh=s.shapes[f];
        for(int j=0;j<d;++j)if(c.cons[j].variables>>f&1){
            int x=c.cons[j].cell;
            lo[i][j]+=sh.cover[x]==sh.active_count;hi[i][j]+=sh.cover[x]>0;
        }
    }
    unsigned total=0,seen=0;
    for(int f:ord)total|=1u<<f;
    std::vector<std::string> prev(1);
    g->states.push_back(1);
    std::vector<int> bef(d,-1),aft(d,-1);
    int attempts=0;
    for(int i=0;i<m;++i){
        if(Clock::now()>=stop){++st.deadline;return {};}
        const int f=ord[i];seen|=1u<<f;
        int width=0;
        std::fill(aft.begin(),aft.end(),-1);
        struct Transfer{int before,after,k,lower,upper,target;bool add;};
        std::vector<int> touching;std::vector<Transfer> moves;
        for(int j=0;j<d;++j){
            const auto& x=c.cons[j];
            if((x.variables&seen)&&(x.variables&(total^seen)))aft[j]=width++;
            const bool add=(x.variables>>f&1u)!=0;
            if(add)touching.push_back(j);
            if(bef[j]>=0||aft[j]>=0||add)
                moves.push_back({bef[j],aft[j],j,lo[i+1][j],hi[i+1][j],x.remaining,add});
        }
        g->width=max(g->width,width);
        Layer layer;layer.field=f;unsigned atomno=0;
        {
            std::unordered_map<std::string,int> map;
            const auto& field=s.shapes[f];
            for(int k=0;k<int(field.pos.size());++k)if(field.pos[k].active){
                if((++atomno&63u)==0&&Clock::now()>=stop){++st.deadline;return {};}
                std::string signature(d,0);
                for(int k0:touching)signature[k0]=field.pos[k].mask[c.cons[k0].cell];
                auto [it,is_new]=map.try_emplace(signature,layer.atoms.size());
                if(is_new)layer.atoms.push_back({std::move(signature),{}});
                layer.atoms[it->second].sites.push_back(uint16_t(k));
            }
        }
        std::unordered_map<std::string,unsigned> ids;
        std::vector<std::string> next;
        for(unsigned x=0;x<prev.size();++x)for(unsigned y=0;y<layer.atoms.size();++y){
            if(++attempts>cap){++st.limit;return {};}
            if((attempts&63)==0&&Clock::now()>=stop){++st.deadline;return {};}
            std::string key(width,0);
            const auto& a=layer.atoms[y];
            bool ok=true;
            for(const auto& z:moves){
                const int r=(z.before>=0?prev[x][z.before]:0)+(z.add?a.values[z.k]:0);
                if(r+z.lower>z.target||r+z.upper<z.target){ok=false;break;}
                if(z.after>=0)key[z.after]=char(r);
            }
            if(!ok)continue;
            auto [it,added]=ids.try_emplace(key,next.size());
            if(added)next.push_back(std::move(key));
            layer.edges.push_back({x,it->second,uint16_t(y)});
        }
        if(next.empty())return {};
        g->peak=max(g->peak,int(next.size()));
        g->states.push_back(next.size());
        g->l.push_back(std::move(layer));
        prev=std::move(next);bef.swap(aft);
    }
    assert(g->states.back()==1);
    std::vector<double> back(1,1.);
    for(int i=m-1;i>=0;--i){
        std::vector<double> cur(g->states[i]);
        auto& layer=g->l[i];
        std::erase_if(layer.edges,[&](const Arc& a){
            if(!back[a.to])return true;
            cur[a.from]+=back[a.to]*layer.atoms[a.atom].sites.size();return false;
        });
        g->edge_count+=layer.edges.size();
        back=std::move(cur);
    }
    assert(back.size()==1&&back[0]>0);
    g->total=back[0];
    ++st.completed;st.edges+=g->edge_count;st.states+=g->peak;
    st.maxWidth=max(st.maxWidth,g->width);st.maxFront=max(st.maxFront,g->peak);
    return g;
}
std::shared_ptr<const Graph> acquire(const Solver& s,const terminal::Component& c,Clock::time_point stop){
    const auto t=Clock::now();++st.attempts;
    unsigned component=0;double log_mass=0.;
    if constexpr(R30_FRONTIER_RETRY){
        for(int f:c.var){component|=1u<<f;log_mass+=log2(s.shapes[f].active_count);}
        const auto k=failed.find(component);
        // An unfinished frontier is no proof. Delay retry of the same field
        // group until the active product lost at least a bit of upper size.
        // A new constraint can help before this happens; the skipped arm
        // is a cost/coverage trade-off, never a simplification of constraints.
        if(k!=failed.end()&&log_mass>k->second.log_mass-1.){
            ++st.skipped;return {};
        }
    }
    const auto b=make(s,c,stop);
    st.micros+=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-t).count();
    if(!b||b->edge_count>3200||Clock::now()>=stop){
        if constexpr(R30_FRONTIER_RETRY)failed[component]={log_mass};
        return {};
    }
    if constexpr(R30_FRONTIER_RETRY)failed.erase(component);
    ++st.usable;
    return b;
}

PairDist paired(const Solver& s,const Graph& g,int q,int t){
    ++st.paired;
    struct Values{P all{},none{};};
    std::vector<Values> prev(1);
    prev[0].all[0]=prev[0].none[0]=1.;
    for(int i=0;i<g.n;++i){
        const auto& layer=g.l[i];const auto& f=s.shapes[layer.field];
        std::vector<std::array<int,4>> w(layer.atoms.size());
        for(int j=0;j<int(layer.atoms.size());++j)for(int k:layer.atoms[j].sites){
            const auto& a=f.pos[k].mask;
            ++w[j][2*(q>=0&&a[q])+(t>=0&&a[t])];
        }
        std::vector<Values> next(g.states[i+1]);
        for(const auto& x:layer.edges){
            const auto a=w[x.atom];
            const int b=a[0]+a[1],c=a[2]+a[3];
            const auto& p=prev[x.from]; auto& y=next[x.to];
            for(int j=0;j<=i;++j){
                y.all[j]+=p.all[j]*b;y.all[j+1]+=p.all[j]*c;
                y.none[j]+=p.none[j]*a[0];y.none[j+1]+=p.none[j]*a[2];
            }
        }
        prev=std::move(next);
    }
    PairDist ans;ans.len=g.n;
    for(int i=0;i<=g.n;++i){ans.all[i]=prev[0].all[i]/g.total;ans.none[i]=prev[0].none[i]/g.total;}
    return ans;
}
void report(){
    cout<<"#FRONT "<<st.attempts<<' '<<st.completed<<' '<<st.usable<<' '<<st.deadline<<' '<<st.limit<<' '
        <<st.paired<<' '<<st.edges<<' '<<st.maxFront<<' '<<st.maxWidth<<' '<<st.micros<<' '<<st.skipped<<'\n';
}
}
