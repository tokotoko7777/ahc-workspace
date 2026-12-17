#define main prior_geometry_main
#include "geometry2.cpp"
#undef main
struct TreeFit{array<int,3> type{};double value=-1e99;};
static TreeFit adaptive(const Rows& table,const Vec& w){
    TreeFit out;
    double base=0;
    for(int j=0;j<table.n;++j)base+=.5*w[j];
    for(int r=0;r<int(table.p.size());++r){
        Vec left{},right{};
        for(int j=0;j<table.n;++j){
            const auto q=table.p[r][j];
            left[j]=w[j]*q;right[j]=w[j]*(1-q);
        }
        double a=-1.,b=-1.;int t=-1,u=-1;
        for(int i=0;i<int(table.p.size());++i){
            double x=0.,y=0.;
            for(int j=0;j<table.n;++j){x+=left[j]*table.r[i][j];y+=right[j]*table.r[i][j];}
            if(abs(x)>a){a=abs(x);t=2*i+(x<0);}
            if(abs(y)>b){b=abs(y);u=2*i+(y<0);}
        }
        if(base+a+b>out.value)out={{{2*r,t,u}},base+a+b};
    }
    return out;
}
static optional<Geometry> embed3(const Problem& p,const outlets::Context<Problem>& C,int v,
                              long long &eligible,long long &pairs,long long &crosses){
    const auto [a,b,old]=p.g[v];assert(a!=b);
    vector<Edge> remain;
    for(auto e:C.edges)if(e.a!=v)remain.push_back(e);
    const auto can=[&](Edge e){for(auto f:remain)if(p.crosses(e,f))return false;return true;};
    vector<pair<double,int>> merit;
    const auto V=p.points[v],A=p.points[a],B=p.points[b];
    const auto cx=.60*V.x+.20*(A.x+B.x),cy=.60*V.y+.20*(A.y+B.y);
    for(int j=p.n;j<p.in;++j)if(p.g[j].k<0){
        const auto q=p.points[j];
        const double dx=q.x-cx,dy=q.y-cy;
        merit.emplace_back(dx*dx+dy*dy,j);
    }
    sort(merit.begin(),merit.end());
    vector<int> candidate;
    for(auto [d,j]:merit){
        if(candidate.size()==24)break;
        if(can({v,j})&&can({j,a})&&can({j,b})){
            candidate.push_back(j);++eligible;
        }
    }
    for(int i=0;i<int(candidate.size());++i)for(int j=i+1;j<int(candidate.size());++j){
        ++pairs;
        const int x=candidate[i],y=candidate[j];
        const Edge edges[]={{v,x},{v,y},{x,a},{x,b},{y,a},{y,b}};
        bool good=true;
        for(int ei=0;ei<6&&good;++ei)for(int ej=0;ej<ei&&good;++ej)if(p.crosses(edges[ei],edges[ej])){
            good=false;++crosses;
        }
        if(good)return Geometry{v,a,b,x,y,-1};
    }
    return {};
}
static void place3(Problem& p,const Geometry& g,const TreeFit& t) {
    const auto node=[&](int l,int a,int b){
        const int r=t.type[l];return r&1?Node{b,a,r/2}:Node{a,b,r/2};};
    p.g[g.source]=node(0,g.x,g.y);
    p.g[g.x]=node(1,g.a,g.b);p.g[g.y]=node(2,g.a,g.b);
    p.reorder();
}
static void read_board(Problem& p,string f){
    ifstream in(f);assert(in);
    p.id.resize(p.n);for(int&v:p.id)in>>v;
    in>>p.root;
    p.g.assign(p.in,{});
    for(int i=p.n;i<p.in;++i){auto& v=p.g[i];in>>v.k;if(v.k>=0)in>>v.a>>v.b;}
    assert(in);p.reorder();
}
static double literal(const Rows& r,const Vec&w,const array<int,3>& z){
    double s=0;
    for(int j=0;j<r.n;++j){
        auto a=r.prob(z[0],j),b=r.prob(z[1],j),c=r.prob(z[2],j);
        s+=w[j]*(a*b+(1-a)*c);
    }
    return s;
}
static void unit(){
    mt19937 rng(78563);
    int ct=0;double err=0;
    for(int u=0;u<500;++u){
        int n=rng()%7+1,K=rng()%6+1;
        vector<Vec> ps(K);Vec w{};
        for(int i=0;i<n;++i){w[i]=(int(rng()%2001)-1000.)/500.;
            for(auto& v:ps)v[i]=(rng()%1001)*.001;}
        Rows r(ps,n);
        double brute=-1e99;
        for(int a=0;a<2*K;++a)for(int b=0;b<2*K;++b)for(int c=0;c<2*K;++c)
          brute=max(brute,literal(r,w,{a,b,c}));
        auto z=adaptive(r,w);
        err=max(err,abs(z.value-brute));
        assert(abs(z.value-literal(r,w,z.type))<1e-11&&err<1e-11);
        ++ct;
    }
    cout<<"verified "<<ct<<" max_error "<<setprecision(15)<<err<<'\n';
}
int main(int argc,char**argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    if(argc==2&&string_view(argv[1])=="unit"){unit();return 0;}
    assert(argc==3);Problem p;p.read();read_board(p,argv[1]);
    const outlets::Context<Problem> C(p);const double base=C.whole();
    Rows table(p.p,p.n);
    Problem trial=p;
    Best baseout,tree,diamond,combine;
    save(p,baseout,base);tree=diamond=combine=baseout;
    vector<pair<double,int>> order;
    for(int v:p.top)if(v>=p.n&&p.g[v].a!=p.g[v].b){
        Geometry g{v,p.g[v].a,p.g[v].b,-1,-1,-1};
        auto w=weights(p,C,g);double s=0.;
        for(int j=0;j<p.n;++j)s+=abs(w[j]);
        if(s>1e-12)order.emplace_back(-s,v);
    }
    sort(order.begin(),order.end()); if(order.size()>18)order.resize(18);
    int counts[2]{},pos[2]{},only[2]{},both=0,treebetter=0,treeworse=0;
    double both_gain[2]{},unique_gain[2]{};
    long long geom_ns[2]{},fit_ns[2]{},eligible=0,pairs=0,cross=0;
    Metric dd;
    int turn=0;
    for(auto [norm,v]:order){
        double val[2]{base,base};
        bool legal[2]{};
        for(int ii=0;ii<2;++ii){
            const int arm=(ii+turn)&1;
            const auto t=Clock::now();
            auto G=arm==0?embed3(p,C,v,eligible,pairs,cross):site(p,C,v,dd);
            const auto z=Clock::now();
            geom_ns[arm]+=chrono::duration_cast<chrono::nanoseconds>(z-t).count();
            if(!G)continue;
            ++counts[arm];legal[arm]=true;
            const auto w=weights(p,C,*G);
            const auto st=Clock::now();
            double predicted=0.;
            load(trial,baseout);
            if(arm==0){
                const auto fit=adaptive(table,w);
                fit_ns[arm]+=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-st).count();
                predicted=fit.value;place3(trial,*G,fit);
            }else{
                const auto h=table.homogeneous(w);
                const auto d=table.coordinate(w,h);
                const auto f=table.exact_fast(w,d,[]{return false;});
                fit_ns[arm]+=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-st).count();
                predicted=f.value;install(trial,*G,f.sel);
            }
            double old=0;
            for(int j=0;j<p.n;++j)old+=w[j]*p.p[p.g[v].k][j];
            const auto actual=outlets::Context<Problem>(trial).whole();
            assert(abs(actual-(base+predicted-old))<1e-10);
            val[arm]=actual;pos[arm]+=actual>base+1e-11;
            save(trial,arm?diamond:tree,actual,v);save(trial,combine,actual,v);
        }
        if(legal[0]&&legal[1]){
            ++both;
            treebetter+=val[0]>val[1]+1e-11;treeworse+=val[0]<val[1]-1e-11;
            for(int i=0;i<2;++i)both_gain[i]+=val[i]-base;
        }else for(int i=0;i<2;++i)if(legal[i]){++only[i];unique_gain[i]+=val[i]-base;}
        cout<<setprecision(14)<<"site "<<v<<' '<<p.g[v].a<<' '<<p.g[v].b<<' '<<legal[0]<<' '<<legal[1]
           <<' '<<val[0]-base<<' '<<val[1]-base<<'\n';
        ++turn;
    }
    const string prefix=argv[2];
    emit(p,baseout,prefix,"warm");emit(p,tree,prefix,"tree");emit(p,diamond,prefix,"diamond");emit(p,combine,prefix,"union");
    cout<<setprecision(16)<<"compare sources "<<order.size()<<" tree_legal "<<counts[0]<<" diamond_legal "<<counts[1]
        <<" tree_positive "<<pos[0]<<" diamond_positive "<<pos[1]<<" both "<<both
        <<" only_tree "<<only[0]<<" only_diamond "<<only[1]<<" common_better "<<treebetter<<" common_worse "<<treeworse
        <<" tree_gain_both "<<both_gain[0]<<" diamond_gain_both "<<both_gain[1]
        <<" only_tree_gain "<<unique_gain[0]<<" only_diamond_gain "<<unique_gain[1]
        <<" tree_eligible "<<eligible<<" tree_pairs "<<pairs<<" tree_cross_fail "<<cross<<" diamond_triples "<<dd.triples
        <<" tree_geom_ns "<<geom_ns[0]<<" diamond_geom_ns "<<geom_ns[1]
        <<" tree_fit_ns "<<fit_ns[0]<<" diamond_fit_ns "<<fit_ns[1]<<'\n';
}
