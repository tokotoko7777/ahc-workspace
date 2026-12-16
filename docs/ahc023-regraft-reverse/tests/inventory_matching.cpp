#pragma GCC optimize("O3")
#define AHC023_GATE_TEST_ONLY
#include "inventory-generated.cpp"
#include <random>
#include <cassert>
#include <iostream>
using namespace std;
int main(){
    mt19937 rng(463740);
    int changed=0;
    for(int trial=0;trial<10000;++trial){
        int N=2+rng()%9,T=6+rng()%6;
        vector<Crop> c(N);
        for(auto& q:c){q.end=2+rng()%(T-1);q.start=1+rng()%(q.end-1);}
        vector<Task> a;
        for(int j=0;j<N;++j)if(rng()%3)
            a.push_back({j,j,1+int(rng()%c[j].start)});
        auto old=a;
        int score=0;for(auto q:a)score+=c[q.crop].end-c[q.crop].start+1;
        vector<int> dp(1u<<N,-1),temp;dp[0]=0;
        for(auto z:old){
            temp.assign(dp.size(),-1);
            for(unsigned k=0;k<dp.size();++k)if(dp[k]>=0)
                for(int j=0;j<N;++j)if(!(k>>j&1)&&c[j].end==c[z.crop].end&&c[j].start>=z.start)
                    temp[k|(1u<<j)]=max(temp[k|(1u<<j)],dp[k]+c[j].end-c[j].start+1);
            dp.swap(temp);
        }
        const int best=*max_element(dp.begin(),dp.end());
        int swaps=0;
        assert(inventory_retime::match(c,a,T,swaps)==best-score);
        unsigned used=0;int result=0;
        for(int j=0;j<int(a.size());++j){
            assert(a[j].cell==old[j].cell&&a[j].start==old[j].start&&c[a[j].crop].end==c[old[j].crop].end);
            assert(!(used>>a[j].crop&1)&&a[j].start<=c[a[j].crop].start);
            used|=1u<<a[j].crop;result+=c[a[j].crop].end-c[a[j].crop].start+1;
        }
        assert(result==best);changed+=best>score;
    }
    cout<<"10000 exact matchings versus ID-subset DP; "<<changed<<" positive assignments\n";
}
