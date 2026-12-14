#define AHC025_CERT_TEST
#include "prune.cpp"

int main(){
    using namespace cert;
    mt19937 rng(0x25ca6cb7);
    long long examined=0,pruned=0,near=0;
    long long xw=0,yw=0;
    for(int t=0;t<1800;++t){
        int n=7+rng()%18,split=2+rng()%(n-3);
        vector<int> order(n),w(n),r(n);
        iota(order.begin(),order.end(),0);
        for(int& x:w)x=1+rng()%100;
        sort(order.begin(),order.end(),[&](int a,int b){return w[a]<w[b];});
        int block=0;
        for(int j=0;j<n;++j){
            if(j&&w[order[j]]>w[order[j-1]]&&rng()%4!=0)++block;
            r[order[j]]=block;
        }
        vector<int> a,b;
        for(int j=0;j<split;++j)a.push_back(j);
        for(int j=split;j<n;++j)b.push_back(j);
        long long gap=accumulate(w.begin(),w.begin()+split,0LL)
                    -accumulate(w.begin()+split,w.end(),0LL);
        if(gap<0){swap(a,b);gap=-gap;}
        b.push_back(-1);
        const auto weight=[&](int j){return j<0?0:w[j];};
        for(int f:a)for(int g:b)if(weight(f)-weight(g)>gap){
            for(int x:a)for(int y:b){
                ++examined;
                if(!at_least_transfer(x,y,f,g,r))continue;
                ++pruned; xw+=x==f; yw+=y==g;
                const long long delta=weight(x)-weight(y),failed=weight(f)-weight(g);
                assert(delta>=failed&&gap-delta<0);
                near+=(delta==failed);
            }
        }
    }
    assert(pruned>0);
    cout<<examined<<" ordered candidates after true failures, "<<pruned
        <<" certified prunes, no false prunes; equal transfer "<<near
        <<", same outgoing "<<xw<<", same incoming "<<yw<<'\n';
}
