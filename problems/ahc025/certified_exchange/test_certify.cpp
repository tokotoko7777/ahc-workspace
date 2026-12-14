#define AHC025_CERT_TEST
#include "certify.cpp"

int main(){
    using namespace cert;
    {
        Book e;
        Set l=Set::one(0)|Set::one(64),r=Set::one(65)|Set::one(99),z=Set::one(70);
        e.remember(l|z,r|z,0);
        assert(e.infer(l,r)==0 && e.infer(r,l)==0);
        assert(e.infer(l|z,r)==1 && e.infer(r,l|z)==-1);
        assert(e.infer(l,Set::one(65))==1 && e.infer(Set::one(65),l)==-1);
    }
    mt19937 rng(0x25a25a17);
    int strict=0,verified=0,checks=0;
    long long rankHit=0,exactHit=0,subHit=0;
    for(int t=0;t<1200;++t){
        int n=5+rng()%15;
        vector<int> w(n),rank(n),order(n);
        iota(order.begin(),order.end(),0);
        for(int& x:w)x=1+rng()%35;
        sort(order.begin(),order.end(),[&](int a,int b){return w[a]<w[b];});
        int block=0; rank[order[0]]=0;
        for(int j=1;j<n;++j){
            if(w[order[j]]>w[order[j-1]]&&(rng()&1))++block;
            rank[order[j]]=block;
        }
        Book e;
        e.ordered=&rank;
        auto mask=[&](){
            Set x;
            for(int j=0;j<n;++j)if(rng()%6<2)x.add(j);
            return x;
        };
        auto sum=[&](Set x){long long v=0;x.each([&](int j){v+=w[j];});return v;};
        auto sign=[](long long d){return (d>0)-(d<0);};
        for(int c=0;c<100;++c){
            Set a=mask(),b=mask();
            if(c%2==0)e.remember(a,b,sign(sum(a)-sum(b)));
            if(c%3==0){
                Set x=mask(),y=mask();
                a=a|x.cut(b);b=b.cut(y);
            }
            for(int z=0;z<2;++z){
                const int s=e.infer(a,b);
                if(s!=unknown){assert(s==sign(sum(a)-sum(b)));++verified;}
                swap(a,b);
            }
            Set g=mask(),h=mask().cut(g),x= g.cut(mask()), y=h.cut(mask());
            const long long ga=sum(g),hb=sum(h), delta=sum(x)-sum(y),rem=sum(g.cut(x))-sum(h.cut(y));
            const long long difference=(ga-delta)*(ga-delta)+(hb+delta)*(hb+delta)-ga*ga-hb*hb;
            assert(difference==-2*delta*rem);
            assert((difference<0)==(delta!=0&&sign(delta)==sign(rem)));
            strict+=difference<0;
            ++checks;
        }
        rankHit+=e.rankHits;exactHit+=e.cacheHits;subHit+=e.subsumeHits;
    }
    assert(rankHit>0&&exactHit>0&&subHit>0);
    cout<<verified<<" inferred answers, "<<checks<<" exact variance identities ("<<strict
        <<" strict improvements), rank/cache/subsumption "<<rankHit<<"/"<<exactHit<<"/"<<subHit<<'\n';
}
