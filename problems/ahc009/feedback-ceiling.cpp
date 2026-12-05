// Compile next to AHC009 main.cpp: g++ -std=gnu++23 feedback-ceiling.cpp -o ceiling
#pragma GCC optimize("O3")
#define main ahc009_demo_main
#include "main.cpp"
#undef main

using Field = std::array<double,Maze::cells>;

double feedback_ceiling(const Maze& m, int block) {
    const double p=m.forget,q=1-p;
    std::array<Field,9> buf{}; // one scratch vector for each trie depth
    Field best{}, end{};
    auto expand=[&](auto&& self,const Field& after,int depth,int left,int t)->void{
        if(t<left){
            for(int i=0;i<Maze::cells;++i) best[i]=std::max(best[i],after[i]);
            return;
        }
        Field& next=buf[depth];
        for(int a=0;a<4;++a) {
            for(int i=0;i<Maze::cells;++i) {
                const int j=m.next[i][a];
                next[i]=p*after[i]+q*(j==m.target ? 400.-t : after[j]);
            }
            next[m.target]=0.;
            self(self,next,depth+1,left,t-1);
        }
    };
    for(int right=Maze::turns;right>0;) {
        const int left=((right-1)/block)*block;
        best.fill(0.);
        expand(expand,end,0,left,right-1);
        end=best; right=left;
    }
    return end[m.start];
}
long double waiting_ceiling(const Maze& m) {
    std::array<long double,Maze::turns+1> count{};
    const int d=m.dist[m.start];
    if(d<=0 || d>Maze::turns) return 0;
    const long double p=m.forget,q=1-p;
    count[0]=1;
    long double value=0;
    for(int t=0;t<Maze::turns;++t) {
        value+=count[d-1]*q*(400-t);
        for(int k=d-1;k>0;--k) count[k]=count[k]*p+count[k-1]*q;
        count[0]*=p;
    }
    return value;
}
int main(int argc, char** argv) {
    Maze m;
    if(!m.read()) return 1;
    auto a=feedback_ceiling(m,1),b=feedback_ceiling(m,4),c=feedback_ceiling(m,5);
    if(std::abs(a-waiting_ceiling(m))>1e-10 || b>a+1e-10 || c>a+1e-10) return 2;
    auto conservative=[](double x) {
        return static_cast<long long>(std::floor(250000*x+.501));
    };
    if(argc==2) {
        const int block=std::atoi(argv[1]);
        if(block<1 || block>8) return 3;
        std::cout<<conservative(feedback_ceiling(m,block))<<'\n';
        return 0;
    }
    std::cout<<m.dist[m.start]<<'\t'<<std::setprecision(15)
             <<m.forget<<'\t'<<conservative(a)<<'\t'<<conservative(b)<<'\t'<<conservative(c)<<'\n';
}
