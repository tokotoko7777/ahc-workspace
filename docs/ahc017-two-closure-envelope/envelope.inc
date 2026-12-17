
namespace envelope17 {
using I64 = std::int64_t;
struct Detail {
    int queries=0, certified=0, none=0, skip=0, impossible=0, changed=0, inspected=0, scanned=0, fallback=0;
    int single_calls=0, single_touches=0, pair_calls=0, pair_touches=0, lower_only=0;
    I64 single_ns=0, direct_ns=0, envelope_ns=0;
};
struct View {
    const Tree& t;
    const sparse17::Patch& p;
    int distance(int v)const{return p.active?p.get(v):t.dist[v];}
    int parent(int v)const{return p.active?p.parent(v):t.parent[v];}
    std::span<const int> changed()const{return {p.changed_ids,std::size_t(p.count)};}
};
struct Cost {
    I64 total=0;
    bool connected=true, certified=false;
};
static int child(const Graph& g,const Tree& t,int e){
    const auto a=g.e[e];
    return t.parent[a.a]==e?a.a:t.parent[a.b]==e?a.b:-1;
}
struct SingleBank {
    std::vector<sparse17::Patch> p;
    std::vector<int> codes;
    explicit SingleBank(int n):p(n),codes(n,-1){}
};
struct Kernel {
    ahc::tight_envelope<MAXV> cert;
    ::Patch dense;
    UpdateStats work_count{};
    Detail stats;
    void single(Distances& sys,Tree const& t,std::vector<int>& x,int day,int id,sparse17::Patch& out) {
        assert(x[id]!=day);
        const int d=x[id];
        x[id]=day;
        sparse17::run_patch(sys,t,day,-1,id,out,work_count);
        x[id]=d;
        ++stats.single_calls;
        stats.single_touches+=out.count;
    }
    Cost evaluate(Distances& sys,const Tree& t,std::vector<int>& x,int day,
                  int a,int b,const sparse17::Patch& pa,const sparse17::Patch& pb,int mode=1){
        assert(a!=b&&x[a]!=day&&x[b]!=day);
        ++stats.queries;
        if(!pa.ok||!pb.ok){++stats.impossible;return {0,false,true};}
        const auto& g=sys.g;
        const int ca=child(g,t,a),cb=child(g,t,b);
        if(mode){
            // If an edge wasn't in the old tree and isn't in any parent of
            // the other singleton tree, the other singleton tree survives.
            if(ca<0&&(!pb.active||(pb.parent(g.e[a].a)!=a&&pb.parent(g.e[a].b)!=a))){
                ++stats.skip;++stats.certified;
                return {pb.sum,true,true};
            }
            if(cb<0&&(!pa.active||(pa.parent(g.e[b].a)!=b&&pa.parent(g.e[b].b)!=b))){
                ++stats.skip;++stats.certified;
                return {pa.sum,true,true};
            }
            auto old=[&](int v){return t.dist[v];};
            auto parent=[&](int v){return t.parent[v];};
            auto children=[&](int v,auto visit){
                for(int j=g.off[v];j<g.off[v+1];++j)if(t.parent[g.adj[j].to]==g.adj[j].id)visit(g.adj[j].to);
            };
            auto edge=[&](int v,int id){
                const auto a=g.e[id];return std::pair{a.a^a.b^v,a.w};
            };
            auto adj=[&](int v,auto visit){
                for(int j=g.off[v];j<g.off[v+1];++j){const auto z=g.adj[j];visit(z.to,z.w,z.id);}
            };
            auto open=[&](int e){return e!=a&&e!=b&&x[e]!=day;};
            const std::array<int,2> removed{ca,cb};
            auto plan=cert.prove(t.source,t.sum,old,parent,View{t,pa},View{t,pb},removed,children,edge,adj,open);
            stats.changed+=plan.affected;stats.inspected+=plan.proof_vertices;stats.scanned+=plan.scanned_edges;
            if(plan.exact){++stats.certified;return {plan.lower_sum,true,true};}
        }
        ++stats.fallback;
        const int closed[2]{a,b},orig1=x[a],orig2=x[b];
        x[a]=x[b]=day;
        int pops=work_count.pops;
        bundle17::update(sys,t,day,nullptr,0,closed,2,dense,work_count);
        stats.pair_touches+=work_count.pops-pops;
        ++stats.pair_calls;
        x[a]=orig1;x[b]=orig2;
        return {dense.sum,dense.connected,false};
    }
};
}
