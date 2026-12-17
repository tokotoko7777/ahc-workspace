namespace qf_three045 {
using Clock=certified_mst::Clock;
using G=std::vector<std::vector<int>>;
using P=std::vector<std::vector<std::array<int,2>>>;
struct Offer{
    std::array<int,3> g;
    std::array<unsigned,3> old{};
    std::vector<int> ids;
    float near=0,value=0;
    int gain=0;
};
template<class Cost>
static float price(Offer& o,const std::vector<Edges>& known,Cost w,bool sample){
    const auto& u=o.ids;
    const int n=u.size();multi_cut045::Matrix m{};
    for(int a=0;a<n;++a)for(int b=a+1;b<n;++b)m[a*15+b]=w(u[a],u[b]);
    const auto R=multi_cut045::predict(m,n);
    std::pair<int,int> q[15];float t[15];
    int W=0,prior=0;
    for(int i=0;i<n-1;++i){auto z=R.tree[i];q[i]={z.a,z.b};t[i]=z.w;W+=z.w;}
    auto x=ahc_three_cut::choose({q,size_t(n-1)},o.old,{t,size_t(n-1)});
    if(x.a<0)return 0;
    for(int j=0;j<3;++j)for(auto [a,b]:known[o.g[j]])prior+=w(a,b);
    const int z=prior-W+int(t[x.a])+int(t[x.b]);
    assert(z>=0);
    o.gain+=sample&&z>0;
    return float(z);
}
static int run(Model& m,G& g,std::vector<Edges>& known,const P& cached,std::vector<unsigned char>& excluded,
               qflow045::Flow& f){
    const auto start=Clock::now();
    const auto stop=std::min(m.stop-std::chrono::milliseconds(12),start+std::chrono::milliseconds(45));
    if(m.used>=m.budget||m.limit<6||start+std::chrono::milliseconds(8)>=stop)return 0;
    std::vector<int> groups;
    std::vector<std::pair<int,int>> centroid(m.m);
    for(int j=0;j<m.m;++j)if(!excluded[j]&&g[j].size()>=2&&g[j].size()+4<=size_t(m.limit)){
        groups.push_back(j);
        assert(known[j].size()+1==g[j].size()||g[j].size()==2);
        if(known[j].empty())known[j]={{g[j][0],g[j][1]}};
        int a=0,b=0;for(int u:g[j]){a+=m.pos[u].x();b+=m.pos[u].y();}
        centroid[j]={a/int(g[j].size()),b/int(g[j].size())};
    }
    if(groups.size()<3)return 0;
    std::set<std::array<int,3>> seen;
    std::set<std::vector<int>> answered;
    for(const auto& z:m.qf_tape){
        auto t=z.cities;std::sort(t.begin(),t.end());answered.insert(std::move(t));
    }
    const auto pre=std::min(stop-std::chrono::milliseconds(6),start+std::chrono::milliseconds(17));
    std::vector<Offer> catalogue;
    for(int h:groups){
        if(Clock::now()>=pre)break;
        int ids[8];int k=std::min(8,int(groups.size()));
        iq045::nearest<8>(groups.size(),-1,k,[&](int i){
            auto [a,b]=centroid[h];auto [x,y]=centroid[groups[i]];int dx=a-x,dy=b-y;
            return float(dx*dx+dy*dy);
        },ids);
        auto dist=[&](int h0,int h1){
            auto [a,b]=centroid[h0];auto [x,y]=centroid[h1];return float(std::hypot(a-x,b-y));
        };
        for(int i=0;i<k;++i)if(groups[ids[i]]!=h)for(int j=0;j<i;++j)if(groups[ids[j]]!=h){
            int A=groups[ids[i]],B=groups[ids[j]];
            if(g[h].size()+g[A].size()+g[B].size()>size_t(m.limit))continue;
            std::array<int,3> c{h,A,B};std::sort(c.begin(),c.end());
            if(!seen.insert(c).second)continue;
            Offer o;o.g=c;
            for(int z:c)o.ids.insert(o.ids.end(),g[z].begin(),g[z].end());
            std::sort(o.ids.begin(),o.ids.end());
            if(answered.contains(o.ids))continue;
            for(int a=0;a<3;++a)for(int u:g[c[a]])o.old[a]|=1u<<int(std::lower_bound(o.ids.begin(),o.ids.end(),u)-o.ids.begin());
            o.near=dist(h,A)+dist(h,B);
            o.value=price(o,known,[&](int a,int b){return int(m.length(a,b));},false);
            catalogue.push_back(std::move(o));
        }
    }
    std::sort(catalogue.begin(),catalogue.end(),[](auto& a,auto& b){
        return std::tuple{-a.value,a.near,a.g}<std::tuple{-b.value,b.near,b.g};
    });
    P tmp;const auto& P0=cached.size()>=2?cached:(tmp=qflow045::simple_panel(m));
    const auto fit=std::min(stop-std::chrono::milliseconds(5),Clock::now()+std::chrono::milliseconds(20));
    int t=0;
    for(auto& o:catalogue){
        if(t>=240||Clock::now()>=fit)break;
        ++t;float z=0;
        for(const auto& s:P0)z+=price(o,known,[&](int a,int b){
            int x=s[a][0]-s[b][0],y=s[a][1]-s[b][1];
            return int(std::sqrt(double(x*x+y*y)));
        },true);
        o.value=z/P0.size();
    }
    const int proposed=catalogue.size();
    catalogue.resize(t);
    std::sort(catalogue.begin(),catalogue.end(),[](auto& a,auto& b){
        return std::tuple{-a.value,-a.gain,a.near,a.g}<std::tuple{-b.value,-b.gain,b.near,b.g};
    });
    int q=0,ok=0;
    for(auto& o:catalogue){
        if(m.used>=m.budget||q>=24||Clock::now()>=stop||o.value<std::max(12.f,0.041f*m.width))break;
        if(o.gain*2<int(P0.size())||std::any_of(o.g.begin(),o.g.end(),[&](int g){return excluded[g]!=0;}))continue;
        auto ans=m.query(o.ids,false);
        ++q;
        std::pair<int,int> E[15];float key[15];
        const int n=o.ids.size();
        auto id=[&](int u){return int(std::lower_bound(o.ids.begin(),o.ids.end(),u)-o.ids.begin());};
        for(int i=0;i<n-1;++i){auto [a,b]=ans[i];E[i]={id(a),id(b)};key[i]=m.length(a,b);}
        const auto u=ahc_three_cut::choose({E,size_t(n-1)},o.old,{key,size_t(n-1)});
        if(u.a<0)continue;
        std::array<Edges,3> dst;
        for(int i=0;i<n-1;++i)if(i!=u.a&&i!=u.b){
            auto [a,b]=E[i];
            for(int j=0;j<3;++j)if(u.mask[j]>>a&1U){assert(u.mask[j]>>b&1U);dst[j].push_back(ans[i]);break;}
        }
        for(int j=0;j<3;++j){
            int h=o.g[j];assert(dst[j].size()+1==g[h].size());
            g[h].clear();
            for(int i=0;i<n;++i)if(u.mask[j]>>i&1U)g[h].push_back(o.ids[i]);
            known[h]=std::move(dst[j]);excluded[h]=1;
        }
#ifdef QFLOW_AUDIT
        auto [a,b]=ans[u.a];auto [c,d]=ans[u.b];
        std::cerr<<"QFTHREE "<<m.used;
        for(auto x:o.g)std::cerr<<' '<<x;
        for(auto x:o.old)std::cerr<<' '<<x;
        for(auto x:u.mask)std::cerr<<' '<<x;
        std::cerr<<' '<<a<<' '<<b<<' '<<c<<' '<<d<<'\n';
#endif
        ++f.core_changes;++ok;
    }
#ifdef QFLOW_AUDIT
    std::cerr<<"QF3INFO "<<proposed<<' '<<t<<' '<<q<<' '<<ok<<'\n';
#endif
    return q;
}
}
