#define CONTEXT56_EXTERNAL_MAIN
#include "engine.cpp"
#include "anchor.inc"
#include "resize.inc"
int main(){
    mt19937 rng(16708421);
    int total=0,shorter=0;
    for(int k=0;k<1600;++k){
        int C=1+rng()%5,Q=1+rng()%5,capC=1+rng()%6,capQ=1+rng()%6,n=1+rng()%30;
        context56::Trace t;t.ok=true;
        for(int i=0;i<n;++i)t.step.push_back({0,int(rng()%C),int(rng()%Q),0});
        int best=n;
        for(int cm=0;cm<(1<<C);++cm)if(popcount(unsigned(cm))<=capC)
            for(int qm=0;qm<(1<<Q);++qm)if(popcount(unsigned(qm))<=capQ){
                int first=0;
                for(int i=0;i<n;++i)if(!(cm>>t.step[i].c&1)||!(qm>>t.step[i].q&1))first=i+1;
                best=min(best,first);
            }
        const auto e=anchor56::reorder(t,C,Q,capC,capQ);assert(best==e.first);
        int first=0;
        for(int i=0;i<n;++i)if(t.step[i].c>=capC||t.step[i].q>=capQ)first=i+1;
        shorter+=e.first<first;
        ++total;
    }
    cout<<"resize_optimal_suffix_random="<<total<<" shortened_beyond_old_names="<<shorter<<'\n';
}
