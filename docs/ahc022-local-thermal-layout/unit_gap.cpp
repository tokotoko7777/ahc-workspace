#define AHC022_NO_MAIN
#include "candidate.cpp"
#include <random>
int main(){
    using namespace cycle_rebuild;
    std::mt19937 rng(9958023);
    long long compared=0;
    for(int t=0;t<450;++t){
        const int n=3+rng()%98;
        vector<vector<double>> cost(n,vector<double>(n));
        for(auto& a:cost)for(double& x:a)x=(double(rng()%1000000)-500000)/2000.;
        auto m=solve(cost);Gap g;g.build(cost,m,28);
        Matrix ref;
        for(int i=0;i<n;++i)for(int j=0;j<n;++j){
            const double x=cost[i][m.exit[j]]-m.u[i+1]-m.v[m.exit[j]+1];
            ref[i][j]=i==j?0:min(28.,max(0.,x));
        }
        for(int k=0;k<n;++k)for(int i=0;i<n;++i)for(int j=0;j<n;++j)
            ref[i][j]=min(ref[i][j],ref[i][k]+ref[k][j]);
        for(int i=0;i<n;++i)for(int j=0;j<n;++j){
            if(g.shortest[i][j]!=ref[i][j])return 3;
            if(g.forcing(i,j,28)!=min(28.,g.reduced[i][j]+ref[j][i]))return 4;
            ++compared;
        }
    }
    cout<<"graphs=450 exact_entries="<<compared<<'\n';
}
