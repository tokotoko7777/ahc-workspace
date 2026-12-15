#pragma GCC optimize("O3")
#define AHC050_WINDOW_LIBRARY_ONLY
#include "final_solver.cpp"
#include <cassert>
#include <iomanip>
#include <random>

static double step_literal(int n,std::vector<unsigned char>& wall,std::vector<double>& p,int kill) {
    assert(kill>=0 && kill<n*n && !wall[kill]);
    std::vector<double> q(n*n);
    for(int u=0;u<n*n;++u)if(p[u]!=0.) {
        assert(!wall[u]);
        constexpr int dr[4]={0,0,-1,1},dc[4]={-1,1,0,0};
        for(int a=0;a<4;++a) {
            int r=u/n,c=u%n;
            while(true) {
                int R=r+dr[a],C=c+dc[a];
                if(R<0||R>=n||C<0||C>=n||wall[R*n+C])break;
                r=R;c=C;
            }
            q[r*n+c]+=p[u]*.25;
        }
    }
    q[kill]=0.;wall[kill]=true;p.swap(q);
    return std::accumulate(p.begin(),p.end(),0.);
}
static double literal(int n,std::vector<unsigned char> b,std::vector<double> mass,const std::vector<int>& path,int start) {
    double e=0.;
    for(int i=start;i<int(path.size());++i)e+=step_literal(n,b,mass,path[i]);
    return e;
}

int main() {
    std::mt19937_64 rng(58059002683213ULL);
    int tests=0,escapes=0,paths=0;
    std::uint64_t values=0;
    double error=0.,witness=0.;
    for(int it=0;it<1250;++it) {
        const int n=3+rng()%4;
        std::vector<unsigned char> initial(n*n);
        std::vector<int> path;
        for(int u=0;u<n*n;++u) {
            initial[u]=rng()%5==0;
            if(!initial[u])path.push_back(u);
        }
        const int k=path.size();
        if(k<4)continue;
        std::shuffle(path.begin(),path.end(),rng);
        const int left=rng()%(k-3);
        auto past=initial;
        std::vector<double> alive(n*n);
        for(int u:path)alive[u]=1./k;
        const auto p0=alive;
        for(int i=0;i<left;++i)step_literal(n,past,alive,path[i]);
        const double survival=std::accumulate(alive.begin(),alive.end(),0.);
        const auto f=suffix_swap::continuation(n,path);
        OrthogonalSlideGrid board(n,n,past);
        exact_window::Four four(n*n);
        std::array<int,4> cells{path[left],path[left+1],path[left+2],path[left+3]},p{0,1,2,3},best=p;
        const auto scores=four.measure(board,cells,alive,survival,f[left+4]);
        for(int u=0;u<n*n;++u)assert(board.blocked(u)==bool(past[u]));
        double near=scores[0],champion=scores[0];
        int j=0;
        auto proposed=path;
        do {
            for(int h=0;h<4;++h)proposed[left+h]=cells[p[h]];
            const double check=literal(n,past,alive,proposed,left);
            error=std::max(error,std::abs(check-scores[j]));
            assert(std::abs(check-scores[j])<1e-11);
            if(j==1||j==2||j==6)near=std::max(near,check);
            if(check>champion+1e-10){champion=check;best=p;}
            ++j;++values;
        } while(std::next_permutation(p.begin(),p.end()));
        if(near<scores[0]+1e-10&&champion>scores[0]+1e-8) {
            ++escapes;
            if(witness<=0.) {
                witness=champion-scores[0];
                std::cout<<std::setprecision(15)<<"fixture n="<<n<<" window_start="<<left
                         <<" current="<<scores[0]<<" single-adjacent-best-including-current="<<near
                         <<" exact4="<<champion<<" best order indexes=";
                for(int i:best)std::cout<<i;
                std::cout<<"\n";
                for(int r=0;r<n;++r) {
                    for(int c=0;c<n;++c)std::cout<<(initial[r*n+c]?'#':'.');
                    std::cout<<"\n";
                }
                for(int u:path)std::cout<<u<<' ';
                std::cout<<"\n";
            }
        }
        ++tests;
        auto old=literal(n,initial,p0,path,0);
        for(int width:{2,4})for(bool cutoff:{false,true}) {
            exact_window::Meter met;
            const auto now=Clock::now();
            const auto deadline=now+(cutoff?-std::chrono::seconds(1):std::chrono::seconds(1));
            const auto s=exact_window::sweep(n,initial,path,width,it%width,deadline,met);
            assert(int(s.path.size())==k);
            const auto e=literal(n,initial,p0,s.path,0);
            assert(std::abs(e-s.expected)<1e-10&&e>=old-1e-10);
            assert(!cutoff||met.cut==1 || it%width+width>k);
            ++paths;
        }
    }
    assert(escapes>0);
    std::cout<<std::setprecision(17)<<"tested_windows="<<tests<<" exact_orders="<<values
             <<" full_sweeps_incl_cutoff="<<paths<<" synthetic_nonadjacent_escape="<<escapes
             <<" max_absolute_error="<<error<<"\n";
}
