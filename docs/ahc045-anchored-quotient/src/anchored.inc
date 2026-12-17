namespace anchored045 {
using Clock=certified_mst::Clock;
using G=std::vector<std::vector<int>>;
using P=std::vector<std::vector<std::array<int,2>>>;
struct Patch {
    std::vector<int> v;
    Edges e;
    int group=-1,root=-1;
    float weight=0;
};
struct Offer {
    int a=-1,b=-1;
    std::vector<int> u;
    unsigned old=0,fa=0,fb=0;
    float value=0,pre=0;
    int tested=0,positive=0;
};
struct Plan {
    std::vector<Patch> part;
    std::vector<Offer> buy;
    int total=0,approx=0,got=0,can=0;
};
static int ix(const std::vector<int>& ids,int v){
    int i=std::lower_bound(ids.begin(),ids.end(),v)-ids.begin();
    assert(i<int(ids.size())&&ids[i]==v);return i;
}
static ahc_anchored_recut::Cut cut(const Offer& x,const Edges& T,const Model& m){
    if(T.size()+1!=x.u.size())return {};
    std::pair<int,int> e[15];float w[15];
    for(int j=0;j<int(T.size());++j){
        auto [a,b]=T[j];e[j]={ix(x.u,a),ix(x.u,b)};w[j]=m.length(a,b);
    }
    return ahc_anchored_recut::choose({e,T.size()},x.old,x.fa,x.fb,[&](int j){return w[j];});
}
template<class W>
static float price(Offer& o,const Patch& a,const Patch& b,W w){
    const int n=o.u.size();multi_cut045::Matrix d{};
    for(int i=0;i<n;++i)for(int j=i+1;j<n;++j)d[15*i+j]=w(o.u[i],o.u[j]);
    const auto R=multi_cut045::predict(d,n);
    std::pair<int,int> e[15];
    int tot=0,prior=0;
    for(int i=0;i<n-1;++i){auto z=R.tree[i];e[i]={z.a,z.b};tot+=z.w;}
    auto c=ahc_anchored_recut::choose({e,size_t(n-1)},o.old,o.fa,o.fb,[&](int j){return R.tree[j].w;});
    if(c.edge<0)return 0;
    for(const auto* p:{&a,&b})for(auto [x,y]:p->e)prior+=w(x,y);
    const int g=prior-tot+R.tree[c.edge].w;
    assert(g>=0);
    return float(g);
}
static Plan plan(const Model& m,const G& G0,const std::vector<Edges>& T,
                 const std::vector<unsigned char>& exclude,const P& cached,Clock::time_point stop){
    Plan p; if(m.m<2||m.limit>8||Clock::now()>=stop)return p;
    const int cut_cap=m.limit-2;
    std::vector<int> owner(m.n);
    std::vector<std::vector<int>> adj(m.n),by_city(m.n);
    std::vector<std::vector<std::vector<int>>> branch(m.n);
    for(int g=0;g<m.m;++g)for(int x:G0[g])owner[x]=g;
    auto add=[&](int g,int root,std::vector<int> v){
        if(root>=0)v.push_back(root);
        std::sort(v.begin(),v.end());Patch z;
        z.group=g;z.root=root;z.v=std::move(v);
        if(z.v.size()==1){}
        else if(z.v.size()==2)z.e={{z.v[0],z.v[1]}};
        else for(int x:z.v)for(int y:adj[x])if(x<y&&std::binary_search(z.v.begin(),z.v.end(),y))z.e.emplace_back(x,y);
        assert(z.e.size()+1==z.v.size());
        for(auto [a,b]:z.e)z.weight+=m.length(a,b);
        const int ix=p.part.size();
        for(int v:z.v)by_city[v].push_back(ix);
        p.part.push_back(std::move(z));
    };
    std::vector<int> in(m.n),out(m.n),order;order.reserve(m.n);
    int large=0,eligible_groups=0;
    for(int g=0;g<m.m;++g)if(!exclude[g]){
        auto& A=G0[g];int s=A.size();
        if(s>m.limit){
            ++large;++eligible_groups;
            assert(T[g].size()+1==A.size());
            for(auto [a,b]:T[g]){adj[a].push_back(b);adj[b].push_back(a);}
            auto walk=[&](auto&& self,int u,int par)->void{
                in[u]=order.size();order.push_back(u);
                for(int v:adj[u])if(v!=par)self(self,v,u);
                out[u]=order.size();
                if(par<0)return;
                if(out[u]-in[u]<=cut_cap)
                    branch[par].emplace_back(order.begin()+in[u],order.begin()+out[u]);
                const int other=s-(out[u]-in[u]);
                if(other<=cut_cap){
                    std::vector<int> x;
                    for(int v:A)if(std::find(order.begin()+in[u],order.begin()+out[u],v)==order.begin()+out[u])x.push_back(v);
                    assert(int(x.size())==other);
                    branch[u].push_back(std::move(x));
                }
            };
            walk(walk,A.front(),-1);
            for(int a:A){
                auto& base=branch[a];
                for(auto& b:base)add(g,a,b);
                // A fan is several original branches having the *same* core
                // root. Removing it changes all cross-facing attachments.
                const int cand=std::min(7,int(base.size()));
                for(int j=0;j<cand;++j)for(int k=0;k<j;++k)if(base[j].size()+base[k].size()<=size_t(cut_cap)){
                    auto v=base[j];v.insert(v.end(),base[k].begin(),base[k].end());add(g,a,std::move(v));
                }
            }
        }else if(s<=cut_cap){
            ++eligible_groups;
            if(s>=3)for(auto [a,b]:T[g]){adj[a].push_back(b);adj[b].push_back(a);}
            add(g,-1,A);
        }
    }
    if(large<1||eligible_groups<2||Clock::now()>=stop)return p;
    for(auto& v:by_city)if(v.size()>10){
        std::partial_sort(v.begin(),v.begin()+10,v.end(),[&](int a,int b){
            const auto& x=p.part[a];const auto& y=p.part[b];
            return std::tuple{-x.weight/float(std::max(size_t(1),x.v.size()-1)),x.v.size(),a}
                  <std::tuple{-y.weight/float(std::max(size_t(1),y.v.size()-1)),y.v.size(),b};
        });
        v.resize(10);
    }
    using PC=std::tuple<float,int,int>;
    std::vector<PC> maybe;
    std::set<uint64_t> seen;
    const auto stop_scan=std::min(stop-std::chrono::milliseconds(4),Clock::now()+std::chrono::milliseconds(8));
    for(int x=0;x<m.n&&Clock::now()<stop_scan;++x)if(!by_city[x].empty()){
        int near[10];const int K=std::min(10,m.n);
        iq045::nearest<10>(m.n,-1,K,[&](int y){
            return owner[x]!=owner[y]&&!by_city[y].empty()?m.length(x,y):1e8f;
        },near);
        for(int k=0;k<K;++k){
            int y=near[k];
            if(owner[y]==owner[x]||by_city[y].empty())continue;
            const float q=m.length(x,y);
            for(int a:by_city[x])for(int b:by_city[y]){
                const auto& A=p.part[a];const auto& B=p.part[b];
                if(A.v.size()+B.v.size()>size_t(m.limit)||(A.root<0&&B.root<0))continue;
                if(x==A.root&&y==B.root)continue;
                const float depth=std::max(A.weight,B.weight);
                if(q>depth+.18f*m.width)continue;
                const int lo=std::min(a,b),hi=std::max(a,b);
                const uint64_t id=uint64_t(lo)*p.part.size()+hi;
                if(seen.insert(id).second)maybe.emplace_back(q-depth,lo,hi);
            }
        }
    }
    p.total=maybe.size();
    if(maybe.empty())return p;
    constexpr int CAP=500;
    int best=std::min(CAP,int(maybe.size()));
    std::partial_sort(maybe.begin(),maybe.begin()+best,maybe.end());
    for(int j=0;j<best&&Clock::now()<stop-std::chrono::milliseconds(2);++j){
        auto [q,a,b]=maybe[j];const auto& A=p.part[a];const auto& B=p.part[b];
        assert(A.group!=B.group);
        Offer o;o.a=a;o.b=b;o.pre=q;
        std::set_union(A.v.begin(),A.v.end(),B.v.begin(),B.v.end(),std::back_inserter(o.u));
        for(int i=0;i<int(o.u.size());++i)if(owner[o.u[i]]==A.group)o.old|=1U<<i;
        if(A.root>=0)o.fa=1U<<ix(o.u,A.root);
        if(B.root>=0)o.fb=1U<<ix(o.u,B.root);
        o.value=price(o,A,B,[&](int x,int y){return int(m.length(x,y));});
        p.buy.push_back(std::move(o));
    }
    auto sort=[](const auto& a,const auto& b){
        const auto L=std::tuple{-a.value,-a.positive,a.pre};const auto R=std::tuple{-b.value,-b.positive,b.pre};
        if(L!=R)return L<R;
        if(a.u!=b.u)return a.u<b.u;
        return std::tie(a.a,a.b)<std::tie(b.a,b.b);
    };
    p.approx=p.buy.size();
    if(p.buy.size()>150){
        std::partial_sort(p.buy.begin(),p.buy.begin()+150,p.buy.end(),sort);
        p.buy.resize(150);
    }
    P tmp;const auto& points=cached.size()>=2?cached:(tmp=qflow045::simple_panel(m));
    for(auto& o:p.buy){
        if(Clock::now()>=stop)break;
        float val=0;
        for(const auto& r:points){
            const float z=price(o,p.part[o.a],p.part[o.b],[&](int a,int b){
                int x=r[a][0]-r[b][0],y=r[a][1]-r[b][1];return int(std::sqrt(double(x*x+y*y)));
            });
            val+=z;o.positive+=z>0;
        }
        o.tested=points.size();o.value=val/o.tested;++p.got;
        p.can+=o.positive*2>=o.tested&&o.value>=std::max(5.f,.020f*m.width);
    }
    std::sort(p.buy.begin(),p.buy.end(),sort);
    return p;
}
static Edges restricted(const Edges& T,const std::vector<int>& u){
    Edges x;
    for(auto [a,b]:T)if(std::binary_search(u.begin(),u.end(),a)&&std::binary_search(u.begin(),u.end(),b))
        x.emplace_back(a,b);
    if(x.size()+1!=u.size())x.clear();
    return x;
}
static bool commit(const Model& m,const Plan& p,const Offer& o,const Edges& T,int reply,
                   G& G0,std::vector<Edges>& known,std::vector<unsigned char>& busy){
    if(T.empty())return false;
    auto c=cut(o,T,m);if(c.edge<0)return false;
    const auto [ce0,ce1]=T[c.edge];
    auto hand=[&](const Patch& a, unsigned new_mask){
        auto& g=G0[a.group];auto& E=known[a.group];const auto old_size=g.size();
        g.erase(std::remove_if(g.begin(),g.end(),[&](int v){return std::binary_search(a.v.begin(),a.v.end(),v);}),g.end());
        auto in=[&](int v){return std::binary_search(a.v.begin(),a.v.end(),v);};
        E.erase(std::remove_if(E.begin(),E.end(),[&](auto e){return in(e.first)&&in(e.second);}),E.end());
        for(int j=0;j<int(o.u.size());++j)if(new_mask>>j&1U)g.push_back(o.u[j]);
        std::sort(g.begin(),g.end());assert(g.size()==old_size&&std::adjacent_find(g.begin(),g.end())==g.end());
        for(int j=0;j<int(T.size());++j)if(j!=c.edge){
            auto [x,y]=T[j];const int a0=ix(o.u,x),b0=ix(o.u,y);
            if(new_mask>>a0&1U){assert(new_mask>>b0&1U);E.emplace_back(x,y);}
        }
        assert(g.size()==E.size()+1);
    };
    const auto& a=p.part[o.a];const auto& b=p.part[o.b];
    for(int u:o.u){assert(!busy[u]);busy[u]=1;}
    hand(a,c.side);hand(b,((1U<<o.u.size())-1)^c.side);
#ifdef ANCHOR_AUDIT
    std::cerr<<"ANCHORMOVE "<<reply<<' '<<a.group<<' '<<b.group<<' '<<a.root<<' '<<b.root<<' '
      <<o.old<<' '<<c.side<<' '<<ce0<<' '<<ce1<<' '<<o.u.size();
    for(int v:o.u)std::cerr<<' '<<v;
    for(const auto* x:{&a,&b})for(auto [u,v]:x->e)std::cerr<<' '<<u<<' '<<v;
    std::cerr<<'\n';
#endif
    return true;
}
// REUSE_METHOD
static int run(Model& m,G& g,std::vector<Edges>& E,const P& cached,
               const std::vector<unsigned char>& done){
    const auto start=Clock::now();
    const auto deadline=std::min(start+std::chrono::milliseconds(28),m.stop-std::chrono::milliseconds(7));
    const int used=m.used,room=m.budget-m.used;
    if(start+std::chrono::milliseconds(7)>=deadline||m.limit>8||m.m<2)return 0;
    if constexpr(ANCHOR_MODE>=3){
        int found=0,compatible=0;
        std::vector<unsigned char> busy(m.n);
        const int applied=reduce_tape(m,g,E,done,busy,deadline,found,compatible);
#ifdef ANCHOR_AUDIT
        std::cerr<<"ANCHORINFO "<<used<<' '<<room<<" 0 "<<found<<" 0 0 "<<compatible<<" 0 "<<compatible<<' '
          <<applied<<" 0 0 "<<std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start).count()<<'\n';
#endif
        return 0;
    }
    auto p=plan(m,g,E,done,cached,deadline-std::chrono::milliseconds(4));
    std::vector<std::vector<int>> tape(m.n);
    for(int j=0;j<int(m.qf_tape.size());++j)for(int v:m.qf_tape[j].cities)tape[v].push_back(j);
    std::vector<unsigned char> busy(m.n);
    std::set<std::vector<int>> paid;
    int logged=0,present=0,reuse=0,asked=0,good=0;
    for(const auto& o:p.buy){
        if(Clock::now()>=deadline)break;
        const auto& a=p.part[o.a];const auto& b=p.part[o.b];
        if(!o.tested)continue;
        if(o.positive*2<o.tested||o.value<std::max(5.f,.020f*m.width))continue;
        int smallest=o.u[0];
        for(int v:o.u)if(tape[v].size()<tape[smallest].size())smallest=v;
        int who=-1;Edges w;
        for(int j:tape[smallest]){
            const auto& q=m.qf_tape[j];
            if(q.cities.size()<o.u.size()||!std::all_of(o.u.begin(),o.u.end(),[&](int v){
                return std::find(q.cities.begin(),q.cities.end(),v)!=q.cities.end();
            }))continue;
            w=restricted(q.tree,o.u);
            if(!w.empty()){who=q.id;break;}
            if(q.cities.size()==o.u.size())assert(false);
        }
        present+=who>=0;
#if ANCHOR_MODE==0
        if(logged<40){
#ifdef ANCHOR_AUDIT
            std::cerr<<"ANCHORTRY "<<who<<' '<<a.group<<' '<<b.group<<' '<<a.root<<' '<<b.root<<' '<<o.old<<' '
              <<o.positive<<' '<<o.tested<<' '<<int(o.value*100)<<' '<<o.u.size();
            for(int v:o.u)std::cerr<<' '<<v;
            std::cerr<<'\n';
#endif
            ++logged;
        }
#else
        if(std::any_of(o.u.begin(),o.u.end(),[&](int u){return busy[u];}))continue;
        if(who>=0){
            if(commit(m,p,o,w,who,g,E,busy))++reuse;
            continue;
        }
        if constexpr(ANCHOR_MODE==2)if(asked<16&&m.used<m.budget&&paid.insert(o.u).second){
            w=m.query(o.u,false);++asked;
            if(commit(m,p,o,w,m.used,g,E,busy))++good;
        }
#endif
    }
#ifdef ANCHOR_AUDIT
    std::cerr<<"ANCHORINFO "<<used<<' '<<room<<' '<<p.part.size()<<' '<<p.total<<' '<<p.approx<<' '<<p.got<<' '
      <<p.can<<' '<<logged<<' '<<present<<' '<<reuse<<' '<<asked<<' '<<good<<' '
      <<std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start).count()<<'\n';
#endif
    return asked;
}
} // namespace anchored045
