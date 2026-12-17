// Isolated Q20 topology-only challenger. Original proof arithmetic is not edited.
namespace q20mask_lab {
namespace q=q20mass_lab;
using q::Cells; using q::Edges; using q::Graph; using q::N;
using q::Refuse; using q::Input; using q::Plan; using q::Event; using q::Tag;
using q::need;
constexpr int Bus=6,Lanes=27,Size=12,BusBase=46;
constexpr unsigned Inner=(1u<<11)-1,GateL=1u<<11,GateR=1u<<12;
constexpr unsigned InitialLane=(1u<<9)|GateL;  // closed walls in the local mask
struct End { int lane=-1,pos=-1; };
struct Arc { int lane=-1,bit=-1; };
struct Support {
    std::bitset<Edges> initial_wall;
    std::array<End,Cells> location{};
    std::array<Arc,Edges> arc{};
    std::bitset<Cells> hub;
    std::array<std::array<std::array<std::uint16_t,Size>,Size>,Lanes> minimum{};

    Support(){
        initial_wall.set();
        const auto mark=[&](int r,int c){hub.set(q::cell(r,c));};
        const auto fixed=[&](int a,int b){
            initial_wall.reset(q::edge(a,b));
        };
        for(int r=0;r<N;++r){
            mark(r,6);mark(r,13);
            if(r+1<N){
                fixed(q::cell(r,6),q::cell(r+1,6));
                fixed(q::cell(r,13),q::cell(r+1,13));
            }
        }
        for(int c=6;c<13;++c){mark(0,c);fixed(q::cell(0,c),q::cell(0,c+1));}
        need(hub.count()==BusBase,"shape_hub");
        const auto add_arc=[&](int a,int b,int lane,int bit){
            const int id=q::edge(a,b);
            need(arc[id].lane<0&&initial_wall.test(id),"shape_arc_ownership");
            arc[id]={lane,bit};
            if(!(InitialLane&(1u<<bit)))initial_wall.reset(id);
        };
        for(int lane=0;lane<Lanes;++lane){
            const int r=1+2*(lane/3),zone=lane%3;
            constexpr int starts[]={5,7,14};
            const int c=starts[zone],adjacent=zone==2?13:6,step=zone==0?-1:1;
            std::array<int,Size> lane_cells;
            for(int j=0;j<Size;++j){
                const int u=j<6?q::cell(r,c+step*j):q::cell(r+1,c+step*(11-j));
                lane_cells[j]=u;
                need(!hub.test(u)&&location[u].lane<0,"shape_cell_ownership");
                location[u]={lane,j};
            }
            for(int a=0;a<Size;++a){
                int rep=lane_cells[a];
                for(int b=a;b<Size;++b){
                    rep=std::min(rep,lane_cells[b]);
                    minimum[lane][a][b]=std::uint16_t(rep);
                }
            }
            for(int j=0;j<11;++j)add_arc(lane_cells[j],lane_cells[j+1],lane,j);
            add_arc(q::cell(r,adjacent),lane_cells[0],lane,11);
            add_arc(q::cell(r+1,adjacent),lane_cells[11],lane,12);
        }
        need(Edges-initial_wall.count()==342,"shape_initial_cardinality");
        need(std::count_if(arc.begin(),arc.end(),[](Arc a){return a.lane>=0;})==351,
             "shape_arc_cardinality");
    }
};

struct Piece { int id,cap; };
bool same(Piece a,Piece b) {return a.id==b.id&&a.cap==b.cap;}

int attached(unsigned bits) {
    const unsigned cut=bits&Inner;
    const bool L=!(bits&GateL),R=!(bits&GateR);
    if(!cut)return (L||R)?Size:0;
    const int prefix=1+int(std::countr_zero(cut));
    const int suffix=Size-int(std::bit_width(cut));
    return (L?prefix:0)+(R?suffix:0);
}
struct Delta {
    int tag=0;  // zero is graph-neutral, 1 merge, 2 split
    Event event{};
};
struct Mask {
    const Support& x;
    std::array<unsigned,Lanes> closed={};
    int bus_capacity=BusBase;

