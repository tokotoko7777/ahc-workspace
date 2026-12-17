#define main prior_geometry_main
#include "geometry2.cpp"
#undef main
using Port=array<int,4>;
using Mass4=array<Vec,4>;
struct Skel{Geometry g; Fit fit;double delta;};
struct Stats4 {
    long long offered=0,valid=0,blocked=0,ancestor=0,tied_trials=0,tied_cross=0,
        tried=0,cross=0,leaves=0,shadow_leaves=0,cut_bound=0,
        old_nodes=0,changed_nodes=0;
    int candidates=0,layouts=0,tied_gain=0,port_gain=0,loose_only=0,port_separate=0,
        final_merged=0,steps=0;
    double maxerr=0,expected_tied=0,expected_loose=0;
};
struct Options {int target;double value;};
struct Decision {Port place{};double value=-1e99;};
static void read_board(Problem& p,string f){
    ifstream in(f);assert(in);
    p.id.resize(p.n);for(int&v:p.id)in>>v;in>>p.root;
    p.g.assign(p.in,{});
    for(int i=p.n;i<p.in;++i){auto& v=p.g[i];in>>v.k;if(v.k>=0)in>>v.a>>v.b;}
    assert(in);p.reorder();
}
static Mass4 mixture(const Problem& p,const outlets::Context<Problem>& C,const Skel&s,const Rows& table){
    Mass4 mass{};
    for(int j=0;j<p.n;++j){
        const auto& t=s.fit.sel;
        const auto a=table.prob(t[0],j),b=table.prob(t[1],j),c=table.prob(t[2],j),d=table.prob(t[3],j);
        const auto f=C.flow[s.g.source][j];
        const double mixed=f*(a*(1-b)+(1-a)*c);
        mass[0][j]=f*a*b;
        mass[1][j]=f*(1-a)*(1-c);
        mass[2][j]=mixed*d;
        mass[3][j]=mixed*(1-d);
        assert(abs(mass[0][j]+mass[1][j]+mass[2][j]+mass[3][j]-f)<1e-11);
    }
    return mass;
}
static void retarget(Problem& p,const Skel& s,const Port& u) {
    const auto g=s.g;
    const auto node=[](int r,int a,int b){return (r&1)?Node{b,a,r/2}:Node{a,b,r/2};};
    const auto&t=s.fit.sel;
    p.g[g.source]=node(t[0],g.x,g.y);
    p.g[g.x]=node(t[1],u[0],g.z);p.g[g.y]=node(t[2],g.z,u[1]);
    p.g[g.z]=node(t[3],u[2],u[3]);
    p.reorder();
}
static double coarse_flow(const Problem& p,const outlets::Context<Problem>& C,const Port& u,const Mass4& mass){
    double value=0.;
    for(int i=0;i<4;++i)for(int j=0;j<p.n;++j)value+=mass[i][j]*C.value[u[i]][j];
    return value;
}
static void downstream_check(const Problem& p,const outlets::Context<Problem>& C,
                       const outlets::Context<Problem>& before,const outlets::Context<Problem>& after,
                       const Skel& s,const Port& u,const Mass4& m,Stats4 &z){
    const Port old={s.g.a,s.g.b,s.g.a,s.g.b};
    vector<Vec> d(p.in);
    for(int i=0;i<4;++i)for(int j=0;j<p.n;++j){
        d[old[i]][j]-=m[i][j];d[u[i]][j]+=m[i][j];
    }
    for(int v:C.order){
        bool changed=false;
        for(int j=0;j<p.n;++j){
            const double e=abs(d[v][j]-(after.flow[v][j]-before.flow[v][j]));
            assert(e<1e-10);z.maxerr=max(z.maxerr,e);
            changed|=abs(d[v][j])>1e-12;
        }
        ++z.old_nodes;z.changed_nodes+=changed;
        if(v<p.n||v==s.g.source)continue;
        const auto [a,b,t]=p.g[v];
        for(int j=0;j<p.n;++j){
            d[a][j]+=d[v][j]*p.p[t][j];d[b][j]+=d[v][j]*(1-p.p[t][j]);
        }
    }
    for(int j=0;j<p.n;++j){
        double sum=0;
        for(int v=0;v<p.n;++v)sum+=d[v][j];
        assert(abs(sum)<1e-11);
    }
}
static pair<Decision,Decision> choose(const Problem& p,const outlets::Context<Problem>& C,const Skel& s,const Mass4& w,Stats4& z){
    const auto g=s.g;
    const Port original={g.a,g.b,g.a,g.b};
    const Port roots={g.x,g.y,g.z,g.z};
    vector<Edge> retained={{g.source,g.x},{g.source,g.y},{g.x,g.z},{g.y,g.z}};
    for(auto e:C.edges)if(e.a!=g.source)retained.push_back(e);
    vector<bool> ancestors(p.in);
    vector<int> queue{g.source};ancestors[g.source]=true;
    for(size_t i=0;i<queue.size();++i)
      for(int x:C.parents[queue[i]])if(!ancestors[x]){ancestors[x]=true;queue.push_back(x);}
    vector<double> values[4];
    vector<Options> feasible[4];
    for(int j=0;j<4;++j){
        values[j].assign(p.in,-1e99);
        for(int t:C.graph){
            if(ancestors[t]){++z.ancestor;continue;}
            ++z.offered;
            const Edge edge{roots[j],t};
            bool ok=true;
            for(auto e:retained)if(p.crosses(edge,e)){ok=false;break;}
            if(!ok){++z.blocked;continue;}
            ++z.valid;
            double h=0.;
            for(int k=0;k<p.n;++k)h+=w[j][k]*C.value[t][k];
            values[j][t]=h;feasible[j].push_back({t,h});
        }
        assert(values[j][original[j]]>-1e98);
    }
    const auto clash=[&](int i,int a,int j,int b){
        return p.crosses({roots[i],a},{roots[j],b});
    };
    const auto order=[](const Options&a,const Options&b){return a.value!=b.value?a.value>b.value:a.target<b.target;};
    const auto total=[&](const Port&t){return values[0][t[0]]+values[1][t[1]]+values[2][t[2]]+values[3][t[3]];};
    Decision pair{original,total(original)};
    vector<Options> tiedA,tiedB;
    for(int t:C.graph){
        if(values[0][t]>-1e98&&values[2][t]>-1e98)tiedA.push_back({t,values[0][t]+values[2][t]});
        if(values[1][t]>-1e98&&values[3][t]>-1e98)tiedB.push_back({t,values[1][t]+values[3][t]});
    }
    sort(tiedA.begin(),tiedA.end(),order);sort(tiedB.begin(),tiedB.end(),order);
    assert(!tiedA.empty()&&!tiedB.empty());
    for(const auto [A,valueA]:tiedA){
        if(valueA+tiedB[0].value<pair.value-1e-12)break;
        for(const auto [B,valueB]:tiedB){
            const double upper=valueA+valueB;
            if(upper<pair.value-1e-12)break;
            if(upper<=pair.value+1e-12)continue;
            ++z.tied_trials;
            if(clash(0,A,1,B)||clash(0,A,3,B)||clash(2,A,1,B)||clash(2,A,3,B)){
                ++z.tied_cross;continue;
            }
            pair={{A,B,A,B},total({A,B,A,B})};
        }
    }
    Decision best=pair;
    array<int,4> seq={0,1,2,3};Port assign=pair.place;
    for(int i:seq){
        sort(feasible[i].begin(),feasible[i].end(),order);
        if(feasible[i].size()>8)feasible[i].resize(8);
        for(int t:{original[i],pair.place[i]}){
            if(ranges::none_of(feasible[i],[&](const auto e){return e.target==t;}))
                feasible[i].push_back({t,values[i][t]});
        }
        sort(feasible[i].begin(),feasible[i].end(),order);
    }
    sort(seq.begin(),seq.end(),[&](int a,int b){
        return std::pair{feasible[a].size(),a} < std::pair{feasible[b].size(),b};
    });
    double suffix[5]{};
    for(int j=3;j>=0;--j)suffix[j]=suffix[j+1]+feasible[seq[j]][0].value;
    const auto dfs=[&](auto&& self,int depth,double partial)->void{
        if(depth==4){++z.leaves;if(partial>best.value+1e-12)best={assign,total(assign)};return;}
        const int i=seq[depth];
        for(auto e:feasible[i]){
            if(partial+e.value+suffix[depth+1]<best.value-1e-12){++z.cut_bound;break;}
            ++z.tried;
            bool ok=true;
            for(int j=0;j<depth&&ok;++j)if(clash(i,e.target,seq[j],assign[seq[j]]))ok=false;
            if(!ok){++z.cross;continue;}
            assign[i]=e.target;self(self,depth+1,partial+e.value);
        }
    };
    dfs(dfs,0,0.);
    double brute=pair.value;
    for(auto a:feasible[0])for(auto b:feasible[1]){
        if(clash(0,a.target,1,b.target))continue;
        for(auto c:feasible[2]){
            if(clash(0,a.target,2,c.target)||clash(1,b.target,2,c.target))continue;
            for(auto d:feasible[3]){
                if(clash(0,a.target,3,d.target)||clash(1,b.target,3,d.target))continue;
                ++z.shadow_leaves;
                brute=max(brute,total({a.target,b.target,c.target,d.target}));
            }
        }
    }
    assert(abs(best.value-brute)<1e-10);
    return {pair,best};
}
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);assert(argc==3);
    Problem p;p.read();read_board(p,argv[1]);
    const outlets::Context<Problem> C(p);
    const Rows table(p.p,p.n);Problem trial=p,after=p;
    Stats4 m;Metric diag;
    Best warm,base,paired,loose;
    save(p,warm,C.whole());base=paired=loose=warm;
    vector<pair<double,int>> ranked;
    for(int v:p.top)if(v>=p.n&&p.g[v].a!=p.g[v].b){
        const auto w=weights(p,C,Geometry{v,p.g[v].a,p.g[v].b,-1,-1,-1});
        double s=0;for(int j=0;j<p.n;++j)s+=abs(w[j]);
        if(s>1e-12)ranked.emplace_back(-s,v);
    }
    sort(ranked.begin(),ranked.end());if(ranked.size()>18)ranked.resize(18);
    vector<Skel> candidates;
    for(auto [_,v]:ranked){
        const auto g=site(p,C,v,diag);if(!g)continue;
        const auto w=weights(p,C,*g);
        const auto hd=table.coordinate(w,table.homogeneous(w));
        const auto f=table.exact_fast(w,hd,[]{return false;});
        double old=0;for(int j=0;j<p.n;++j)old+=w[j]*p.p[p.g[v].k][j];
        candidates.push_back({*g,f,f.value-old});
    }
    m.layouts=candidates.size();
    sort(candidates.begin(),candidates.end(),[](const auto& a,const auto& b){
        return a.delta!=b.delta?a.delta>b.delta:a.g.source<b.g.source;
    });
    vector<int> which;
    for(int j=0;j<min(3,int(candidates.size()));++j)which.push_back(j);
    const int half=int(candidates.size())/2;
    if(half>=3)which.push_back(half);
    for(int index:which){
        ++m.candidates;
        const auto& s=candidates[index];const auto g=s.g;
        const Port old={g.a,g.b,g.a,g.b};
        const auto w=mixture(p,C,s,table);
        load(trial,warm);install(trial,g,s.fit.sel);
        const outlets::Context<Problem> cb(trial);
        assert(abs(cb.whole()-(C.whole()+s.delta))<1e-10);
        save(trial,base,cb.whole(),g.source);
        const auto opts=choose(p,C,s,w,m);
        const Decision decisions[]={opts.first,opts.second};
        double cost[2]{};
        const double oldw=coarse_flow(p,C,old,w);
        for(int i=0;i<2;++i){
            const auto d=decisions[i];
            load(after,warm);
            retarget(after,s,d.place);
            const outlets::Context<Problem> ca(after);
            const double x=ca.whole();
            assert(abs(x-(cb.whole()+d.value-oldw))<1e-10);
            assert(abs(d.value-coarse_flow(p,C,d.place,w))<1e-10);
            downstream_check(p,C,cb,ca,s,d.place,w,m);
            cost[i]=x;
            if(i==1&&x>loose.value+1e-12)m.final_merged=(d.place[0]==d.place[2]&&d.place[1]==d.place[3]);
            save(after,i?loose:paired,x,g.source);
        }
        const bool separated=opts.second.place[0]!=opts.second.place[2]||opts.second.place[1]!=opts.second.place[3];
        m.tied_gain+=cost[0]>cb.whole()+1e-11;
        m.port_gain+=cost[1]>cost[0]+1e-11;m.port_separate+=separated;
        m.loose_only+=cost[1]>cost[0]+1e-11&&cost[0]<=cb.whole()+1e-11;
        m.expected_tied+=cost[0]-cb.whole();m.expected_loose+=cost[1]-cost[0];
        cout<<setprecision(14)<<"site "<<g.source<<" gain "<<s.delta<<" tied "<<cost[0]-cb.whole()<<" untied "<<cost[1]-cost[0]
            <<" endpoints "<<opts.second.place[0]<<' '<<opts.second.place[1]<<' '<<opts.second.place[2]<<' '<<opts.second.place[3]<<'\n';
    }
    assert(base.value>=warm.value-1e-10&&paired.value>=base.value-1e-10&&loose.value>=paired.value-1e-10);
    emit(p,warm,argv[2],"warm");emit(p,base,argv[2],"fixed");emit(p,paired,argv[2],"paired");emit(p,loose,argv[2],"ports");
    cout<<setprecision(16)<<"metrics layouts "<<m.layouts<<" compare "<<m.candidates<<" offered "<<m.offered
        <<" ancestors "<<m.ancestor<<" valid "<<m.valid<<" blocked "<<m.blocked<<" tied_trials "<<m.tied_trials
        <<" tied_cross "<<m.tied_cross<<" explore "<<m.tried<<" cross "<<m.cross<<" leaves "<<m.leaves
        <<" full_leaves "<<m.shadow_leaves<<" bound "<<m.cut_bound<<" old_nodes "<<m.old_nodes<<" changed "<<m.changed_nodes
        <<" tied_wins "<<m.tied_gain<<" port_wins "<<m.port_gain<<" loose_only "<<m.loose_only<<" separate "<<m.port_separate
        <<" best_kept_paired "<<m.final_merged<<" maxerror "<<m.maxerr<<" sum_tied_gain "<<m.expected_tied
        <<" sum_port_gain "<<m.expected_loose<<'\n';
    return 0;
}
