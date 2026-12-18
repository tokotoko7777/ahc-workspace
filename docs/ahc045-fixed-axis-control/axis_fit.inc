namespace latent_axis_fit045 {
using Clock=certified_mst::Clock;
using axis_ordinal045::Constraint;
using P=std::vector<std::vector<std::array<int,2>>>;
static void run(Model& m,P* dest){
    const auto begin=Clock::now(),end=m.stop-std::chrono::milliseconds(128);
    if(end-begin<std::chrono::milliseconds(32)||m.inequalities.empty()){
        latent(m,nullptr,Clock::time_point::max(),dest);return;
    }
    P panel;
    latent(m,&panel,begin+2*(end-begin)/5);
    if(panel.size()<2||Clock::now()+std::chrono::milliseconds(11)>=end){
        latent(m,nullptr,Clock::time_point::max(),dest);return;
    }
    const auto restore=panel;
    std::vector<Constraint> cons;cons.reserve(m.inequalities.size());
    std::vector<std::vector<int>> adj(m.n);
    for(auto [e,f]:m.inequalities){
        const int id=cons.size();
        Constraint c{e/m.n,e%m.n,f/m.n,f%m.n,e<f};
        cons.push_back(c);
        for(int z:{c.ea,c.eb,c.fa,c.fb})if(adj[z].empty()||adj[z].back()!=id)adj[z].push_back(id);
    }
    auto count=[&](auto& pts){
        int no=0;
        for(const auto& c:cons)no+=!axis_ordinal045::exact(c,pts);
        return no;
    };
    std::vector<int> errs(panel.size()),before;
    for(int i=0;i<int(panel.size());++i)errs[i]=count(panel[i]);
    before=errs;
    std::vector<std::pair<int,int>> events;events.reserve(350);
    std::vector<int> order(m.n);std::iota(order.begin(),order.end(),0);
    uint64_t rng=0x1b4a5944e26c8b8bULL;
    auto next=[&](){rng^=rng<<13;rng^=rng>>7;rng^=rng<<17;return rng;};
    int completed=0,accepted=0,visited=0;
    const auto update_until=end-std::chrono::milliseconds(11);
    for(int pass=0;pass<3&&Clock::now()<update_until;++pass)for(int i=0;i<(int)panel.size()&&Clock::now()<update_until;++i){
        const auto last=panel[i];
        auto& pts=panel[i];
        for(int z=m.n;z>=2;--z)std::swap(order[z-1],order[next()%z]);
        for(int at=0;at<m.n;++at){
            if(!(at&7)&&Clock::now()>=update_until)break;
            int u=order[at];const auto b=m.pos[u];
            if(adj[u].empty())continue;
            int l[2]{b.lx,b.ly},r[2]{b.rx,b.ry};
            for(int j=0;j<2;++j){
                const int a=j^(pass&1);
                if(l[a]==r[a])continue;
                events.clear();
                for(int k:adj[u]){
                    const auto q=axis_ordinal045::allowed(cons[k],pts,u,a,l[a],r[a]);
                    for(int z=0;z<q.n;++z){
                        events.emplace_back(q.items[z].lo,1);
                        events.emplace_back(q.items[z].hi+1,-1);
                    }
                }
                pts[u][a]=axis_ordinal045::pick(l[a],r[a],restore[i][u][a],events).x;
                ++visited;
            }
        }
        const int now=count(pts);++completed;
        if(now>errs[i])pts=last;
        else {accepted+=now<errs[i];errs[i]=now;}
    }
    if constexpr(AXIS_FIT045==2)panel=restore;
    const float alpha=LATENT_BLEND*0.01f;
    for(int u=0;u<m.n;++u)for(int v=u+1;v<m.n;++v){
        const int j=u*m.n+v;
        double sum=0;
        for(auto& pp:panel)sum+=std::sqrt(double(axis_ordinal045::dist2(pp[u],pp[v])));
        const float old=m.cost[j];
        m.cost[j]=std::clamp(float((1-alpha)*old+alpha*sum/panel.size()),m.lower[j],m.upper[j]);
    }
    project_bounded_order(m.cost,m.lower,m.upper,m.inequalities,6);
    if(dest)*dest=panel;
#ifdef AXIS_FIT045_AUDIT
    std::cerr<<"AXISFIT "<<panel.size()<<' '<<cons.size()<<' '<<completed<<' '<<visited<<' '<<accepted<<' '
      <<std::accumulate(before.begin(),before.end(),0)<<' '<<std::accumulate(errs.begin(),errs.end(),0)<<' '
      <<std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-begin).count()<<'\n';
#endif
}
} // namespace latent_axis_fit045

