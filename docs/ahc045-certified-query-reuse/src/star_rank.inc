    // Predict the whole-group probe with the fixed old tree plus the new star.
    // Only the actual oracle's integer reply is ever used for proof or output.
    auto evaluate_probe=[&](int B, int u, int second){
        const auto &G=g[B];
        int k=G.size(),n=k+1+(second>=0);
        assert(k>=3&&n<=15&&(int)known[B].size()+1==k);
        struct E{int a,b;float w;};
        std::array<int,15> ids{};
        std::copy(G.begin(),G.end(),ids.begin());ids[k]=u;
        if(second>=0)ids[k+1]=second;
        std::array<std::pair<int,int>,48> st{};
        int size=0;
        for(auto [a,b]:known[B]){
            const int x=std::find(ids.begin(),ids.begin()+k,a)-ids.begin();
            const int y=std::find(ids.begin(),ids.begin()+k,b)-ids.begin();
            assert(x<k&&y<k);st[size++]={x,y};
        }
        for(int a=k;a<n;++a)for(int b=0;b<a;++b)st[size++]={a,b};
        constexpr int samples=D2_RANK==2?4:1;
        float expected=0;
        auto hash=[](unsigned x){
            x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);
        };
        for(int s=0;s<samples;++s){
            int px[15],py[15],mx[15],my[15];
            if constexpr(samples>1)for(int j=0;j<n;++j){
                auto p=m.pos[ids[j]];
                unsigned h=hash(ids[j]*17u+s*0x9e3779b9u);
                px[j]=p.lx+(h%(p.rx-p.lx+1));py[j]=p.ly+((h>>15)%(p.ry-p.ly+1));
                mx[j]=(p.lx+p.rx)/2;my[j]=(p.ly+p.ry)/2;
            }
            std::array<E,48> cand;
            float orig=0;
            for(int i=0;i<size;++i){
                auto [a,b]=st[i];int e=m.edge(ids[a],ids[b]);
                float w=m.cost[e];
                if constexpr(samples>1){
                    int x=px[a]-px[b],y=py[a]-py[b],dx=mx[a]-mx[b],dy=my[a]-my[b];
                    float shift=float(std::sqrt(double(x*x+y*y))-std::sqrt(double(dx*dx+dy*dy)));
                    w=std::clamp(w+0.5f*shift,m.lower[e],m.upper[e]);
                }
                cand[i]={a,b,w};if(i<k-1)orig+=w;
            }
            std::sort(cand.begin(),cand.begin()+size,[](E x,E y){return std::tuple{x.w,x.a,x.b}<std::tuple{y.w,y.a,y.b};});
            int par[15],deg[15]{},other[15]{};float edge_w[15]{};
            std::iota(par,par+n,0);
            auto find=[&](int a){while(a!=par[a]){par[a]=par[par[a]];a=par[a];}return a;};
            float total=0;
            for(int j=0,used=0;j<size&&used<n-1;++j){
                auto z=cand[j];
                int p=find(z.a),q=find(z.b);
                if(p!=q){par[p]=q;++used;total+=z.w;++deg[z.a];++deg[z.b];
                    other[z.a]=z.b;other[z.b]=z.a;edge_w[z.a]=edge_w[z.b]=z.w;}
            }
            float helpful[2]{-1,-1};
            for(int i=0;i<k;++i)if(deg[i]==1&&other[i]>=k)
                helpful[other[i]-k]=std::max(helpful[other[i]-k],edge_w[i]);
            float saved=0;
            if(second<0){
                if(helpful[0]>=0)saved=std::max(0.0f,orig-total+helpful[0]);
            }else{
                if(helpful[0]>=0&&helpful[1]>=0)saved=std::max(0.0f,orig-total+helpful[0]+helpful[1]);
                for(int j=0;j<2;++j)if(helpful[j]>=0&&deg[k+(j^1)]==1)
                    saved=std::max(saved,orig-total+helpful[j]+edge_w[k+(j^1)]);
            }
            expected+=saved;
        }
        return expected/samples;
    };
