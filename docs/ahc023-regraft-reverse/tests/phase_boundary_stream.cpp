#pragma GCC optimize("O3")
#include "../library/phase_boundary_stream.hpp"
#include "../prior/phase_boundary.hpp"
#include <algorithm>
#include <random>
#include <iostream>
#include <numeric>
using namespace std;
int main(){
    mt19937 rng(953045);
    int64_t count=0;
    for(int i=0;i<9600;++i){
        const int N=3+rng()%38,root=rng()%N;
        vector<vector<int>> g(N);
        auto edge=[&](int v,int w){g[v].push_back(w);g[w].push_back(v);};
        for(int j=1;j<N;++j){
            int p=rng()%j;if(rng()%10)edge(j,p);
            for(int k=0;k<j;++k)if(k!=p&&rng()%13==0)edge(j,k);
        }
        vector<int> cells(N);iota(cells.begin(),cells.end(),0);
        shuffle(cells.begin(),cells.end(),rng);
        const int L=rng()%(1+min(8,N));cells.resize(L);
        vector<char> shut(N),plant(N),harvest(N);
        for(int j=0;j<N;++j){shut[j]=rng()%3==0;plant[j]=rng()%13==0;harvest[j]=rng()%11==0;}
        const ahc_phase::Boundary old(g,root,cells,shut,plant,harvest);
        const ahc_phase_stream::Boundary now(g,root,cells,shut,plant,harvest);
        assert(old.allClosedAlready()==now.allClosedAlready());
        for(unsigned q=0;q<(1u<<L);++q){
            auto x=old.solve(q);auto y=now.solve(q);
            assert(x.ok==y.ok&&x.reach==y.reach);
            ++count;
        }
    }
    cout<<count<<" exact matching boundary-mask queries\n";
}
