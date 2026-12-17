#define AHC030_TEST
#include "formal_baseline.cpp"
#include "factor.inc"
#include "predict.inc"
#include <ctime>
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);assert(argc>=2);
    const int cap=atoi(argv[1]);
    Solver s;s.read();int D;cin>>D;
    const vector<int> check{1,2,3,4,6,9,13,18,24,31,40,55,75,105};
    const auto inf=Clock::time_point::max();
    for(int i=1;i<=D;++i){
        int j,val;cin>>j>>val;assert(j>=0&&j<s.L&&s.observed[j]<0);
        s.observed[j]=val;s.propagate(inf);
        if(i!=D&&!binary_search(check.begin(),check.end(),i))continue;
        int j0=0;
        for(const auto& c:terminal::separate(s))if(c.var.size()>=2){
            const auto k=clock();auto g=factor30::make(s,c);const auto p=clock();
            auto z=predict30::nodes(g,cap,{4096,220000,inf});const auto d=clock();
            auto a=signatures30::meet(s,c,inf,cap);const auto e=clock();
            assert(!z.known||z.nodes==uint64_t(a.nodes));
            assert(!z.known||a.complete==(z.nodes<=uint64_t(cap)));
            cout<<i<<'\t'<<j0++<<'\t'<<g.v.size()<<'\t'<<g.c.size()<<'\t'<<z.volume<<'\t'<<z.known
                <<'\t'<<z.reason<<'\t'<<a.complete<<'\t'<<z.nodes<<'\t'<<a.nodes<<'\t'<<z.work
                <<'\t'<<(p-k)<<'\t'<<(d-p)<<'\t'<<(e-d)<<'\n';
        }
    }
}
