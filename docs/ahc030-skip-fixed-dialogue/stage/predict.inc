// Exact count of existing MITM recursion nodes with no clock break, capped at
// the bound+1 it would report on exhaustion. Supports and actual placement
// multiplicities are intentionally irrelevant to control-flow.
namespace predict30 {
using factor30::Graph;
using factor30::Limits;
struct Report {
    uint64_t nodes=0,work=0;
    int volume=1,reason=0;
    bool known=false;
};
static Report nodes(const Graph& g,uint64_t legacy_cap,Limits naive) {
    struct Cell{int k=-1,need=0,base=0;bool flip=false;};
    const int m=g.variables(),c=g.c.size();
    vector<Cell> cells(c);
    Report r;
    auto spend=[&](uint64_t n) {
        r.work+=n;
        if(r.work>naive.work||((r.work&63)<n&&Clock::now()>=naive.until)){r.reason=1;return false;}
        return true;
    };
    const auto saturate=[&](uint64_t v){return min(v,legacy_cap+1);};
    int dim=1,nd=0;
    __uint128_t pad=0,guard=0;
    for(int j=0;j<c;++j){
        const int t=g.c[j].target,d=g.c[j].adj.size();
        const bool fl=t*2>d;
        const int z=fl?d-t:t;
        cells[j]={-1,z,0,fl};
        if(z>0){
            if(nd>=18||dim>int(naive.cut)/(z+1)){r.reason=2;r.volume=dim;return r;}
            cells[j].k=nd;cells[j].base=dim;dim*=z+1;
            guard|=__uint128_t(64)<<(7*nd);pad|=__uint128_t(63-z)<<(7*nd);
            ++nd;
        }
    }
    r.volume=dim;
    struct Atom{int d;__uint128_t b;};
    vector<vector<Atom>> atoms(m);
    vector<vector<int>> lower(m,vector<int>(c)),upper(m,vector<int>(c));
    vector<int> allLow(c),allHigh(c);
    for(int i=0;i<m;++i){
        const auto& f=g.v[i];
        for(int e:f.adj)lower[i][g.e[e].c]=1;
        for(const auto& a:f.atoms){
            bool pass=true;int rank=0;__uint128_t bits=0;
            for(int e:f.adj){
                const int j=g.e[e].c;const auto x=cells[j];
                const int k=int(a.key[j])^x.flip;
                lower[i][j]&=k;upper[i][j]|=k;
                if(k){
                    if(x.k<0)pass=false;
                    else {rank+=x.base;bits|=__uint128_t(1)<<(7*x.k);}
                }
            }
            if(pass)atoms[i].push_back({rank,bits});
            if(!spend(f.adj.size()+1))return r;
        }
        for(int j=0;j<c;++j){allLow[j]+=lower[i][j];allHigh[j]+=upper[i][j];}
    }
    vector<__uint128_t> packed(dim);
    for(const auto& f:cells)if(f.k>=0){
        for(int q=0;q<dim;++q)packed[q]|=__uint128_t(q/f.base%(f.need+1))<<(7*f.k);
        if(!spend(dim/4+1))return r;
    }
    vector<int> order(m);iota(order.begin(),order.end(),0);
    stable_sort(order.begin(),order.end(),[&](int i,int j){return g.v[i].atoms.size()>g.v[j].atoms.size();});
    vector<int> group[2];double cost[2]{};
    for(int x:order){int k=cost[1]<cost[0];group[k].push_back(x);cost[k]+=log(g.v[x].atoms.size()+.5);}
    for(const auto& half:group){
        r.nodes=saturate(r.nodes+1);if(r.nodes>legacy_cap){r.known=true;return r;}
        auto lo=allLow,hi=allHigh;
        bool initial=true;
        for(int j=0;j<c;++j)initial&=lo[j]<=cells[j].need&&cells[j].need<=hi[j];
        if(!initial)continue;
        vector<uint64_t> cur(dim),next(dim);
        vector<int> active{0},used;
        cur[0]=1;
        uint64_t total=1;
        for(int i:half){
            // The old recursion increments the counter before its feasibility test.
            r.nodes=saturate(r.nodes+total*g.v[i].atoms.size());
            if(r.nodes>legacy_cap){r.known=true;return r;}
            __uint128_t highPad=0,lowPad=0;
            bool possible=true;
            for(int j=0;j<c;++j){
                lo[j]-=lower[i][j];hi[j]-=upper[i][j];
                const auto q=cells[j];
                const int a=max(0,q.need-hi[j]),b=min(q.need,q.need-lo[j]);
                if(a>b){possible=false;continue;}
                if(q.k<0){if(a>0||b<0)possible=false;continue;}
                highPad|=__uint128_t(63-b)<<(7*q.k);
                lowPad|=__uint128_t(64-a)<<(7*q.k);
            }
            if(!possible)break;
            total=0;used.clear();
            for(int j:active){
                const auto n=cur[j];
                const auto h=packed[j]+pad;
                for(const auto& a:atoms[i]){
                    if((h+a.b)&guard)continue;
                    const int k=j+a.d;const auto bits=packed[k];
                    if(((bits+highPad)&guard)||((bits+lowPad)&guard)!=guard)continue;
                    if(!next[k])used.push_back(k);
                    next[k]=saturate(next[k]+n);total=saturate(total+n);
                }
                if(!spend(atoms[i].size()+1))return r;
                cur[j]=0;
            }
            if(!spend(c+1))return r;
            swap(active,used);swap(cur,next);
            if(!total)break;
        }
    }
    r.known=true;
    return r;
}
}
