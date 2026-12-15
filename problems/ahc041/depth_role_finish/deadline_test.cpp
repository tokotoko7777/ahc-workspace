#pragma GCC optimize("O3")
#define AHC041_TEST 1
#include "terminal_solver.cpp"
int main(){
    constexpr int n=1000;
    Board a(n,10,vector<long long>(n,1));
    vector<int> p(n,0);p[0]=-1;
    for(int i=1;i<n;i++)a.add(0,i);
    a.add(2,3);
    Incumbent best{p,2*n-1};
    const auto zero=Clock::now()+chrono::milliseconds(1);
    finish_exact(a,best,zero);
    const auto legal=BoundedDepthForest(best.p,a.weight,a.H);
    assert(legal.score()==best.score&&best.score>=2*n-1);
    cout<<"Deadline during distance-two expansion preserves a valid answer.\n";
}
