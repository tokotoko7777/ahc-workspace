// Reuse any existing mixed response, irrespective of whether a posterior
// sampler would have shortlisted the same shape.
static int reduce_tape(Model& m,G& g,std::vector<Edges>& T,const std::vector<unsigned char>& done,
                       std::vector<unsigned char>& busy,Clock::time_point stop,int& found,int& compatible){
    using Triple=std::tuple<Offer,Edges,int>;
    std::vector<Triple> found_moves;
    Plan p;
    std::vector<int> owner(m.n),degree(m.n);
    std::vector<std::vector<int>> adj(m.n);
    for(int h=0;h<m.m;++h)for(int x:g[h])owner[x]=h;
    for(const auto& E:T)for(auto [u,v]:E){++degree[u];++degree[v];adj[u].push_back(v);adj[v].push_back(u);}
    for(int h=0;h<m.m;++h)if(g[h].size()==2&&T[h].empty()){
        int a=g[h][0],b=g[h][1];T[h]={{a,b}};++degree[a];++degree[b];adj[a].push_back(b);adj[b].push_back(a);
    }
    std::set<std::tuple<int,int,std::vector<int>,unsigned>> checked;
    for(const auto& q:m.qf_tape){
        if(Clock::now()>=stop)break;
        auto ids=q.cities;std::sort(ids.begin(),ids.end());
        std::array<int,8> who{};std::array<unsigned,8> mask{};int k=0;
        for(int j=0;j<int(ids.size());++j){
            int h=owner[ids[j]];if(done[h])continue;
            int at=0;while(at<k&&who[at]!=h)++at;
            if(at==k)who[k++]=h;mask[at]|=1U<<j;
        }
        if(k<2)continue;
        std::array<std::vector<std::pair<unsigned,int>>,8> pp;
        auto make=[&](int j){
            auto S=mask[j];
            for(unsigned z=S;z;z=(z-1)&S){
                const int h=who[j],n=std::popcount(z);
                if(n==int(g[h].size())){pp[j].push_back({z,-1});continue;}
                if(n<2||int(g[h].size())<=m.limit)continue;
                int root=-1,e=0;bool bad=false;
                unsigned bits=z;
                while(bits){
                    int u=ids[std::countr_zero(bits)];bits&=bits-1;
                    int ns=0;unsigned N=z;
                    while(N){
                        const int v=ids[std::countr_zero(N)];N&=N-1;
                        ns+=std::find(adj[u].begin(),adj[u].end(),v)!=adj[u].end();
                    }
                    if(ns<degree[u]){
                        if(root>=0){bad=true;break;}
                        root=u;
                    }
                    e+=ns;
                }
                if(!bad&&root>=0&&e==2*(n-1))pp[j].push_back({z,root});
            }
        };
        for(int j=0;j<k;++j)make(j);
        for(int j=0;j<k;++j)for(int v=0;v<j;++v){
            if(g[who[j]].size()<=size_t(m.limit)&&g[who[v]].size()<=size_t(m.limit))continue;
            for(auto [U,a]:pp[j])for(auto [V,b]:pp[v]){
                Offer o;unsigned mask=U|V;
                for(int x=0;x<int(ids.size());++x)if(mask>>x&1U){
                    if(U>>x&1U)o.old|=1U<<o.u.size();
                    o.u.push_back(ids[x]);
                }
                if(!checked.emplace(who[j],who[v],o.u,o.old).second&&int(o.u.size())==int(ids.size()))continue;
                ++found;
                if(a>=0)o.fa=1U<<ix(o.u,a);
                if(b>=0)o.fb=1U<<ix(o.u,b);
                auto E=restricted(q.tree,o.u);
                auto c=cut(o,E,m);
                if(c.edge<0)continue;
                ++compatible;
                auto part=[&](int h,unsigned set,int root){
                    Patch z;z.group=h;z.root=root;
                    for(int x=0;x<int(ids.size());++x)if(set>>x&1U)z.v.push_back(ids[x]);
                    for(int u:z.v)for(int v:adj[u])if(u<v&&std::binary_search(z.v.begin(),z.v.end(),v))
                        z.e.emplace_back(u,v);
                    assert(z.e.size()+1==z.v.size());
                    for(auto [u,v]:z.e)z.weight+=m.length(u,v);
                    int id=p.part.size();p.part.push_back(std::move(z));return id;
                };
                o.a=part(who[j],U,a);o.b=part(who[v],V,b);
                o.value=p.part[o.a].weight+p.part[o.b].weight;
                for(int x=0;x<int(E.size());++x)if(x!=c.edge)o.value-=m.length(E[x].first,E[x].second);
                found_moves.emplace_back(std::move(o),std::move(E),q.id);
            }
        }
    }
    std::sort(found_moves.begin(),found_moves.end(),[](const Triple& a,const Triple& b){
        const auto& v=std::get<0>(a);const auto& w=std::get<0>(b);
        const auto L=std::tuple{-v.value,std::get<2>(a)};const auto R=std::tuple{-w.value,std::get<2>(b)};
        if(L!=R)return L<R;
        if(v.u!=w.u)return v.u<w.u;
        return v.old<w.old;
    });
    int moved=0;
    for(auto& [o,E,i]:found_moves){
        if(Clock::now()>=stop)break;
        if(std::any_of(o.u.begin(),o.u.end(),[&](int u){return busy[u];}))continue;
        const bool ok=commit(m,p,o,E,i,g,T,busy);assert(ok);moved+=ok;
    }
    return moved;
}
