#pragma GCC optimize("O3")
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>
int main(int argc,char** argv) try {
    if(argc!=3)throw std::runtime_error("independent INPUT OUTPUT");
    std::ifstream input(argv[1]),output(argv[2]);
    int n,m;input>>n>>m;
    if(!input||n<1||m<0||n*n-m<2)throw std::runtime_error("invalid input");
    const int k=n*n-m;
    std::vector<unsigned char> wall(n*n);
    int free=0;
    for(int r=0;r<n;++r) {
        std::string s;input>>s;
        if(int(s.size())!=n)throw std::runtime_error("board row");
        for(int c=0;c<n;++c) {
            if(s[c]!='#'&&s[c]!='.')throw std::runtime_error("board token");
            wall[r*n+c]=s[c]=='#';free+=s[c]=='.';
        }
    }
    if(free!=k)throw std::runtime_error("board rock count");
    std::vector<long double> p(n*n),q(n*n);
    for(int u=0;u<n*n;++u)if(!wall[u])p[u]=1.L/k;
    long double e=0.,s=1.,q25=1.,q50=1.,q75=1.,q90=1.;
    int loss=-1;
    for(int t=1;t<=k;++t) {
        int a,b;
        if(!(output>>a>>b)||a<0||a>=n||b<0||b>=n||wall[a*n+b])
            throw std::runtime_error("output is not a permutation of open cells");
        std::fill(q.begin(),q.end(),0.L);
        // All cells along one free horizontal interval use the same endpoints.
        // Sum by rows and columns rather than replaying nearest-wall entries.
        for(int dir=0;dir<2;++dir)for(int fixed=0;fixed<n;++fixed) {
            const auto u=[&](int j){return dir?j*n+fixed:fixed*n+j;};
            for(int l=0,r;l<n;l=r) {
                if(wall[u(l)]){r=l+1;continue;}
                long double mass=0.;
                for(r=l;r<n&&!wall[u(r)];++r)mass+=p[u(r)];
                mass*=.25L;
                q[u(l)]+=mass;q[u(r-1)]+=mass;
            }
        }
        int v=a*n+b;
        if(loss<0&&q[v]>1e-12L)loss=t;
        wall[v]=true;q[v]=0.;p.swap(q);
        s=std::accumulate(p.begin(),p.end(),0.L);e+=s;
        if(t==k/4)q25=s;
        if(t==k/2)q50=s;
        if(t==3*k/4)q75=s;
        if(t==9*k/10)q90=s;
    }
    std::string extra;
    if(output>>extra)throw std::runtime_error("unexpected extra output");
    if(s!=0.)throw std::runtime_error("survives after last placement");
    std::cout<<std::llround(e*1000000.L/(k-1))<<","<<std::setprecision(17)
             <<e<<","<<q25<<","<<q50<<","<<q75<<","<<q90<<","<<loss<<"\n";
    return 0;
} catch(const std::exception& e) {
    std::cerr<<e.what()<<"\n";
    return 1;
}
