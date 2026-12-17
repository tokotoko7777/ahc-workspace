static int delayed(Model& m,G& g,std::vector<Edges>& E,const P& cached,
                   const std::vector<unsigned char>& done){
    const auto start=Clock::now();
    const auto deadline=std::min(start+std::chrono::milliseconds(24),m.stop-std::chrono::milliseconds(5));
    const int used=m.used,room=m.budget-m.used;
    assert(room>=int(m.deferred.size()));
    std::vector<unsigned char> busy(m.n);
    std::vector<int> owner(m.n);
    for(int h=0;h<m.m;++h)for(int v:g[h])owner[v]=h;
    std::set<std::vector<int>> already;
    for(const auto& q:m.qf_tape){auto c=q.cities;std::sort(c.begin(),c.end());already.insert(std::move(c));}
    Plan p=plan(m,g,E,done,cached,deadline-std::chrono::milliseconds(6));
    int tested=0,asked=0,active=0,moved=0,repaired=0;
    if constexpr(ANCHOR_MODE==7){
       for(const auto& o:p.buy){
         if(asked>=int(m.deferred.size())||Clock::now()>=deadline-std::chrono::milliseconds(4))break;
         if(!o.tested||o.positive*2<o.tested||o.value<std::max(8.f,.027f*m.width))continue;
         if(std::any_of(o.u.begin(),o.u.end(),[&](int v){return busy[v];})||!already.insert(o.u).second)continue;
         auto R=m.query(o.u,false);
         ++asked;++active;
#ifdef ANCHOR_AUDIT
         std::cerr<<"ANCHORDEFER "<<m.used<<" 1 "<<o.u.size();
         for(int v:o.u)std::cerr<<' '<<v;
         std::cerr<<'\n';
#endif
         if(commit(m,p,o,R,m.used,g,E,busy)){
             ++moved;
             for(int h:{p.part[o.a].group,p.part[o.b].group})for(int v:g[h])owner[v]=h;
         }
       }
    }
    for(const auto& S:m.deferred){
        if(asked>=int(m.deferred.size())||Clock::now()>=m.stop-std::chrono::milliseconds(4))break;
        if(!already.insert(S).second)continue;
        auto reply=m.query(S,false);++asked;
#ifdef ANCHOR_AUDIT
        std::cerr<<"ANCHORDEFER "<<m.used<<" 0 "<<S.size();
        for(int v:S)std::cerr<<' '<<v;
        std::cerr<<'\n';
#endif
        int h=owner[S[0]];
        if(done[h]||g[h].size()<=size_t(m.limit)||std::any_of(S.begin(),S.end(),[&](int u){
            return busy[u]||owner[u]!=h;
        }))continue;
        auto old=restricted(E[h],S);
        if(old.empty()||old==reply)continue;
        auto& T=E[h];
        auto inside=[&](int v){return std::binary_search(S.begin(),S.end(),v);};
        T.erase(std::remove_if(T.begin(),T.end(),[&](auto e){return inside(e.first)&&inside(e.second);}),T.end());
        T.insert(T.end(),reply.begin(),reply.end());
        assert(g[h].size()==T.size()+1);
        for(int v:S)busy[v]=1;
        ++repaired;
#ifdef ANCHOR_AUDIT
        std::cerr<<"ANCHORBACKMOVE "<<m.used<<' '<<h<<' '<<S.size();
        for(auto [u,v]:old)std::cerr<<' '<<u<<' '<<v;
        std::cerr<<'\n';
#endif
    }
#ifdef ANCHOR_AUDIT
    std::cerr<<"ANCHORINFO "<<used<<' '<<room<<' '<<p.part.size()<<' '<<p.total<<' '<<p.approx<<' '<<p.got<<' '
      <<p.can<<" 0 0 0 "<<asked<<' '<<moved<<' '
      <<std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start).count()<<'\n';
    std::cerr<<"ANCHORFILL "<<m.deferred.size()<<' '<<active<<' '<<asked-active<<' '<<repaired<<'\n';
#endif
    return asked;
}
