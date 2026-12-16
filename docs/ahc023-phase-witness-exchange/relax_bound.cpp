
#define AHC023_GATE_TEST_ONLY
#define A23_LEAF_FLOW 1
#include "engine.cpp"
#include <iostream>
int main(){
    int t,h,w,r,k;
    if(!(std::cin>>t>>h>>w>>r))return 1;
    for(int i=0;i<h*2-1;++i){std::string x;std::cin>>x;}
    std::cin>>k;
    std::vector<ParallelIntervalJob> jobs(k);
    std::vector<int> use(t+1);
    int supply=0;
    for(auto& a:jobs){
        std::cin>>a.start>>a.end;
        a.weight=a.end-a.start+1;supply+=a.weight;
        for(int d=a.start;d<=a.end;++d)++use[d];
    }
    int naive=0;
    for(int d=1;d<=t;++d)naive+=std::min(use[d],h*w);
    const auto layout=pack_parallel_intervals(t,h*w,jobs);
    int exact=0;
    for(auto& row:layout)for(int i:row)exact+=jobs[i].weight;
    assert(exact<=naive&&naive<=supply);
    std::cout<<supply<<','<<naive<<','<<exact<<'\n';
}
