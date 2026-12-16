#define AHC025_CERT_TEST
#define H25_POLICY 2
#include "engine.cpp"
using namespace shared25;
int main(){
    mt19937 rng(70198838);
    int ptests=0,bits=0,edges=0,certificates=0;
    for(int REP=0;REP<3500;++REP){
        const int n=6+rng()%15;
        Balancer b(n,2);
        vector<int> w(n);
        for(int i=0;i<n;++i){
            w[i]=1+rng()%95;b.rank[i]=w[i]/4;b.w[i]=w[i]+(int(rng()%7)-3)*.2;
            b.group[i&1].push_back(i);b.where[i]=i&1;b.load[i&1]+=b.w[i];
        }
        auto mass=[&](Set s){int z=0;s.each([&](int i){z+=w[i];});return z;};
        Set A=Set::from(b.group[0]),B=Set::from(b.group[1]);
        int h=0,l=1;if(mass(A)<mass(B)){swap(A,B);swap(h,l);}
        if(mass(A)==mass(B))continue;
        Pool s;s.update(0,0,A,B);create(s,b,h,l,rng,true,true);
        for(int i=0;i<s.size();++i)
            for(int j=0;j<s.size();++j)if(i!=j&&s.above[i]>>j&1u){assert(mass(s.node[j].p)>mass(s.node[i].p));++edges;}
        for(int k=0;k<min(8,s.size());++k){
            int j=rng()%s.size(),type=rng()%2;
            auto [a,b]=expression(s,j,type);
            int v=mass(a)-mass(b);
            mark(s,j,type,(v>0)-(v<0),true);++ptests;
            for(int i=0;i<s.size();++i){
                auto [a,b]=expression(s,i,0);
                auto [c,d]=expression(s,i,1);
                const int p=mass(a)-mass(b),q=mass(c)-mass(d);
                const uint64_t bit=1ull<<i;
                if(s.T&bit)assert(p>0),++bits;
                if(s.F&bit)assert(q>0),++bits;
                if(s.noT&bit)assert(p<=0),++bits;
                if(s.noF&bit)assert(q<=0),++bits;
                if((s.T&s.F)&bit){
                    const int H=mass(s.H),L=mass(s.L),X=mass(s.node[i].p),Y=H+L-X;
                    assert(H*H+L*L>X*X+Y*Y);++certificates;
                }
            }
        }
    }
    cout<<"actual marks="<<ptests<<", propagated threshold bits="<<bits
        <<", strictly ordered edge checks="<<edges<<", strict improving certificates="<<certificates<<'\n';
}
