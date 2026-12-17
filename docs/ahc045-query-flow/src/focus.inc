// Select queries for ambiguous attachment decisions, not simply to cover new
// vertices. A three-city MST reveals which anchor is nearer the pivot unless
// both pivot links survive. Common public samples predict this event.
namespace focus045 {
struct Motif{int x,a,b;float value;};
struct P3{std::vector<int> ids;std::vector<int> pivots;};
static std::vector<P3> propose(const Model& m,const iq045::G& coarse,int K,iq045::Clock::time_point end,bool bundle){
    const int n=m.n;
    if(K<=0||m.m<2)return {};
    std::vector<int> own(n);
    for(int i=0;i<m.m;++i)for(int u:coarse[i])own[u]=i;
    std::vector<Motif> all;
    std::array<std::array<std::array<int,2>,8>,800> panel;
    uint64_t s=0x9d0cd7ae1a18f221ULL;
    auto rng=[&](){s^=s<<13;s^=s>>7;s^=s<<17;return s;};
    for(int i=0;i<n;++i){
        auto b=m.pos[i];int l[2]{b.lx,b.ly},r[2]{b.rx,b.ry};
        for(int t=0;t<2;++t){
            int seq[8]{1,3,5,7,9,11,13,15};
            for(int j=7;j>0;--j)std::swap(seq[j],seq[rng()%(j+1)]);
            for(int j=0;j<8;++j)panel[i][j][t]=l[t]+(r[t]-l[t])*seq[j]/16;
        }
    }
    for(int x=0;x<n&&iq045::Clock::now()<end;++x){
        int z[20],main[4],cross[6],nm=0,nc=0;
        iq045::nearest<20>(n,x,std::min(n,20),[&](int u){return m.length(x,u);},z);
        for(int j=1;j<std::min(n,20);++j){
            int a=z[j];
            if(own[a]==own[x]){if(nm<4)main[nm++]=a;}
            else if(nc<6)cross[nc++]=a;
        }
        Motif best{x,-1,-1,0};
        for(int i=0;i<nm;++i)for(int j=0;j<nc;++j){
            int a=main[i],b=cross[j];
            int e=m.edge(x,a),f=m.edge(x,b),h=m.edge(a,b);
            if(m.upper[e]<=m.lower[f]||m.upper[f]<=m.lower[e]||
               m.lower[h]>std::max(m.upper[e],m.upper[f]))continue;
            float A[3]{},B[3]{},mean_a=0,mean_b=0;
            for(int it=0;it<8;++it){
                auto q=[&](int u,int v){
                    const int X=panel[u][it][0]-panel[v][it][0],Y=panel[u][it][1]-panel[v][it][1];
                    return int(std::sqrt(double(X*X+Y*Y)));
                };
                const int u=q(x,a),v=q(x,b),w=q(a,b);
                std::pair t{w,h},p0{u,e},p1{v,f};
                const int r=t>std::max(p0,p1)?2:p0>p1?1:0;
                A[r]+=u;B[r]+=v;mean_a+=u;mean_b+=v;
            }
            float gain=std::min(mean_a,mean_b);
            for(int j=0;j<3;++j)gain-=std::min(A[j],B[j]);
            assert(gain>=0);
            if(gain>best.value)best={x,a,b,gain};
        }
        if(best.a>=0)all.push_back(best);
    }
    std::sort(all.begin(),all.end(),[](auto a,auto b){return std::pair{-a.value,a.x}<std::pair{-b.value,b.x};});
    auto arr=[](auto a){std::array<int,3> s{a.x,a.a,a.b};std::sort(s.begin(),s.end());return s;};
    std::vector<unsigned char> used(n);
    std::vector<P3> keep;
    for(int t=0;t<int(all.size())&&int(keep.size())<K&&iq045::Clock::now()<end;++t){
        auto w=arr(all[t]);
        if(std::any_of(w.begin(),w.end(),[&](int v){return used[v]!=0;}))continue;
        if(all[t].value<0.02f*m.width)break;
        std::vector<std::array<int,3>> pack{w};
        P3 q;q.ids.assign(w.begin(),w.end());q.pivots.push_back(all[t].x);
        for(int v:w)used[v]=1;
        if(bundle)for(int i=t+1;i<int(all.size())&&q.ids.size()+3<=size_t(m.limit);++i){
            auto z=arr(all[i]);
            if(std::any_of(z.begin(),z.end(),[&](int v){return used[v]!=0;}))continue;
            float hi=0;
            for(int a:z)for(int b:z)hi=std::max(hi,m.upper[m.edge(a,b)]);
            bool separated=std::all_of(pack.begin(),pack.end(),[&](auto p){
                float ub=hi;
                for(int a:p)for(int b:p)ub=std::max(ub,m.upper[m.edge(a,b)]);
                for(int a:z)for(int b:p)if(m.lower[m.edge(a,b)]<=ub)return false;
                return true;
            });
            if(!separated)continue;
            pack.push_back(z);
            q.ids.insert(q.ids.end(),z.begin(),z.end());
            q.pivots.push_back(all[i].x);
            for(int v:z)used[v]=1;
        }
        std::sort(q.ids.begin(),q.ids.end());
        keep.push_back(std::move(q));
    }
    return keep;
}
}
