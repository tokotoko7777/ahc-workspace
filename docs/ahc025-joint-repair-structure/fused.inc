namespace jfused25 {
using namespace std;
struct Info{int f=0,split=0,accepted=0,different=0;double pairing=0.,first=0.,end=0.;} info;
void start(Balancer& b,const Moments& m,mt19937 rng,cert::Clock::time_point stop){
    const int n=b.n,d=b.d;
    jstart25::Parent p(b,m);
    vector<int> items(n);
    iota(items.begin(),items.end(),0);
    stable_sort(items.begin(),items.end(),[&](int x,int y){return m.mean[x]>m.mean[y];});
    const double nominal=accumulate(m.mean.begin(),m.mean.begin()+n,0.)/d;
    vector<vector<int>> bundle;
    int l=0;
    while(l<d/2&&m.mean[items[l]]>=nominal){bundle.push_back({items[l]});++l;}
    const int h=(n-l)/2;
    if((n-l)%2)bundle.push_back({items[l+2*h]});
    vector<vector<double>> w(h,vector<double>(h));
    for(int i=0;i<h;++i)for(int j=0;j<h;++j){
        const int a=items[l+i],c=items[l+h+j];
        const double sum=m.mean[a]+m.mean[c];
        w[i][j]=sum*sum+2*m.C[a][c];
    }
    vector<int> assignment;
    if constexpr(J25_START==11||J25_START==13||J25_START==15)assignment=hungarian_minimum_assignment(w);
    else{
        assignment.resize(h);
        for(int i=0;i<h;++i)assignment[i]=h-i-1;
    }
    for(int i=0;i<h;++i){
        const int a=items[l+i],c=items[l+h+assignment[i]];
        bundle.push_back({a,c}); info.different+=assignment[i]!=h-i-1;
        info.pairing+=w[i][assignment[i]];
    }
    const int B=bundle.size(); info.f=B;
    vector<array<double,100>> H(B);
    vector<double> mean(B,0.);
    for(int i=0;i<B;++i){
        for(int x:bundle[i])mean[i]+=m.mean[x];
        for(int j=0;j<B;++j)for(int x:bundle[i])for(int y:bundle[j])H[i][j]+=p.H[x][y];
    }
    vector<int> order(B);iota(order.begin(),order.end(),0);
    stable_sort(order.begin(),order.end(),[&](int x,int y){return mean[x]>mean[y];});
    vector<vector<int>> pack(d),best;
    vector<array<double,100>> adj(d);
    double loss=0.;
    for(int i:order){
        int a=0;
        for(int j=1;j<d;++j){
            if(tuple{!pack[j].empty(),adj[j][i],j}<tuple{!pack[a].empty(),adj[a][i],a})a=j;
        }
        loss+=2*adj[a][i]+H[i][i];
        pack[a].push_back(i);
        for(int j=0;j<B;++j)adj[a][j]+=H[i][j];
    }
    info.first=loss;double record=loss;best=pack;
    for(int it=0;it<J25_BLOCK_STEPS*8;++it){
        if((it&127)==0&&cert::Clock::now()>=stop)break;
        const int a=rng()%d,c0=rng()%(d-1),c=c0+(c0>=a);
        const int ai=rng()%pack[a].size(),ci=rng()%pack[c].size(),x=pack[a][ai];
        const int y=it%5==0&&pack[a].size()>1?-1:pack[c][ci];
        double dev=adj[c][x]-adj[a][x]+H[x][x];
        if(y>=0)dev+=adj[a][y]-adj[c][y]+H[y][y]-2*H[x][y];
        dev*=2.;
        const double f=1.-double(it)/(J25_BLOCK_STEPS*8),T=.07*f*f*f+.00005;
        if(dev>0&&(dev>T*12||generate_canonical<double,32>(rng)>=exp(-dev/T)))continue;
        ++info.accepted;
        if(y>=0)swap(pack[a][ai],pack[c][ci]);
        else{pack[a][ai]=pack[a].back();pack[a].pop_back();pack[c].push_back(x);}
        loss+=dev;
        for(int j=0;j<B;++j){
            const double v=H[x][j]-(y>=0?H[y][j]:0.);
            adj[a][j]-=v;adj[c][j]+=v;
        }
        if(loss<record-1.e-9){best=pack;record=loss;}
    }
    p.g.assign(d,{});
    for(int a=0;a<d;++a)for(int v:best[a])for(int x:bundle[v])p.g[a].push_back(x);
    assert(abs(p.trueModel()-record)<1.e-7*(1+abs(record)));
    p.update();
    if constexpr(J25_START>=15){
        /* MIXED */
    }else if constexpr(J25_START!=13&&J25_START!=14)p.refine(rng,J25_BLOCK_STEPS,stop,false);
    else p.spread(rng,J25_BLOCK_STEPS,stop);
    info.end=p.trueModel();
    p.exportBag(b,m);
}
}
