#define AHC051_OUTLETS_LIBRARY_ONLY
#include "incumbent.cpp"
#include "majority_fit.hpp"
#include <fstream>
using namespace std;
using namespace reconvergent_vote;
struct Geometry{int source,a,b,x,y,z;};
struct Best{vector<Node> g;vector<int> id;int root=-1;double value=-1.;int source=-1;};
struct Metric{
    int proposals=0,legal=0, triples=0,hompos=0,coordpos=0,exactpos=0,
       gated_loss=0,coord_loss=0,matchedonly=0,changed=0,oldpaths=0,delta_cells=0,rounds=0,
       fixedChosen=-1,matchedChosen=-1,reassigned=0;
    long long tested=0, skipped=0, pairs=0, ns[4]{};
    int total_sources=0,shadow_gate=0,gate_placed=0;
    double maxerror=0.,sumExtra=0.,maxExtra=0.,rematchExtra=0.;
};
static void save(const Problem& p,Best& b,double v,int source=-1) {
    if(v>b.value){b.value=v;b.g=p.g;b.id=p.id;b.root=p.root;b.source=source;}
}
static void load(Problem& p,const Best& b) {
    p.g=b.g;p.id=b.id;p.root=b.root;p.reorder();
}
static void emit(const Problem& p,const Best& b,const string& prefix,const string& arm){
    ofstream out(prefix+"."+arm+".out");assert(out);
    for(int i=0;i<p.n;++i)out<<b.id[i]<<(i+1==p.n?'\n':' ');
    out<<b.root<<'\n';
    for(int u=p.n;u<p.in;++u){
        const auto q=b.g[u];
        if(q.k<0)out<<"-1\n";
        else out<<q.k<<' '<<q.a<<' '<<q.b<<'\n';
    }
    cout<<"result "<<arm<<' '<<llround(1e9*(1-b.value/p.n))<<' '<<b.source<<'\n';
}
static optional<Geometry> site(const Problem& p,const outlets::Context<Problem>& c,int v,Metric& m) {
    const auto a=p.g[v].a,b=p.g[v].b;
    if(a==b)return {};
    vector<Edge> old;
    for(const auto e:c.edges)if(e.a!=v)old.push_back(e);
    const auto can=[&](Edge e){for(auto t:old)if(p.crosses(e,t))return false;return true;};
    const auto A=p.points[a],B=p.points[b],V=p.points[v];
    vector<int> pos[3];
    for(int r=0;r<3;++r){
        const double uX=r==0?.60*V.x+.40*A.x:r==1?.60*V.x+.40*B.x:.35*V.x+.325*(A.x+B.x);
        const double uY=r==0?.60*V.y+.40*A.y:r==1?.60*V.y+.40*B.y:.35*V.y+.325*(A.y+B.y);
        vector<pair<double,int>> dist;
        for(int j=p.n;j<p.in;++j)if(p.g[j].k<0){
            const auto q=p.points[j];
            dist.emplace_back((q.x-uX)*(q.x-uX)+(q.y-uY)*(q.y-uY),j);
        }
        sort(dist.begin(),dist.end()); 
        for(auto [_,j]:dist){
            if(pos[r].size()>=12)break;
            const bool ok=r==0?can({v,j})&&can({j,a}):r==1?can({v,j})&&can({j,b}):can({j,a})&&can({j,b});
            if(ok)pos[r].push_back(j);
        }
        if(pos[r].empty())return {};
    }
    bool X[12][12]{},Y[12][12]{};
    for(int i=0;i<int(pos[0].size());++i)for(int k=0;k<int(pos[2].size());++k)
        X[i][k]=pos[0][i]!=pos[2][k]&&can({pos[0][i],pos[2][k]});
    for(int j=0;j<int(pos[1].size());++j)for(int k=0;k<int(pos[2].size());++k)
        Y[j][k]=pos[1][j]!=pos[2][k]&&can({pos[1][j],pos[2][k]});
    for(int i=0;i<int(pos[0].size());++i)for(int j=0;j<int(pos[1].size());++j)
      for(int k=0;k<int(pos[2].size());++k){
        ++m.triples;
        const int x=pos[0][i],y=pos[1][j],z=pos[2][k];
        if(x==y||!X[i][k]||!Y[j][k])continue;
        const Edge edges[]={{v,x},{v,y},{x,a},{x,z},{y,z},{y,b},{z,a},{z,b}};
        bool ok=true;
        for(int e=0;e<8&&ok;++e)for(int f=0;f<e&&ok;++f)if(p.crosses(edges[e],edges[f]))ok=false;
        if(ok)return Geometry{v,a,b,x,y,z};
      }
    return {};
}
static void install(Problem& p,Geometry g,const Choice& fit){
    auto node=[&](int i,int a,int b){const int t=fit[i];return (t&1)?Node{b,a,t/2}:Node{a,b,t/2};};
    p.g[g.source]=node(0,g.x,g.y);p.g[g.x]=node(1,g.a,g.z);
    p.g[g.y]=node(2,g.z,g.b);p.g[g.z]=node(3,g.a,g.b);
    p.reorder();
}
static Vec weights(const Problem& p,const outlets::Context<Problem>& c,Geometry t){
    Vec w{};
    for(int j=0;j<p.n;++j)w[j]=c.flow[t.source][j]*(c.value[t.a][j]-c.value[t.b][j]);
    return w;
}
static double exact_delta(const Problem& p,const outlets::Context<Problem>& before,Problem& trial,
                         Geometry g,const Rows& table,const Fit& choice,Metric& m){
    const outlets::Context<Problem> after(trial);
    const Vec w=weights(p,before,g);
    const auto typ=p.g[g.source].k;
    double target=before.whole()+choice.value;
    for(int j=0;j<p.n;++j)target-=w[j]*p.p[typ][j];
    const double observed=after.whole();
    assert(abs(observed-target)<1e-10);
    vector<Vec> delta(p.in);
    for(int j=0;j<p.n;++j){
        const auto& a=choice.sel;
        const double pr=polynomial(table.prob(a[0],j),table.prob(a[1],j),table.prob(a[2],j),table.prob(a[3],j));
        const double diff=before.flow[g.source][j]*(pr-p.p[typ][j]);
        delta[g.a][j]+=diff;delta[g.b][j]-=diff;
    }
    for(int u:before.order){
        bool changed=false;
        for(int j=0;j<p.n;++j){
            const double e=abs(delta[u][j]-(after.flow[u][j]-before.flow[u][j]));
            m.maxerror=max(m.maxerror,e);assert(e<1e-10);
            changed|=abs(delta[u][j])>1e-12;
        }
        m.oldpaths+=1;m.delta_cells+=changed;
        if(u<p.n||u==g.source)continue;
        const auto [a,b,t]=p.g[u];
        for(int j=0;j<p.n;++j){
            const double d=delta[u][j];
            delta[a][j]+=d*p.p[t][j];delta[b][j]+=d*(1-p.p[t][j]);
        }
    }
    for(int j=0;j<p.n;++j){
        double sum=0;
        for(int u=0;u<p.n;++u)sum+=delta[u][j];
        assert(abs(sum)<1e-10);
    }
    return observed;
}
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);assert(argc==2||argc==3);
    Problem p;p.read();Problem warm=p;
    vector<int> order(p.n);iota(order.begin(),order.end(),0);
    Best base;
    for(int t=0;t<3;++t){
        if(t)shuffle(order.begin(),order.end(),p.rng);
        p.build(order);p.init();save(p,base,p.match());
        p.fit_tree(Clock::time_point::max(),[&](double s){save(p,base,s);});
    }
    if(argc==3){
        const auto infinity=Clock::time_point::max();
        for(int i=0;i<12;++i){
            load(p,base);
            if(!p.graft(infinity))break;
            save(p,base,p.match());
            p.fit_tree(infinity,[&](double z){save(p,base,z);});
        }
        pair51::Stats st;outlets::Meter met;majority51::Meter maj;
        for(int i=0;i<3;++i){
            load(p,base);
            if(!p.rewire_sweep(infinity,met))break;
            save(p,base,p.match());
            p.fit_tree(infinity,[&](double z){save(p,base,z);});
        }
        for(int i=0;i<3;++i){
            load(p,base);
            if(!majority51::apply(p,infinity,maj))break;
            save(p,base,p.match());
            p.fit_tree(infinity,[&](double z){save(p,base,z);});
        }
        for(int i=0;i<4;++i){
            load(p,base);
            if(!bridge51::sweep(p,infinity,1,st))break;
            save(p,base,p.match());
            p.fit_tree(infinity,[&](double z){save(p,base,z);});
        }
    }
    load(p,base);const outlets::Context<Problem> C(p);assert(abs(C.whole()-base.value)<1e-10);
    Rows table(p.p,p.n);Metric m;
    vector<pair<double,int>> sites,gate;
    vector<bool> gated(p.in);
    for(int v:p.top)if(v>=p.n&&p.g[v].a!=p.g[v].b){
        auto w=weights(p,C,Geometry{v,p.g[v].a,p.g[v].b,-1,-1,-1});
        double mass=0.;
        for(int j=0;j<p.n;++j)mass+=abs(w[j]);
        if(mass>1e-12) {
            ++m.total_sources;
            double was=0.;
            for(int j=0;j<p.n;++j)was+=w[j]*table.prob(2*p.g[v].k,j);
            gated[v]=table.homogeneous(w).value<=was+1e-11;
            if(gated[v]){++m.shadow_gate;gate.emplace_back(-mass,v);}
            if(!gated[v]||argc==2)sites.emplace_back(-mass,v);
        }
    }
    sort(sites.begin(),sites.end());sort(gate.begin(),gate.end());
    if(argc==3){
        if(sites.size()>18)sites.resize(18);
        if(gate.size()>12)gate.resize(12);
        sites.insert(sites.end(),gate.begin(),gate.end());
    }
    Best hom=base,coord=base,exact=base,matched=base,post=base;
    for(auto [_,v]:sites){
        if(argc==2&&(m.legal>=12||m.proposals>=26))break;
        ++m.proposals;
        if(argc==3&&!gated[v]&&m.legal-m.gate_placed>=12)continue;
        const auto geom=site(p,C,v,m);if(!geom)continue;
        ++m.legal;m.gate_placed+=gated[v];
        const auto g=*geom;const auto w=weights(p,C,g);
        const auto st=Clock::now();const auto h=table.homogeneous(w);const auto at=Clock::now();
        const auto d=table.coordinate(w,h);const auto bt=Clock::now();
        Fit e,f;
        for(int j=0;j<2;++j){
            const int arm=(j+m.legal)&1;
            const auto t=Clock::now();
            if(arm==0)e=table.exact(w,d,[]{return false;});
            else f=table.exact_fast(w,d,[]{return false;});
            m.ns[2+arm]+=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-t).count();
        }
        m.ns[0]+=chrono::duration_cast<chrono::nanoseconds>(at-st).count();
        m.ns[1]+=chrono::duration_cast<chrono::nanoseconds>(bt-at).count();
        assert(e.complete&&e.value>=d.value-1e-10&&d.value>=h.value-1e-10);
        assert(f.complete&&e.value==f.value&&e.sel==f.sel);
        m.tested+=e.tested;m.skipped+=e.pruned;m.pairs+=e.pairs;
        double was=0.;
        for(int j=0;j<p.n;++j)was+=w[j]*table.prob(2*p.g[v].k,j);
        m.hompos+=h.value>was+1e-11;m.coordpos+=d.value>was+1e-11;m.exactpos+=e.value>was+1e-11;
        m.gated_loss+=h.value<=was+1e-11&&e.value>was+1e-11;
        m.coord_loss+=e.value>d.value+1e-11;
        m.sumExtra+=e.value-d.value;m.maxExtra=max(m.maxExtra,e.value-d.value);
        load(warm,base);install(warm,g,h.sel);
        const double vh=exact_delta(p,C,warm,g,table,h,m);save(warm,hom,vh,v);
        load(warm,base);install(warm,g,d.sel);
        const double vd=exact_delta(p,C,warm,g,table,d,m);save(warm,coord,vd,v);
        load(warm,base);install(warm,g,e.sel);
        const double ve=exact_delta(p,C,warm,g,table,e,m);
        const bool becomesBest=ve>exact.value;
        save(warm,exact,ve,v);
        const double va=warm.match();
        assert(va>=ve-1e-10&&abs(va-outlets::Context<Problem>(warm).whole())<1e-10);
        m.changed+=warm.id!=base.id;m.matchedonly+=ve<=base.value+1e-11&&va>base.value+1e-11;
        m.rematchExtra+=va-ve;
        if(becomesBest){post=base;save(warm,post,va,v);}
        save(warm,matched,va,v);
        cout<<setprecision(14)<<"probe "<<v<<' '<<g.a<<' '<<g.b<<' '<<g.x<<' '<<g.y<<' '<<g.z
            <<' '<<was<<' '<<h.value<<' '<<d.value<<' '<<e.value<<' '<<va-ve<<' '<<e.tested<<' '<<e.pruned<<'\n';
    }
    assert(base.value<=hom.value+1e-10&&hom.value<=coord.value+1e-10&&coord.value<=exact.value+1e-10
      &&exact.value<=post.value+1e-10&&post.value<=matched.value+1e-10);
    emit(p,base,argv[1],"warm");emit(p,hom,argv[1],"hom");emit(p,coord,argv[1],"coord");
    emit(p,exact,argv[1],"exact");emit(p,post,argv[1],"reassign");emit(p,matched,argv[1],"choose_reassign");
    cout<<setprecision(16)<<"metrics proposals "<<m.proposals<<" legal "<<m.legal<<" triples "<<m.triples
      <<" hompos "<<m.hompos<<" coordpos "<<m.coordpos<<" exactpos "<<m.exactpos<<" gated "<<m.gated_loss
      <<" coordloss "<<m.coord_loss<<" assign_only "<<m.matchedonly<<" assign_change "<<m.changed
      <<" visited "<<m.oldpaths<<" changed_visited "<<m.delta_cells<<" max_delta_error "<<m.maxerror
      <<" kernel_pairs "<<m.pairs<<" kernel_tested "<<m.tested<<" kernel_pruned "<<m.skipped
      <<" total_exact_vs_coord "<<m.sumExtra<<" max_exact_vs_coord "<<m.maxExtra<<" assign_gain "<<m.rematchExtra
      <<" hom_ns "<<m.ns[0]<<" coord_ns "<<m.ns[1]<<" exact_ns "<<m.ns[2]<<" faster_ns "<<m.ns[3]
      <<" allsource "<<m.total_sources<<" gatesource "<<m.shadow_gate<<" gateplaced "<<m.gate_placed<<'\n';
}
