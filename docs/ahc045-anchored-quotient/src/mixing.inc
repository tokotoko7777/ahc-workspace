static std::vector<std::vector<int>> mix_queries(Model& m,const G& G0,const std::vector<Edges>& T,
                                                const P& panel,Clock::time_point stop,int n){
    if(n<=0||m.limit>8||Clock::now()+std::chrono::milliseconds(7)>=stop)return {};
    const std::vector<unsigned char> none(m.m);
    auto d=plan(m,G0,T,none,panel,stop);
    std::set<std::vector<int>> asked;
    for(const auto& o:m.qf_tape){auto v=o.cities;std::sort(v.begin(),v.end());asked.insert(std::move(v));}
    if constexpr(ANCHOR_MODE==6)
        std::stable_sort(d.buy.begin(),d.buy.end(),[](const auto& a,const auto& b){
            const auto L=std::tuple{a.pre,-a.value};const auto R=std::tuple{b.pre,-b.value};
            if(L!=R)return L<R;
            return a.u<b.u;
        });
    std::vector<unsigned char> used(m.n);
    std::vector<std::vector<int>> requests;
    for(const auto& o:d.buy){
        if(int(requests.size())>=n)break;
        if(!o.tested||o.positive*2<o.tested||o.value<std::max(12.f,.033f*m.width))continue;
        if(std::any_of(o.u.begin(),o.u.end(),[&](int u){return used[u];})||!asked.insert(o.u).second)continue;
        for(int u:o.u)used[u]=1;
        requests.push_back(o.u);
    }
#ifdef ANCHOR_AUDIT
    std::cerr<<"ANCHORPLAN "<<m.used<<' '<<d.part.size()<<' '<<d.total<<' '<<d.got<<' '<<d.can<<' '<<requests.size()<<'\n';
#endif
    return requests;
}
