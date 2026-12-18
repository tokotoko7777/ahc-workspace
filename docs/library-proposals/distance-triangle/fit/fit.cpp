#define AHC045_UNIT
#include "source.cpp"
#include <numeric>
struct Rand {
    uint64_t state;
    uint64_t next(){state^=state>>12;state^=state<<25;state^=state>>27;return state*2685821657736338717ULL;}
    int get(int a,int b){return a+next()%(b-a+1);}
};
void tape(Model& m,int id) {
    const int ns[]{128,247,512,669,800,800,800,800};
    const int ls[]{3,4,7,11,5,9,13,15};
    const int ws[]{300,537,900,1000,1400,1520,2180,2375};
    const int qs[]{73,132,200,235,315,400,350,400};
    const uint64_t seeds[]{0xccc77f27f3e8da65ULL,0x6b3126c31038acd7ULL};
    assert(0<=id&&id<16);
    const int j=id%8;
    Rand r{seeds[id/8]+uint64_t(j)*0x9e3779b97f4a7c15ULL};
    m.n=ns[j];m.m=1;m.limit=ls[j];m.width=ws[j];m.budget=qs[j];m.sizes={m.n};
    m.pos.resize(m.n);std::vector<std::array<int,2>> hidden(m.n);
    for(int v=0;v<m.n;++v){
        const int x0=r.get(0,10000),y0=r.get(0,10000);
        const int left=r.get(0,m.width),down=r.get(0,m.width);
        Box b={std::max(0,x0-left),std::min(10000,x0+m.width-left),
               std::max(0,y0-down),std::min(10000,y0+m.width-down)};
        hidden[v]={r.get(b.lx,b.rx),r.get(b.ly,b.ry)};
        m.pos[v]=b;
    }
    m.measure();
    std::vector<int> order(m.n);
    for(int t=0;t<m.budget;++t){
        order.resize(m.n);std::iota(order.begin(),order.end(),0);
        const int c=r.get(0,m.n-1),l=t%11==0?3:m.limit;
        auto norm=[](int x,int y){return 1LL*x*x+1LL*y*y;};
        auto center=[&](int i){return norm(m.pos[c].x()-m.pos[i].x(),m.pos[c].y()-m.pos[i].y());};
        auto dist=[&](int i,int j){
            const auto ds=norm(hidden[i][0]-hidden[j][0],hidden[i][1]-hidden[j][1]);
            int d=std::sqrt(double(ds));
            while(1LL*(d+1)*(d+1)<=ds)++d;
            while(1LL*d*d>ds)--d;
            return d;
        };
        std::vector<int> query;
        if(t%17!=0){
            const int take=std::min(m.n,l+r.get(0,5));
            std::partial_sort(order.begin(),order.begin()+take,order.end(),
                              [&](int a,int b){return std::pair(center(a),a)<std::pair(center(b),b);});
            order.resize(take);
        }
        for(int i=0;i<l;++i){
            const int q=r.get(i,int(order.size())-1);std::swap(order[i],order[q]);query.push_back(order[i]);
        }
        std::sort(query.begin(),query.end());
        assert(std::adjacent_find(query.begin(),query.end())==query.end());
        std::vector<std::tuple<int,int,int,int>> es;
        for(int a=0;a<l;++a)for(int b=a+1;b<l;++b)es.emplace_back(dist(query[a],query[b]),m.edge(query[a],query[b]),a,b);
        std::sort(es.begin(),es.end());
        std::array<int,15> p;
        std::iota(p.begin(),p.end(),0);
        auto root=[&](int a){while(p[a]!=a)a=p[a];return a;};
        std::array<std::vector<std::pair<int,int>>,15> adj{};
        for(auto [w,id,a,b]:es)if(root(a)!=root(b)){
            p[root(a)]=root(b);adj[a].push_back({b,id});adj[b].push_back({a,id});m.hit[id]=1;
        }
        for(int from=0;from<l;++from){
            std::vector<int> path;
            auto visit=[&](auto&& self,int u,int prev)->void{
                if(u>from&&path.size()>1)
                    for(auto es:path)m.inequalities.emplace_back(m.edge(query[u],query[from]),es);
                for(auto [v,e]:adj[u])if(v!=prev){path.push_back(e);self(self,v,u);path.pop_back();}
            };
            visit(visit,from,-1);
        }
    }
    m.calibrate();
}
int main(int argc,char** argv){
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    assert(argc==4);
    const int id=std::stoi(argv[1]);dense_mode045=std::stoi(argv[2]);assert(0<=dense_mode045&&dense_mode045<=2);
    gradient_audit045=std::string_view(argv[3])=="audit";gradient_profile045=!gradient_audit045;
    auto model=std::make_unique<Model>();
    tape(*model,id);std::vector<std::vector<std::array<int,2>>> particles;
    const auto time=std::clock();
    latent(*model,nullptr,certified_mst::Clock::time_point::max(),&particles);
    std::cerr<<"DENSE "<<model->n<<' '<<particles.size()<<' '<<(std::clock()-time)<<' '<<CLOCKS_PER_SEC<<' '<<dense_cpu045<<'\n';
    assert(particles.size()==32);
    for(auto& x:particles)for(auto p:x)std::cout<<p[0]<<':'<<p[1]<<' ';
    std::cout<<'\n'<<std::hex;
    for(float a:model->cost)std::cout<<std::bit_cast<uint32_t>(a)<<' ';
    std::cout<<'\n';
}
