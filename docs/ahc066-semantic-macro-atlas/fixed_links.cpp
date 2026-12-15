#define AHC066_NO_MAIN
#include "candidate.cpp"
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    World w;w.read(cin);
    uint32_t seed=761234123;
    const int count=4800;
    long long direct=0,fast=0,size=0;
    uint64_t h=0;
    for(string w0:{"FFFF","FFFFRFF","FFRFFL","FFFFFF","FFLFFFFR","FFFFRFFF","FFRRFFRR",
                 "FFFFFFFFFFFFFFFF","RFFLF","FRFFF","FFFLFF","FFFLLF"}){
        Nav n(w,w0);
        vector<int> ord(w.m);iota(ord.begin(),ord.end(),0);
        vector<vector<int>> orders(count);
        for(auto& o:orders){
            for(int j=0;j<w.m;++j)swap(ord[j],ord[rn(seed)%w.m]);
            o=ord;
        }
        vector<C> val(count);
        uint64_t g=0;
        for(int mode:{0,1,1,0}){
            const auto t=Clock::now();
            for(int i=0;i<count;++i){
                if(mode){
                    C q=n.fast_eval(orders[i]);
                    if(q!=val[i])abort();
                    g+=q;
                }else{
                    // Supplying a result pointer would reconstruct every
                    // legal plan. In this independent binary LINK=0.
                    val[i]=n.eval(orders[i]);
                    g+=val[i];
                }
            }
            auto ns=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-t).count();
            if(mode)fast+=ns;
            else direct+=ns;
        }
        h^=g;
        size+=count;
    }
    cout<<size<<' '<<direct<<' '<<fast<<' '<<h<<'\n';
}
