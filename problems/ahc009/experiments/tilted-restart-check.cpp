#define main tilted_solver_main
#include "tilted-restart.cpp"
#undef main

static double direct(const Maze& m, const std::vector<int>& a, double shift) {
    std::array<double, Maze::cells> mass{}, next{};
    mass[m.start]=1.;
    double score=0;
    for(int t=0;t<int(a.size());++t) {
        next.fill(0.);
        for(int v=0;v<Maze::cells;++v) {
            next[v]+=m.forget*mass[v];
            next[m.next[v][a[t]]]+=(1-m.forget)*mass[v];
        }
        score+=(400.+shift-t)*next[m.target];
        next[m.target]=0;
        mass.swap(next);
    }
    return score;
}

int main() {
    Maze m;
    if(!m.read()) return 2;
    auto initial=m.geometric({0,1,2,3},1.52);
    std::mt19937 r(4125);
    for(int j=0;j<16;++j) initial[r()%Maze::turns]=r()%4;
    int pairs=0;
    for(double shift:{-190.,0.,600.}) {
        const int parity=shift>0;
        auto fast=initial, ref=initial;
        adjacent_sweep(m,fast,parity,shift);
        double score=direct(m,ref,shift);
        for(int t=parity;t+1<int(ref.size());t+=2) {
            int x=ref[t], y=ref[t+1];
            double incumbent=score+1e-9;
            for(int a=0;a<4;++a)for(int b=0;b<4;++b) {
                ref[t]=a;ref[t+1]=b;
                const double cand=direct(m,ref,shift);
                if(cand>incumbent) { x=a; y=b; incumbent=cand; }
            }
            ref[t]=x;ref[t+1]=y;
            score=direct(m,ref,shift);
            if(ref[t]!=fast[t] || ref[t+1]!=fast[t+1]) {
                std::cerr<<"decision mismatch "<<shift<<' '<<t<<'\n';
                return 1;
            }
            if(score<direct(m,initial,shift)-1e-9) return 3;
            ++pairs;
        }
    }
    std::cout<<pairs<<" exact pair decisions\n";
}
