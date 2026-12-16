// Conditioning in quantile space: i.i.d. truncated-exponential weights become
// uniforms. A certified global maximum is Beta(remaining,1) times the cap.
// Once the shared prefix is removed, each unremoved half is again independent,
// subject to its known within-half comparisons and the common cap.
namespace pre25 {
struct Merge {
    vector<int> top;
    array<int,2> offset{};
    vector<cert::Evidence> info;
};
Merge merge_peaks(const vector<forest025::TournamentData>& forest,forest025::RankGraph& graph,
                 Scale& scale,int cap){
    assert(forest.size()==2);
    Merge r;
    auto head=[&](int g){const auto& t=forest[g];int o=r.offset[g];
        return o<int(t.best.size())?t.best[o]:o==int(t.best.size())?t.root:-1;};
    while(cap>0&&scale.queries>0){
        const int x=head(0),y=head(1);
        if(x<0||y<0)break;
        int s=graph.cmp(x,y,[&](int a,int b){
            int sg=scale.single(a,b);++count.physical;--cap;
            r.info.push_back({Set::one(a),Set::one(b),sg});
            return sg;
        });
        int g=(s<0);r.top.push_back(g?y:x);++r.offset[g];
        if(!s)++count.proof; // equals are retained as equal edges, not fake strict rank.
    }
    return r;
}
void conditional(const vector<forest025::TournamentData>& forest,const Merge& merge,
                 Moments& m,int d,int samples){
    const int n=m.n;
    const double F=-expm1(-double(n)/d);
    array<double,100> V{},Z{},pos{};
    array<array<double,100>,100> sum{};
    array<int,100> dad{};
    for(const auto& tr:forest)for(int x:tr.frontier)for(int y:tr.child[x])dad[y]=x;
    mt19937 r(3172931);
    auto uniform=[&]{return (double(r())+.5)/4294967296.;};
    auto quantile=[&](double z){return -log1p(-F*z);};
    array<double,100> inv{};
    for(const auto& tr:forest)for(int x:tr.frontier)inv[x]=1./tr.population[x];
    for(int it=0;it<samples;++it){
        int remN=n;double common=1.;
        for(int x:merge.top){common*=pow(uniform(),1./remN--);V[x]=quantile(common);}
        // If a root was the last emitted item its children (not their parent)
        // form separate subtrees below common. At most one root was emitted.
        for(int g=0;g<int(forest.size());++g){
            const auto& tr=forest[g];const int skip=merge.offset[g];
            double cap=common;
            for(int j=skip;j<int(tr.best.size());++j){
                cap*=pow(uniform(),1./(tr.n-j));V[tr.best[j]]=quantile(cap);
            }
            for(int x:tr.frontier){
                if(x==tr.root&&skip>int(tr.best.size())){pos[x]=common;continue;}
                const double top=x==tr.root?cap:pos[dad[x]];
                pos[x]=top*pow(uniform(),inv[x]);
                V[x]=quantile(pos[x]);
            }
        }
        for(int i=0;i<n;++i){Z[i]+=V[i];for(int j=0;j<n;++j)sum[i][j]+=V[i]*V[j];}
    }
    for(int i=0;i<n;++i)m.mean[i]=Z[i]/samples;
    for(int i=0;i<n;++i)for(int j=0;j<n;++j){
        const double z=sum[i][j]/samples-m.mean[i]*m.mean[j];
        m.C[i][j]=z+(i==j?.000001:0.);
    }
}
}
