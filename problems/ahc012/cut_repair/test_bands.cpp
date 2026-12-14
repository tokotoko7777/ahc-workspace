#pragma GCC optimize("O3")
#define AHC012_NO_MAIN
#include "bands.cpp"

int main() {
    auto p=make_unique<Input>();
    Input& g=*p;
    mt19937 rng(99016);
    long long tests=0;
    for(int rep=0;rep<75;++rep){
        g.k=100;g.n=80+rng()%160;
        for(int d=1;d<=10;++d)g.demand[d]=1+rng()%65;
        for(int i=0;i<g.n;++i)g.pt[i]={int(rng()%15001)-7500,int(rng()%15001)-7500};
        g.prep();
        Grid x;
        auto s=5+(rng()%13),w=40+(rng()%42);
        if(rep%2)swap(s,w);
        x.init(g,s,w,rng);
        for(int i=0;i<36;++i){
            int d=rng()%2,j=rng()%x.cols[d],old=x.boundary[d][j];
            int lo=j?x.boundary[d][j-1]+1:-RANGE;
            int hi=j+1<x.cols[d]?x.boundary[d][j+1]-1:RANGE;
            int t=lo+rng()%(hi-lo+1);if(t==old)continue;
            x.move_cut(g,d,j,t);
            Clusters b;b.build(g,x.cuts());
            auto h=b.stats(g.demand);
            if(h.served!=x.h.served||!equal(h.f+1,h.f+11,x.h.f+1))
                throw runtime_error("rectangle index changed actual histogram");
            ++tests;
        }
    }
    cout<<"rectangular updates matched complete regrouping: "<<tests<<'\n';
}

