#define AHC045_UNIT
#define SWAP_MODE 4
#include "research.cpp"
#include <random>
#include <sstream>
int main(){
    std::mt19937 gen(45881053);
    int verified=0,groups=0;
    for(int z=0;z<3000;++z){
        int n=3+gen()%19,k=1+gen()%std::min(15,n);
        Boundary045::Panel pts(8,std::vector<Boundary045::Point>(n));
        for(auto& panel:pts)for(auto& p:panel)p={int(gen()%250),int(gen()%250)};
        Boundary045::Batch batch(n,pts);
        std::vector<int> group(n);std::iota(group.begin(),group.end(),0);std::shuffle(group.begin(),group.end(),gen);group.resize(k);
        auto got=batch.mst(group);
        for(int w=0;w<8;++w){
            std::vector<std::tuple<int,int,int>> all;
            for(int i=0;i<k;++i)for(int j=0;j<i;++j){
                auto a=pts[w][group[i]],b=pts[w][group[j]];
                int x=a[0]-b[0],y=a[1]-b[1],ss=x*x+y*y;int d=0;
                while((d+1)*(d+1)<=ss)++d;
                all.push_back({d,j,i});
            }
            std::sort(all.begin(),all.end());
            PriorRegroup::DSU uf(k);int total=0;
            for(auto [d,a,b]:all)if(uf.join(a,b))total+=d;
            assert(got[w]==total);
            ++verified;
        }
    }
    for(int i=0;i<110;++i){
        Model m;
        m.n=15+gen()%21;m.m=5+gen()%7;m.budget=400;m.width=700;m.limit=14;
        m.pos.resize(m.n);m.sizes.assign(m.m,1);
        for(int j=m.m;j<m.n;++j)++m.sizes[gen()%m.m];
        for(auto& p:m.pos){int x=gen()%9500,y=gen()%9500,w=gen()%501;p={x,x+w,y,y+w};}
        m.measure();
        std::vector<std::vector<int>> g(m.m);
        std::vector<int> ids(m.n);std::iota(ids.begin(),ids.end(),0);std::shuffle(ids.begin(),ids.end(),gen);
        int at=0;
        for(int j=0;j<m.m;++j)for(int k=0;k<m.sizes[j];++k)g[j].push_back(ids[at++]);
        PriorRegroup p(m);p.matrix();
        std::vector<Edges> known(m.m);
        Boundary045(m,g,known,p.w).run();
        std::vector<int> hit(m.n);
        for(int j=0;j<m.m;++j){
            assert(g[j].size()==size_t(m.sizes[j]));
            for(int v:g[j])assert(++hit[v]==1);
        }
        assert(std::count(hit.begin(),hit.end(),1)==m.n&&m.used==0);
        ++groups;
    }
    {
        Model m;m.n=3;m.width=700;m.limit=3;m.budget=400;m.pos={{0,0,0,0},{2,2,0,0},{7,7,0,0}};m.measure();
        std::istringstream is("0 1 1 2 0 1 1 2");
        std::ostringstream os;
        auto in=std::cin.rdbuf(is.rdbuf());auto out=std::cout.rdbuf(os.rdbuf());
        m.query({0,1,2},true,false);
        assert(m.inequalities.size()==2&&m.safeOrders().empty());
        m.query({0,1,2},true,true);m.calibrate();
        assert(m.inequalities.size()==2&&m.safeOrders()==m.inequalities);
        std::cin.rdbuf(in);std::cout.rdbuf(out);
    }
    std::cout<<verified<<" independent panel MSTs; "<<groups
        <<" balanced synthetic portfolios; certificate separation and dedup passed\n";
}
