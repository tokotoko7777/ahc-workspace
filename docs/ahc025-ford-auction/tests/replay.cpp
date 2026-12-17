#define AHC025_CERT_TEST
#include "../incumbent.cpp"
#include "../library/merge-insertion-order.hpp"
#include "../replay.inc"
#include <cassert>
#include <iostream>
int main(){
    using namespace std;
    mt19937 src(680391);
    int trials=0,physical=0,logical=0,equal=0,unsettled=0,shorter=0,reverse=0;
    int heavy=0;
    for(int n=30;n<=100;++n)for(int test=0;test<36;++test){
        const int d=3+src()%(n/4-2),q=test%3==0?10*n:int(10*n+src()%(22*n+1));
        const int cap=q-q/3;
        vector<int> w(n),ids(n);iota(ids.begin(),ids.end(),0);
        int base=test%4;
        for(int i=0;i<n;++i)w[i]=base==0?777:base==1?src()%6:base==2?src()%n:src()%1000000;
        mt19937 a(5911291),b=a;
        auto oracle=[&](int i,int j){ return (w[i]>w[j])-(w[i]<w[j]); };
        int num=0,lc=0;cert::Book old(q),rebuilt(q);
        auto ask=[&](int i,int j){const int v=oracle(i,j);++lc;equal+=v==0;old.remember(cert::Set::one(i),cert::Set::one(j),v);return v;};
        const auto qs=budgeted_order_buckets(ids,cap,ask,a);
        pivot25::audit={};
        const auto r=pivot25::replay(ids,cap,[&](int i,int j){++num;return oracle(i,j);},rebuilt,b,2);
        assert(r==qs && a==b && old.exact==rebuilt.exact && old.count==rebuilt.count && old.cursor==rebuilt.cursor);
        assert(pivot25::audit.real==num && pivot25::audit.synthetic==lc);
        assert(num<=ahc::merge_insertion_bound(n));
        ++trials;physical+=num;logical+=lc;shorter+=num<lc;reverse+=num>lc;
        unsettled+=pivot25::audit.unsettled>0;
        if(test%6==0) {
            Balancer x(n,d),y(n,d);
            x.initialize(qs,a);y.initialize(r,b);
            assert(a==b&&x.load==y.load&&x.group==y.group&&x.where==y.where&&x.w==y.w&&x.rank==y.rank);
            ++heavy;
        }
    }
    cout<<"PASS trials="<<trials<<" physical="<<physical<<" logical="<<logical<<" equal="<<equal<<" incomplete="<<unsettled<<" fewer="<<shorter<<" more="<<reverse<<" initialized="<<heavy<<"\n";
}
