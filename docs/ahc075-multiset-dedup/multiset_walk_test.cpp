#pragma GCC optimize("O3")
#include "multiset_walk.hpp"
#include <set>
#include <vector>
#include <iostream>
using namespace std;
int main(){
    multiset_walk::Counter c;
    uint64_t checked=0;
    for(int n=2;n<=12;++n)for(int w=2;w<=9;++w){
        uint64_t count=c.ways(n,w);assert(count==multiset_walk::binom(n+w-3,w-1));
        vector<int> a(n);
        multiset_walk::Walk seq;seq.reset(count,530421+n*w,921790+w);
        set<vector<int>> known;
        while(!seq.empty()){
            uint64_t r=seq.next();
            c.decode(n,w,r,a.data());
            assert(a.front()==1&&a.back()==w&&is_sorted(a.begin(),a.end()));
            assert(known.insert(a).second);
            ++checked;
        }
        uint64_t slow=0;
        auto verify=[&](auto&& self,int p,int lo)->void{
            if(p==n-1){
                a[p]=w;assert(known.count(a));++slow;return;
            }
            for(int x=lo;x<=w;++x){a[p]=x;self(self,p+1,x);}
        };
        a[0]=1;verify(verify,1,1);
        assert(slow==count);
    }
    cout<<checked<<" multiset states visited exactly once and matched recursive enumeration\n";
}
