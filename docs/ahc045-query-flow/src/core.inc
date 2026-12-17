// Keep the entire certified core of a large group. Only move leaves, so
// an ordinal proof on two/three/four points certifies the output difference.
namespace qf_core045 {
using Clock=certified_mst::Clock;
using G=std::vector<std::vector<int>>;
struct Leaf{int group,v,par,slot;};
struct Move{int a,b;float rank;};
static void apply(Model& m,G& group,std::vector<Edges>& T,qflow045::Flow& flow,const std::vector<unsigned char>& excluded){
    const auto beg=Clock::now();
    const auto end=std::min(m.stop-std::chrono::milliseconds(8),beg+std::chrono::milliseconds(46));
    if(beg>=end)return;
    std::vector<Leaf> leaf;
    std::vector<int> degree(m.n);
    for(int h=0;h<m.m;++h){
        if(int(group[h].size())>m.limit){
            assert(T[h].size()+1==group[h].size());
            for(auto [x,y]:T[h]){++degree[x];++degree[y];}
        }
    }
    int single=0;
    for(int h=0;h<m.m;++h)if(group[h].size()==1&&!excluded[h]){
        leaf.push_back({h,group[h][0],-1,-1});++single;
    }
    for(int h=0;h<m.m;++h)if(int(group[h].size())>m.limit){
        for(int i=0;i<int(T[h].size());++i){
            auto [a,b]=T[h][i];
            if(degree[a]==1)leaf.push_back({h,a,b,i});
            if(degree[b]==1)leaf.push_back({h,b,a,i});
        }
    }
    if(leaf.size()==size_t(single)||leaf.empty())return;
    std::set<std::vector<int>> seen;
    for(const auto& r:m.qf_tape){
        auto c=r.cities;std::sort(c.begin(),c.end());seen.insert(std::move(c));
    }
    std::vector<unsigned char> busy(m.n);
    auto d=[&](int a,int b){return a<0?0.f:m.length(a,b);};
    auto encoded=[&](int a,int b) {return a<0?-1:m.edge(a,b);};
    auto prior=[&](int new_e,int old_e){
        if(new_e<0||old_e<0)return new_e==old_e;
        if(new_e==old_e)return true;
        return m.upper[new_e]<=m.lower[old_e]||
               std::binary_search(m.inequalities.begin(),m.inequalities.end(),std::pair{old_e,new_e});
    };
    auto set=[&](const Leaf& a,const Leaf& b) {
        std::vector<int> q{a.v,b.v};
        if(a.par>=0)q.push_back(a.par);
        if(b.par>=0)q.push_back(b.par);
        std::sort(q.begin(),q.end());return q;
    };
    auto order=[&](int lower,int upper,const Edges& reply,const std::vector<int>& q){
        if(prior(lower,upper))return true;
        if(lower<0||upper<0||reply.empty())return false;
        auto idx=[&](int v){return int(std::lower_bound(q.begin(),q.end(),v)-q.begin());};
        int s=idx(upper/m.n),t=idx(upper%m.n);
        if(s>=int(q.size())||t>=int(q.size())||q[s]!=upper/m.n||q[t]!=upper%m.n)return false;
        std::array<std::vector<std::pair<int,int>>,15> adj;
        for(auto [x,y]:reply){int a=idx(x),b=idx(y),e=encoded(x,y);adj[a].emplace_back(b,e);adj[b].emplace_back(a,e);}
        auto test=[&](auto&& self,int a,int p,bool yes)->bool{
            if(a==t)return yes;
            for(auto [b,e]:adj[a])if(b!=p&&self(self,b,a,yes||(e==lower)))return true;
            return false;
        };
        return test(test,s,-1,false);
    };
    auto admissible=[&](const Leaf& a,const Leaf& b,const Edges& r,const std::vector<int>& q){
        int before_a=encoded(a.par,a.v),before_b=encoded(b.par,b.v);
        int after_a=encoded(a.par,b.v),after_b=encoded(b.par,a.v);
        return (order(after_a,before_a,r,q)&&order(after_b,before_b,r,q))||
               (order(after_a,before_b,r,q)&&order(after_b,before_a,r,q));
    };
    auto commit=[&](const Leaf& a,const Leaf& b,int ask){
        for(auto [x,y]:{std::pair{a,b},std::pair{b,a}}){
            auto it=std::find(group[x.group].begin(),group[x.group].end(),x.v);
            assert(it!=group[x.group].end()&&!busy[x.v]);
            *it=y.v;
            if(x.par>=0){
                assert(T[x.group][x.slot]==(std::pair<int,int>{x.v,x.par})||T[x.group][x.slot]==(std::pair<int,int>{x.par,x.v}));
                T[x.group][x.slot]={x.par,y.v};
            }
        }
        busy[a.v]=busy[b.v]=1;
        ++flow.core_changes;
#ifdef QFLOW_AUDIT
        std::cerr<<"QFCORE "<<a.group<<' '<<b.group<<' '<<a.v<<' '<<b.v<<' '<<a.par<<' '<<b.par<<' '<<ask<<'\n';
#endif
    };
    std::vector<Move> options;
    for(int j=single;j<int(leaf.size())&&Clock::now()<end;++j){
        const auto& b=leaf[j];std::vector<Move> near;
        for(int i=0;i<j;++i){
            const auto& a=leaf[i];
            if(a.group==b.group||(a.par>=0&&m.limit<4))continue;
            const float estimate=d(b.par,b.v)+d(a.par,a.v)-d(b.par,a.v)-d(a.par,b.v);
            if(estimate<-0.18f*m.width)continue;
            // Proven improvements can still be ranked by the public estimate.
            const bool solved=admissible(a,b,{},{});
            if(!solved&&estimate<0.021f*m.width)continue;
            near.push_back({i,j,estimate+(solved?1e6f:0.f)});
        }
        const int cap=std::min(5,int(near.size()));
        auto cmp=[](auto a,auto b){return std::tuple{-a.rank,a.a,a.b}<std::tuple{-b.rank,b.a,b.b};};
        std::partial_sort(near.begin(),near.begin()+cap,near.end(),cmp);
        options.insert(options.end(),near.begin(),near.begin()+cap);
    }
    std::sort(options.begin(),options.end(),[](auto a,auto b){return std::tuple{-a.rank,a.a,a.b}<std::tuple{-b.rank,b.a,b.b};});
    const int last=std::min(m.budget,m.used+std::max(0,QF_CORE_HOLD));
    std::vector<unsigned char> done(options.size());
    for(int j=0;j<int(options.size())&&Clock::now()<end;++j){
        auto o=options[j];const auto a=leaf[o.a],b=leaf[o.b];
        if(done[j]||busy[a.v]||busy[b.v])continue;
        if(admissible(a,b,{},{})){commit(a,b,0);continue;}
        if(m.used>=last)break;
        auto q=set(a,b);if(!seen.insert(q).second)continue;
        if(a.par<0&&m.limit>3){
            // Test multiple candidate replacements at a single leaf/anchor.
            std::vector<Leaf> challengers{a};
            done[j]=1;
            for(int i=j+1;i<int(options.size())&&int(q.size())<m.limit;++i){
                const auto t=options[i];
                if(t.b!=o.b||t.a>=single||done[i]||busy[leaf[t.a].v])continue;
                q.push_back(leaf[t.a].v);challengers.push_back(leaf[t.a]);done[i]=1;
            }
            std::sort(q.begin(),q.end());
            if(challengers.size()>1&&!seen.insert(q).second)continue;
            const auto r=m.query(q,false);++flow.core_q;
            for(auto z:challengers)if(admissible(z,b,r,q)){commit(z,b,m.used);break;}
        }else{
            auto r=m.query(q,false);++flow.core_q;
            if(admissible(a,b,r,q))commit(a,b,m.used);
        }
    }
}
}
