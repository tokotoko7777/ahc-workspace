// Fixed synthetic timing protocol only. Not an AHC solver or official scorer.
#include <time.h>
#if defined(__linux__)
#include <sched.h>
#endif
namespace q20speed_lab {
namespace q=q20mass_lab;
namespace m=q20mask_lab;
namespace physics=q20pool;
using q::Input;
using q::Plan;
using q::Event;
using q::Tag;
using q::need;
using m::Piece;
using m::Delta;
using Clock=std::chrono::steady_clock;
using U=std::uint64_t;
constexpr int CPU=6, Blocks=4;
enum class Arm { A, B };
enum class Phase { Construction, Connectivity, Pipeline };

void pinned() {
#if defined(__linux__)
    cpu_set_t mask;
    CPU_ZERO(&mask);
    need(sched_getaffinity(0,sizeof(mask),&mask)==0&&CPU_COUNT(&mask)==1&&CPU_ISSET(CPU,&mask)
         &&sched_getcpu()==CPU,"expected_only_cpu6");
#else
    need(false,"explicit_linux_affinity_required");
#endif
}
struct Digest {
    U h=14695981039346656037ULL;
    void add(U x) {
        for(unsigned j=0;j<8;++j){h^=(x>>(8*j))&255ULL;h*=1099511628211ULL;}
    }
};
U bytedigest(std::string_view b) {
    U q=14695981039346656037ULL;
    for(unsigned char c:b){q^=c;q*=1099511628211ULL;}
    return q;
}
void optimizer_barrier(const void* x) {
    asm volatile("" : : "g"(x) : "memory");
}

struct Command { int op,u,b; };
struct Tape {
    std::bitset<q::Edges> wall;std::vector<Command> ops;int W=0;
};
Tape common_parse(std::string_view raw,const Input& input) {
    Tape t;std::istringstream s{std::string(raw)};
    for(int r=0;r<q::Edges;++r){
        const int v=q::number(s,"wall_token");
        need(v==0||v==1,"wall_bit");t.wall.set(r,v==1);
    }
    for(;;){
        s>>std::ws;
        if(s.peek()==std::char_traits<char>::eof())break;
        const int op=q::number(s,"operation_token"),u=q::read_cell(s);
        need(t.ops.size()<std::size_t(input.t),"operation_cap");
        if(op==1){
            const int c=q::number(s,"tube");
            need(0<=c&&c<input.k,"tube_domain");t.ops.push_back({1,u,c});
        }else if(op==2){t.ops.push_back({2,u,-1});}
        else if(op==4){
            const int v=q::read_cell(s);(void)q::edge(u,v);
            t.ops.push_back({4,u,v});++t.W;
        }else need(false,"discard_or_unknown");
    }
    need(s.eof(),"output_trailing");
    return t;
}

struct AState {
    q::Graph g;
    explicit AState(const Tape& raw) {g.wall=raw.wall;g.bfs();}
    Piece at(int u) const {const int a=g.rep[u];return{a,g.cap[a]};}
    Delta toggle(int u,int v,int t) {
        const int a=g.rep[u],b=g.rep[v];
        const int prev=g.cap[a]+(a==b?0:g.cap[b]);
        g.wall.flip(q::edge(u,v));
        g.bfs();
        const int l=g.rep[u],r=g.rep[v];
        if(a!=b&&l==r){
            need(g.cap[l]==prev,"bfs_merge_capacity");
            return{1,{Tag::Join,a,b,l,prev,0,t}};
        }
        if(a==b&&l!=r){
            need(g.cap[l]+g.cap[r]==prev,"bfs_split_capacity");
            return{2,{Tag::Split,a,l,r,g.cap[l],g.cap[r],t}};
        }
        return{};
    }
    std::array<int,q::Cells> capacities() const {return g.cap;}
};
struct BState {
    m::Support shape;
    m::Mask g;
    explicit BState(const Tape& t):g(shape) {need(shape.initial_wall==t.wall,"shape_initial_mismatch");}
    Piece at(int u) const {return g.at(u);}
    Delta toggle(int u,int v,int t) {return g.toggle(u,v,t);}
    std::array<int,q::Cells> capacities() const {return g.capacities();}
};
template<class T>
void topology(T& t,const Tape& x,Plan& plan) {
    plan.O=0;plan.ev.clear();
    for(const auto cmd:x.ops){
        const int n=++plan.O;
        if(cmd.op==1){
            const auto r=t.at(cmd.u);
            plan.ev.push_back({Tag::Pour,r.id,cmd.b,r.cap,0,0,n});
        }else if(cmd.op==2){
            const auto r=t.at(cmd.u);
            plan.ev.push_back({Tag::Serve,r.id,0,0,0,0,n});
        }else{
            const auto r=t.toggle(cmd.u,cmd.b,n);
            if(r.tag)plan.ev.push_back(r.event);
        }
    }
    plan.final_cap=t.capacities();
}

struct Report { q::Ideal ideal;q::Machine parsed,both; };
[[gnu::noipa]] Report prove(const Plan& p,const Input& in) {
    Report z{q::integer_proof(p,in),q::machine_proof(p,in,false),q::machine_proof(p,in,true)};
    need(z.ideal.H==z.parsed.H&&z.ideal.H==z.both.H&&z.ideal.V==z.parsed.V&&z.ideal.V==z.both.V,
         "independent_counts");
    return z;
}
void compare_proof(const Report& a,const Report& b) {
    need(a.ideal.O==b.ideal.O&&a.ideal.V==b.ideal.V&&a.ideal.H==b.ideal.H&&
         m::range(a.ideal.score,b.ideal.score),"baseline_integer");
    m::unchanged_machine(a.parsed,b.parsed);
    m::unchanged_machine(a.both,b.both);
}
U plan_hash(const Plan& p) {
    Digest d;d.add(p.O);d.add(p.ev.size());
    for(const auto& a:p.ev){
        d.add(unsigned(a.op));d.add(a.a);d.add(a.b);d.add(a.c);d.add(a.n1);d.add(a.n2);d.add(a.t);
    }
    for(int a:p.final_cap)d.add(a);
    return d.h;
}
U proof_hash(const Plan& p,const Report& r) {
    Digest d;d.add(plan_hash(p));d.add(r.ideal.V);d.add(r.ideal.H);
    d.add(r.ideal.score.lo);d.add(r.ideal.score.hi);
    for(const auto* a:{&r.parsed,&r.both}){
        d.add(a->score.lo);d.add(a->score.hi);
        d.add(q::bits(a->scaled.l));d.add(q::bits(a->scaled.h));
        d.add(a->tick40);d.add(q::bits(a->v40));d.add(a->second);
        for(const auto& w:a->second_colour){d.add(q::bits(w.l));d.add(q::bits(w.h));}
    }
    return d.h;
}
template<class S>
U initial_hash(const S& g,const q::Graph& reference) {
    const auto caps=g.capacities();
    need(caps==reference.cap,"construction_capacity");
    Digest d;
    for(int x=0;x<q::Cells;++x){
        const auto q0=g.at(x);
        need(q0.id==reference.rep[x]&&q0.cap==reference.cap[q0.id],"construction_mapping");
        d.add(q0.id);d.add(q0.cap);
    }
    return d.h;
}

struct Fixture {
    std::string_view id;
    const Input in;
    const std::string bytes;
    const Tape wire;
    Plan plan;
    Report report;
    q::Graph initial;
    std::array<U,3> expected{};
    Fixture(std::string_view name,Input i,std::string r)
        :id(name),in(std::move(i)),bytes(std::move(r)),wire(common_parse(bytes,in)),
         plan(q::read_board(bytes,in)),report(prove(plan,in)){
        initial.wall=wire.wall;initial.bfs();
        m::Diagnostic d;
        const Plan t=m::plan_mask(bytes,in,&d);
        m::agree_plan(plan,t);
        need(d.checked==int(wire.ops.size())+1&&plan.O==int(wire.ops.size()),"fixture_preflight");
        compare_proof(report,prove(t,in));
        expected={initial_hash(AState(wire),initial),plan_hash(plan),proof_hash(plan,report)};
    }
};
struct RecipeFixture { Input in;std::vector<physics::Recipe> tape; };
RecipeFixture artificial() {
    Input in;
    in.k=7;in.h=1000;in.t=16000;in.d=120;
    in.paints={{{20000,30000,40000}},{{55000,20000,35000}},{{25000,65000,25000}},
               {{65000,45000,15000}},{{35000,25000,70000}},{{70000,65000,50000}},
               {{45000,50000,30000}}};
    std::vector<physics::Recipe> tape;tape.reserve(in.h);
    for(int j=0;j<in.h;++j){
        physics::Recipe r;
        if(j>=192||j%8==0) r=physics::pure((2*j+1)%in.k,20);
        else {
            constexpr int arities[]={2,3,4,4};
            constexpr int ids[]={0,1,3,5};
            constexpr int weights[4][4]={{11,9,0,0},{5,7,8,0},{1,3,7,9},{9,4,6,1}};
            const int type=j%4;
            r.n=arities[type];
            for(int u=0;u<r.n;++u){r.k[u]=(2*j+1+ids[u])%in.k;r.w[u]=weights[type][u];}
            for(int a=0;a<r.n;++a)for(int b=a+1;b<r.n;++b)if(r.k[a]>r.k[b]){
                std::swap(r.k[a],r.k[b]);std::swap(r.w[a],r.w[b]);
            }
            physics::valid(r,in.k,20);
        }
        q::Pig a;
        const int offset[]={1200,-800,400};
        for(int u=0;u<3;++u){
            int z=0;
            for(int i=0;i<r.n;++i)z+=r.w[i]*in.paints[r.k[i]].c[u];
            need(z%20==0,"artificial_target_grid");
            a.c[u]=z/20+offset[u];
            need(0<=a.c[u]&&a.c[u]<=100000,"artificial_target_range");
        }
        in.targets.push_back(a);
        tape.push_back(r);
    }
    return{std::move(in),std::move(tape)};
}
} // namespace q20speed_lab
