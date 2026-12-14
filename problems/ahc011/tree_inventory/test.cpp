#pragma GCC optimize("O3")
#define AHC011_NO_MAIN
#include "submission_v1.cpp"

void finalize(Grid& g) {
    g.edge_ct=0;
    for(auto& x:g.stock)x=0;
    for(int i=0;i<g.m;++i){++g.stock[g.input[i]];if(!g.input[i])g.blank=i;}
    g.initialize();
}
int main(){
    mt19937 rng(4236427);
    int trials=0,moves=0,restored=0,parity=0,maxmoves=0;
    for(int n=6;n<=10;++n)for(int i=0;i<10;++i){
        Grid g;
        g.n=n;g.m=n*n;g.tail=n*n-1;g.t=2*n*n*n;
        for(int j=0;j<g.tail;++j)g.input[j]=1;
        finalize(g);
        Tree t(g);t.init(rng,false);
        const Board target=t.b;
        {
            Grid witness=g;witness.input=t.b;finalize(witness);
            Tree x(witness);x.load(t.b);assert(x.error==0);
            for(int k=0;k<240;++k){
                const int a=rng()%g.edge_ct;
                if(x.use[a])continue;
                int cyc[M],ct=x.cycle(a,cyc),z=cyc[rng()%ct];
                auto d=x.effect(a,z);x.apply(a,z,d);
                auto actual=witness.eval(x.b);
                assert(actual.tree==witness.tail&&actual.edges==witness.tail-1&&actual.cycles==0);
                int h[16]{},diff=0;
                for(int v=0;v<witness.m;++v)++h[x.b[v]];
                for(int j=0;j<16;++j)diff+=abs(h[j]-witness.stock[j]);
                assert(diff/2==x.error&&x.prox==witness.distance(x.b));
                ++moves;
            }
        }
        g.input=target;
        int blank=g.tail,prev=-1;
        for(int j=0;j<5*n;++j){
            int d;
            do d=rng()%4;while(d==(prev^2)||g.adj[blank][d]<0);
            const int q=g.adj[blank][d];swap(g.input[q],g.input[blank]);blank=q;prev=d;
        }
        finalize(g);
        Assignment a=assign(g,target);
        parity+=a.parity_fix;
        Restore r(g,Clock::now()+chrono::seconds(4));
        auto s=r.build(a,i%2);
        ++trials;
        if(s!=Restore::OK){
            cerr<<"restore failure in bounded synthetic "<<n<<' '<<i<<" reason "<<int(s)<<"\n";
            return 1;
        }
        Board replay=g.input;int z=g.blank;
        for(char c:r.path){
            int d=find(MOVE,MOVE+4,c)-MOVE;
            assert(d<4&&g.adj[z][d]>=0);
            int q=g.adj[z][d];swap(replay[z],replay[q]);z=q;
        }
        assert(!memcmp(replay.a,target.a,g.m)&&int(r.path.size())<=g.t);
        assert(g.eval(replay).tree==g.tail);
        maxmoves=max(maxmoves,int(r.path.size()));++restored;
    }
    cout<<"tree exchange checks "<<moves<<"; known reachable "<<restored<<'/'<<trials
        <<"; parity fixes "<<parity<<"; max replay moves "<<maxmoves<<'\n';
}
