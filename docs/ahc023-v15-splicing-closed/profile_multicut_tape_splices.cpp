#pragma GCC optimize("O3")
#define main hidden_single_separator_driver_main
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#include "profile_separator_tape_splices.cpp"
#pragma GCC diagnostic pop
#undef main
#include "calendar_terminal_backbone.hpp"
#include "calendar_cut_repair.hpp"

using RootRepair=calendar_cut_repair::Repair<N>;
struct Cut { Bits region; int edges=0,small=0,source=0,tier=0; };
using PhaseSet=array<Bits,Q>;

static vector<Cut> choose_cuts(const Graph& g,int h,int w){
    const int root=h*w;
    constexpr int tier[5]={20,35,50,65,80};
    auto make=[&](const Bits& area,int source,int t)->Cut{
        Bits v=area;
        if(v[0]) for(int j=0;j<root;++j)v.flip(j);
        assert(!v[root]);
        int e=0;
        for(int j=0;j<root;++j)if(v[j])for(int k:g[j])if(k!=root&&!v[k])++e;
        const int a=int(v.count());
        return {v,e,min(a,root-a),source,t};
    };
    auto preferable=[](const Cut& a,const Cut& b){
        // First equalize cut size; then prefer fewer boundary edges per cell
        // so narrow grid passages are not washed out by an axis-only prior.
        return tuple(a.edges*b.small,a.edges,-a.small,a.source)<
               tuple(b.edges*a.small,b.edges,-b.small,b.source);
    };
    vector<Cut> cuts;
    auto append=[&](const Cut& c){
        if(c.small<6||c.edges<2)return;
        for(const auto& d:cuts)if(c.region==d.region)return;
        cuts.push_back(c);
    };
    for(int axis=0;axis<2;++axis)for(int a:tier){
        const int range=axis?w:h;
        const int until=clamp((range*a+50)/100,1,max(1,range-1));
        Bits area;
        for(int j=0;j<root;++j)if((axis?j%w:j/w)<until)area[j]=true;
        append(make(area,axis,a));
    }
    if(root<20)return cuts;
    const array<int,5> landmarks={0,w-1,root-w,root-1,root};
    for(int z=0;z<5;++z){
        const int start=landmarks[z];
        int dist[N],v[N],q[N],len=1;
        fill_n(dist,root+1,-1);q[0]=start;dist[start]=0;
        for(int i=0;i<len;++i)for(int u:g[q[i]])if(dist[u]<0)dist[u]=dist[q[i]]+1,q[len++]=u;
        assert(len==root+1);
        iota(v,v+root,0);
        sort(v,v+root,[&](int a,int b){return pair(dist[a],a)<pair(dist[b],b);});
        array<optional<Cut>,5> chosen;
        Bits area;
        for(int a=1;a<root;++a){
            area[v[a-1]]=true;
            // Only take complete distance levels, not coordinate-order
            // artifacts inside a BFS frontier.
            if(dist[v[a-1]]==dist[v[a]])continue;
            for(int k=0;k<5;++k){
                if(abs(100*a-tier[k]*root)>8*root)continue;
                const Cut c=make(area,2+z,tier[k]);
                if(c.small<6||c.edges<2)continue;
                if(!chosen[k]||preferable(c,*chosen[k]))chosen[k]=c;
            }
        }
        for(const auto& c:chosen)if(c)append(*c);
    }
    return cuts;
}

