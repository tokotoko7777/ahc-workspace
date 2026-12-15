#pragma GCC optimize("O3")
#define main ahc065_internal_entry
#include "candidate.cpp"
#undef main
int main(){
    Engine e;
    std::cout<<"profile,belts,sum_initial_distances,max_distance,number_of_shortest_step_choices\n";
    for(int i=0;i<=15;++i){
        e.setup(i);
        long long d=0,c=0,m=0;
        for(int p=0;p<SZ;++p){d+=e.dist[p];m=max(m,(long long)e.dist[p]);c+=e.cnt[p];}
        std::cout<<i<<','<<e.belt_count<<','<<d<<','<<m<<','<<c<<'\n';
    }
}
