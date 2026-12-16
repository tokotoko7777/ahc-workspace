#define AHC017_NO_MAIN 1
#include "engine-monotone-batch.cpp"
static I64 floyd(const Roads& r,const std::vector<int>& x,int day,int root){
    const int n=r.n;
    std::vector<std::vector<int>> d(n,std::vector<int>(n,1000000));
    for(int i=0;i<n;++i)d[i][i]=0;
    for(int e=0;e<r.m;++e)if(x[e]!=day){
        const auto a=r.e[e];d[a.a][a.b]=d[a.b][a.a]=std::min(d[a.a][a.b],a.w);
    }
    for(int k=0;k<n;++k)for(int u=0;u<n;++u)for(int v=0;v<n;++v)
        d[u][v]=std::min(d[u][v],d[u][k]+d[k][v]);
    I64 ans=0;
    for(int v:d[root])if(v>=1000000)return -1;else ans+=v;
    return ans;
}
int main(){
    int edges=0,valid=0,invalid=0,assigns=0,sums=0;
    std::mt19937 rng(3764482);
    for(int it=0;it<900;++it){
        Roads r;r.n=4+rng()%10;r.d=3+rng()%4;r.k=7;
        r.adj.resize(r.n);std::vector<int> x,order;
        auto add=[&](int u,int v,int day){
            int i=r.e.size();
            r.e.push_back({u,v,1+int(rng()%45)});x.push_back(day);
            r.adj[u].emplace_back(v,i);r.adj[v].emplace_back(u,i);
        };
        for(int i=0;i+1<r.n;++i)add(i,i+1,-1);
        for(int i=0;i<r.n/2;++i){int u=rng()%r.n,v=rng()%(r.n-1);v+=v>=u;add(u,v,rng()%r.d);}
        r.m=r.e.size();Graph g(r);Distances d(g,x);
        for(int i=0;i<r.n-1;++i)order.push_back(i);
        std::shuffle(order.begin(),order.end(),rng);order.resize(3);
        int roots[]={int(rng()%r.n),int(rng()%r.n),int(rng()%r.n)};
        int weights[]={1,2,3};
        I64 a[3][6]{},before[6]{};
        for(int q=0;q<r.d;++q)for(int k=0;k<3;++k) {
            Tree t;assert(d.initialize(t,roots[k],q));before[q]+=t.sum*weights[k];
            assert(t.sum==floyd(r,x,q,roots[k]));
            for(int z=0;z<3;++z){
                ::Patch patch;UpdateStats s;
                x[order[z]]=q;
                sparse17::ledger(d,t,q,-1,order[z],patch,s);
                auto f=floyd(r,x,q,roots[k]);
                ++edges;
                assert(patch.connected==(f>=0));
                x[order[z]]=-1;
                if(f<0){a[z][q]=-1;++invalid;}
                else{
                    assert(patch.sum==f);
                    ++valid;
                    if(a[z][q]>=0)a[z][q]+=(f-t.sum)*weights[k];
                }
            }
        }
        for(int x0=0;x0<r.d;++x0)for(int x1=0;x1<r.d;++x1)for(int x2=0;x2<r.d;++x2){
            if(x0==x1||x0==x2||x1==x2)continue;
            const int choose[3]{x0,x1,x2};++assigns;
            for(int z=0;z<3;++z)x[order[z]]=choose[z];
            const bool safe=a[0][x0]>=0&&a[1][x1]>=0&&a[2][x2]>=0;
            I64 exact=0;bool connected=true;
            for(int q=0;q<r.d;++q)for(int k=0;k<3;++k){
                auto f=floyd(r,x,q,roots[k]);
                if(f<0)connected=false;
                else exact+=f*weights[k];
            }
            assert(safe==connected);
            if(connected){
                for(int q=0;q<r.d;++q)exact-=before[q];
                assert(exact==a[0][x0]+a[1][x1]+a[2][x2]);++sums;
            }
            for(int z=0;z<3;++z)x[order[z]]=-1;
        }
    }
    std::cout<<edges<<" independent Floyd/patch comparisons ("<<valid<<" reachable, "<<invalid<<" unreachable); "
      <<assigns<<" distinct-day assignments, "<<sums<<" reachable exact objectives\n";
}
