#define AHC_WALL_LANDING
#define main archived_solver_main
#include "wall-landing.cpp"
#undef main
int main() {
    Maze m;
    if (!m.read()) return 2;
    std::mt19937 rng(867);
    int matching=0, triggers=0;
    using V=std::array<double,Maze::cells>;
    for(int run=0;run<128;++run) {
        V mass{};
        const int mid=rng()%Maze::cells;
        for(int i=0;i<Maze::cells;++i) if(i!=m.target)
            mass[i]=(rng()%65536+1.)*std::exp(-(std::abs(i/20-mid/20)+std::abs(i%20-mid%20))/(1.+run%5));
        int wall=m.funnel_site(1+run%2);
        if(wall<0 || run%3==0) {
            do { wall=rng()%Maze::cells; }
            while(wall==m.target || std::none_of(m.next[wall].begin(),m.next[wall].end(),[&](int to){return to==wall;}));
        }
        if(run%2==0) for(int d=0;d<4;++d) {
            if(m.next[wall][d]!=wall) continue;
            int u=wall;
            for(int r=1;r<=18;++r) {
                int v=m.next[u][d^1];
                if(v==u || v==m.target) break;
                u=v;
                if(r==1+run%7 || run%6==0) mass[u]+=3e6/r;
            }
        }
        const double total=std::accumulate(mass.begin(),mass.end(),0.);
        double best=.025;
        std::pair<int,int> expected{-1,0};
        for(int d=0;d<4;++d) if(m.next[wall][d]==wall) {
            V src=mass, dst{};
            for(int k=1;k<=18;++k) {
                dst.fill(0.);
                for(int i=0;i<Maze::cells;++i) {
                    dst[i]+=m.forget*src[i];
                    dst[m.next[i][d]]+=(1.-m.forget)*src[i];
                }
                dst[m.target]=0.;
                src.swap(dst);
                const double z=(src[wall]-mass[wall])/total-.020*k;
                if(k>=2 && z>best) { expected={d,k}; best=z; }
            }
        }
        if(expected!=m.landing<18>(wall,mass,18)) {
            std::cerr<<"Mismatch "<<run<<':'<<wall<<'\n';
            return 1;
        }
        ++matching; triggers+=expected.first>=0;
    }
    std::cout<<matching<<" decisions matched, "<<triggers<<" macros chosen\n";
}
