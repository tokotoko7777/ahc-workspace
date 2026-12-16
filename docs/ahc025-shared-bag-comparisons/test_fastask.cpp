#define AHC025_CERT_TEST
#define H25_POLICY 2
#include "engine.cpp"
using namespace shared25;
int main(){
    mt19937_64 rng(62651465418595ull);
    int checks=0;
    for(int rep=0;rep<60000;++rep){
        Pool x;
        const int n=rng()%36;
        x.node.resize(n);x.above.resize(n);x.below.resize(n);
        Price q;
        const auto all=(1ull<<n)-1;
        for(int i=0;i<n;++i){
            x.above[i]=(rng()&all)|(1ull<<i);
            x.below[i]=(rng()&all)|(1ull<<i);
            q.merit[i]=rng()%5==0?0.:rng()%19==0?1.:double(rng()%1000001)/8192.;
            q.probT[i]=double(rng()%101)/100.;
            q.probF[i]=double(rng()%101)/100.;
            const int t=rng()%3,f=rng()%3;
            if(t==0)x.noT|=1ull<<i;
            if(t==1)x.T|=1ull<<i;
            if(f==0)x.noF|=1ull<<i;
            if(f==1)x.F|=1ull<<i;
        }
        auto slow=bestAsk(x,q),fast=bestAskFast(x,q);
        assert(slow==fast);
        ++checks;
    }
    cout<<"Ranked masked top-two next-question identity: "<<checks<<" checks, zero mismatches\n";
}