    explicit Mask(const Support& a):x(a){
        closed.fill(InitialLane);
        bus_capacity+=Lanes*attached(InitialLane);
    }
    Piece at(int u) const{
        if(x.hub.test(u))return{Bus,bus_capacity};
        const auto e=x.location[u];
        if(e.lane<0)return{u,1};
        const unsigned state=closed[e.lane],cut=state&Inner;
        const unsigned below=(1u<<e.pos)-1,above=cut&~below;
        const int lo=int(std::bit_width(cut&below));
        const int hi=above?int(std::countr_zero(above)):11;
        if((lo==0&&!(state&GateL))||(hi==11&&!(state&GateR)))return{Bus,bus_capacity};
        return{int(x.minimum[e.lane][lo][hi]),hi-lo+1};
    }
    Delta toggle(int u,int v,int t) {
        const int id=q::edge(u,v);
        constexpr int PaddingA=19*N,PaddingB=PaddingA+1;
        const auto e=x.arc[id];
        if(e.lane<0){
            if(id==q::edge(PaddingA,PaddingB))throw Refuse{"shape_padding_off"};
            throw Refuse{"shape_wall_off"};
        }
        const Piece a=at(u),b=at(v);
        unsigned& state=closed[e.lane];
        const bool opening=bool(state&(1u<<e.bit));
        bus_capacity-=attached(state);
        state^=1u<<e.bit;
        bus_capacity+=attached(state);
        need(BusBase<=bus_capacity&&bus_capacity<=BusBase+Lanes*Size,"mask_bus_cap_range");
        const Piece A=at(u),B=at(v);
        if(opening) {
            need(same(A,B),"mask_open_post_connected");
            if(a.id==b.id){
                need(same(a,A)&&same(b,B),"mask_neutral_open_delta");
                return{};
            }
            need(A.cap==a.cap+b.cap,"mask_join_mass");
            return{1,{Tag::Join,a.id,b.id,A.id,A.cap,0,t}};
        }
        need(same(a,b),"mask_close_pre_connected");
        if(A.id==B.id){
            need(same(a,A)&&same(b,B),"mask_neutral_close_delta");
            return{};
        }
        need(a.cap==A.cap+B.cap,"mask_split_mass");
        return{2,{Tag::Split,a.id,A.id,B.id,A.cap,B.cap,t}};
    }
    std::array<int,Cells> capacities() const {
        std::array<int,Cells> a{};
        for(int u=0;u<Cells;++u){
            const auto p=at(u);
            if(a[p.id])need(a[p.id]==p.cap,"mask_duplicate_size");
            a[p.id]=p.cap;
        }
        return a;
    }
};

struct Diagnostic {
    int checked=0;
    int neutral_open=0,neutral_close=0,joins=0,splits=0;
    int initial_bus=0,largest_bus=0;
};

void agree_all(const Graph& full,const Mask& f,Diagnostic& d) {
    const auto cap=f.capacities();
    need(full.cap==cap,"bfs_all_capacity");
    for(int u=0;u<Cells;++u){
        const auto a=f.at(u);
        need(a.id==full.rep[u]&&a.cap==full.cap[full.rep[u]],"bfs_all_cell_mapping");
    }
    ++d.checked;
}

Plan plan_mask(std::string_view raw,const Input& in,Diagnostic* audit=nullptr) {
    const Support shape;
    Mask f(shape);
    Plan p;p.ev.reserve(in.t);
    std::istringstream s{std::string(raw)};
    std::optional<Graph> full;
    if(audit)full.emplace();
    for(int i=0;i<Edges;++i){
        const int x=q::number(s,"wall_token");
        need(x==0||x==1,"wall_bit");
        need(x==int(shape.initial_wall.test(i)),"shape_initial_mismatch");
        if(full)full->wall.set(i,x==1);
    }
    if(full) {
        full->bfs();
        audit->initial_bus=audit->largest_bus=f.bus_capacity;
        agree_all(*full,f,*audit);
    }
    for(;;){
        s>>std::ws;
        if(s.peek()==std::char_traits<char>::eof())break;
        const int op=q::number(s,"operation_token");
        need(++p.O<=in.t,"operation_cap");
        const int u=q::read_cell(s);
        const Piece a=f.at(u);
        if(op==1) {
            const int color=q::number(s,"tube");
            need(0<=color&&color<in.k,"tube_domain");
            const auto x=shape.location[u];
            need(u==Bus||(x.lane>=0&&x.pos==0),"shape_pour_off");
            need(u==Bus||a.id!=Bus,"shape_head_to_bus");
            p.ev.push_back({Tag::Pour,a.id,color,a.cap,0,0,p.O});
        }else if(op==2){
            need(u==Bus,"shape_serve_off");
            p.ev.push_back({Tag::Serve,a.id,0,0,0,0,p.O});
        }else if(op==4){
            const int v=q::read_cell(s);
            const int id=q::edge(u,v);
            const auto z=f.toggle(u,v,p.O);
            if(z.tag)p.ev.push_back(z.event);
            if(full){
                if(z.tag==1)++audit->joins;
                else if(z.tag==2)++audit->splits;
                else if(full->wall.test(id))++audit->neutral_open;
                else ++audit->neutral_close;
                full->wall.flip(id);
                full->bfs();
            }
        }else {
            throw Refuse{"discard_or_unknown"};
        }
        if(full){
            audit->largest_bus=std::max(audit->largest_bus,f.bus_capacity);
            agree_all(*full,f,*audit);
        }
    }
    need(s.eof(),"output_trailing");
    p.final_cap=f.capacities();
    return p;
}

void agree_plan(const Plan& a,const Plan& b) {
    need(a.O==b.O&&a.final_cap==b.final_cap&&a.ev.size()==b.ev.size(),"bfs_plan_scope");
    for(std::size_t j=0;j<a.ev.size();++j) {
        const auto& x=a.ev[j];const auto& y=b.ev[j];
        need(std::tie(x.op,x.a,x.b,x.c,x.n1,x.n2,x.t)==std::tie(y.op,y.a,y.b,y.c,y.n1,y.n2,y.t),
             "bfs_plan_event");
    }
}
} // namespace q20mask_lab