static PhaseSet calendarToPhase(const Dates& open,int n,int t){
    PhaseSet phase{};
    for(int v=0;v<=n;++v)for(int q=1;q<=t+1;++q)if(open[v]&bit(q))phase[q][v]=true;
    return phase;
}
struct Mixer {
    const Graph& g; const PhaseSet& upper; int t,n;
    // All vertices must be reconnected as requested. The caller discards
    // over-budget requests; "capped" does not mean impossible.
    struct Receipt{bool success=false;int additions=0,early_date=0,bridges=0;};
    Receipt mix(const PhaseSet& a,const PhaseSet& b,const Bits& area,Dates& result,int dayCap,int calendarCap)const{
        Receipt r;
        result.fill(bit(1)|bit(t+1));
        for(int q=2;q<=t;++q){
            Bits target=(a[q]&~area)|(b[q]&area);
            assert(target[n]&&(target&upper[q])==target);
            const auto fixed=RootRepair::patch(g,target,upper[q],n,dayCap);
            r.additions+=fixed.added;r.bridges+=fixed.bridges;
            if(!fixed.feasible||r.additions>calendarCap){r.early_date=q;return r;}
            assert(RootRepair::reachable(g,target,n)==target);
            for(size_t v=target._Find_first();v<=size_t(n);v=target._Find_next(v))result[v]|=bit(q);
        }
        r.success=true;return r;
    }
};
struct Stats {
    int strict=0,legal=0,stop=0,positive=0,strong=0,opening=0,bridges=0,maxgain=0;
    int fake=0,largestOverclaim=0;long long totalOverclaim=0;
    void print(ostream& p,int k)const{
        p<<" strict"<<k<<'='<<strict<<" legal"<<k<<'='<<legal<<" cap"<<k<<'='<<stop
         <<" positive"<<k<<'='<<positive<<" strong"<<k<<'='<<strong<<" open"<<k<<'='<<opening
         <<" bridges"<<k<<'='<<bridges<<" mode_gain"<<k<<'='<<maxgain
         <<" false_stock_win"<<k<<'='<<fake<<" duplicate_stock_sum"<<k<<'='<<totalOverclaim
         <<" duplicate_stock_max"<<k<<'='<<largestOverclaim;
    }
};
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    if(argc!=4)return 2;
    int t,h,w,entrance;
    if(!(cin>>t>>h>>w>>entrance)||t<2||t+1>=Q||h<2||w<2||h*w>=N)return 2;
    const int n=h*w;entrance*=w;
    vector<vector<int>> g(n);
    auto add=[&](int a,int b){g[a].push_back(b);g[b].push_back(a);};
    for(int i=0;i+1<h;++i){
        string line;cin>>line;if(int(line.size())!=w)return 2;
        for(int j=0;j<w;++j)if(line[j]=='0')add(i*w+j,(i+1)*w+j);
    }
    for(int i=0;i<h;++i){
        string line;cin>>line;if(int(line.size())!=w-1)return 2;
        for(int j=0;j+1<w;++j)if(line[j]=='0')add(i*w+j,i*w+j+1);
    }
    int k;if(!(cin>>k)||k<0)return 2;
    vector<Crop> stock(k);for(auto& a:stock)cin>>a.s>>a.d;
    Inspect eval(stock,h,w,t);
    array<Project,2> base;array<Dates,2> slim;
    array<array<PhaseSet,2>,2> phase;
    int exact[2]{},full[2]{},light[2]{};
    for(int i=0;i<2;++i){
        ifstream f(argv[i+1]);int m;if(!(f>>m)||m<0||m>k)return 2;
        vector<Event> tape;
        for(int z=0;z<m;++z){
            int j,r,c,p;if(!(f>>j>>r>>c>>p)||j<1||j>k||r<0||r>=h||c<0||c>=w)return 2;
            tape.push_back({j-1,r*w+c,p});exact[i]+=stock[j-1].d-stock[j-1].s+1;
        }
        if(!base[i].construct(g,n,entrance,t,stock,tape))return 3;
        Backbone<N,Q> skeleton;skeleton.reduce(base[i],stock,tape,2);
        slim[i]=skeleton.day;
        full[i]=eval.score(base[i].day);light[i]=eval.score(slim[i]);
        assert(full[i]>=exact[i]&&light[i]>=exact[i]);
        phase[0][i]=base[i].open;phase[1][i]=calendarToPhase(slim[i],n,t);
    }
    PhaseSet universe{};
    for(int q=1;q<=t+1;++q)universe[q]=phase[0][0][q]|phase[0][1][q];
    const Mixer model{base[0].adj,universe,t,n};
    const auto cuts=choose_cuts(base[0].adj,h,w);
    const int fullAnchor=full[1]>full[0]?1:0,lightAnchor=light[1]>light[0]?1:0;
    const int control=max(full[fullAnchor],light[lightAnchor]);
    const Dates anchor=light[lightAnchor]>full[fullAnchor]?slim[lightAnchor]:base[fullAnchor].day;
    Dates strict=anchor,repair=anchor,trial;
    int scoreStrict=control,scoreRepair=control,bestFields=0,bestEdges=0,bestMode=-1,bestDirection=-1,bestAdded=0,bestSource=-1,bestTier=0;
    Stats counts[2];
    for(int mode=0;mode<2;++mode){
        const int own=mode?light[lightAnchor]:full[fullAnchor];
        for(int i=0;i<int(cuts.size());++i)for(int dst=0;dst<2;++dst){
            const auto& cut=cuts[i];
            auto receipt=model.mix(phase[mode][dst],phase[mode][1-dst],cut.region,trial,24,6*t);
            if(!receipt.success){++counts[mode].stop;continue;}
            ++counts[mode].legal;counts[mode].strict+=(receipt.additions==0);
            counts[mode].opening+=receipt.additions;counts[mode].bridges+=receipt.bridges;
            const int ans=eval.score(trial);
            // A deliberately infeasible relaxation: give both regions their
            // own complete crop stock. Compare it with one shared crop stock
            // on exactly the same already-connected geometry.
            Dates inside{},outside{};
            for(int v=0;v<n;++v)(cut.region[v]?inside:outside)[v]=trial[v];
            const int independent=eval.score(inside)+eval.score(outside);
            assert(independent>=ans);
            counts[mode].fake+=(independent>control&&ans<=control);
            counts[mode].totalOverclaim+=independent-ans;
            counts[mode].largestOverclaim=max(counts[mode].largestOverclaim,independent-ans);
            counts[mode].positive+=(ans>own);counts[mode].strong+=(ans>control);
            counts[mode].maxgain=max(counts[mode].maxgain,ans-control);
            if(receipt.additions==0&&ans>scoreStrict)scoreStrict=ans,strict=trial;
            if(ans>scoreRepair){
                scoreRepair=ans;repair=trial;
                bestFields=cut.region.count();bestEdges=cut.edges;bestMode=mode;bestDirection=dst;bestAdded=receipt.additions;
                bestSource=cut.source;bestTier=cut.tier;
            }
        }
    }
    const string dir(argv[3]);
    eval.file(dir+"/projection.txt",base[fullAnchor].day,full[fullAnchor]);
    eval.file(dir+"/skeleton.txt",slim[lightAnchor],light[lightAnchor]);
    eval.file(dir+"/strict.txt",strict,scoreStrict);
    eval.file(dir+"/repair.txt",repair,scoreRepair);
    cerr<<"old0="<<exact[0]<<" old1="<<exact[1]<<" projection0="<<full[0]<<" projection1="<<full[1]
        <<" skeleton0="<<light[0]<<" skeleton1="<<light[1]<<" cut_count="<<cuts.size();
    for(int i=0;i<2;++i)counts[i].print(cerr,i);
    cerr<<" strict="<<scoreStrict<<" repair="<<scoreRepair<<" best_fields="<<bestFields<<" best_ports="<<bestEdges
        <<" best_geometry="<<bestMode<<" best_direction="<<bestDirection<<" best_openings="<<bestAdded
        <<" best_source="<<bestSource<<" best_area_tier="<<bestTier<<'\n';
}
