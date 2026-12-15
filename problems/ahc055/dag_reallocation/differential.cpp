#pragma GCC optimize("O3")
#define main ahc055_submission_main
#include "final_solver.cpp"
#undef main
#include <random>
using std::vector;
static bool dag(const vector<vector<int>>& a) {
    int n=a.size();
    vector<int> deg(n),q;
    for(int i=0;i<n;++i)for(int j=0;j<n;++j)if(a[i][j])++deg[j];
    for(int i=0;i<n;++i)if(deg[i]==0)q.push_back(i);
    for(int k=0;k<int(q.size());++k)
        for(int j=0;j<n;++j)if(a[q[k]][j]&&--deg[j]==0)q.push_back(j);
    return int(q.size())==n;
}
static int replay(const Model& m,const vector<std::pair<int,int>>& out){
    auto h=m.hardness,d=m.capacity;
    for(auto [w,b]:out) {
        assert(0<=b&&b<m.n&&h[b]>0);
        if(w<0){assert(w==-1);--h[b];}
        else {assert(w<m.n&&h[w]<=0&&d[w]>0);--d[w];h[b]-=m.damage[w][b];}
    }
    assert(*std::max_element(h.begin(),h.end())<=0);
    return out.size();
}
static Model make(int n,std::mt19937& rnd) {
    Model m;m.n=n;
    m.hardness.resize(n);m.capacity.resize(n);m.pref.resize(n);m.begin.resize(n);
    m.damage.assign(n,vector<int>(n));
    for(int i=0;i<n;++i) {
        m.hardness[i]=48+rnd()%90;m.capacity[i]=1+rnd()%6;m.begin[i]=m.owner.size();
        for(int j=0;j<m.capacity[i];++j)m.owner.push_back(i);
        for(int b=0;b<n;++b)m.damage[i][b]=std::max(1,220/int(1+rnd()%111));
    }
    for(int b=0;b<n;++b){
        auto& o=m.pref[b];o.resize(n);std::iota(o.begin(),o.end(),0);
        std::stable_sort(o.begin(),o.end(),[&](int w,int v){return m.damage[w][b]>m.damage[v][b];});
    }
    return m;
}
int main(){
    std::mt19937 rnd(804959);
    int stable=0,cyclic=0,removed=0,cuts_found=0,cut_oracle=0;
    constexpr int NG=12000,NP=300,STEPS=450;
    for(int i=0;i<NG;++i){
        int n=3+rnd()%27;
        vector<int> ids(n);std::iota(ids.begin(),ids.end(),0);std::shuffle(ids.begin(),ids.end(),rnd);
        DependencyOrder d(ids);
        vector<vector<int>> base(n,vector<int>(n));
        int density=10+rnd()%65;
        for(int x=0;x<n;++x)for(int y=x+1;y<n;++y)if(rnd()%100<density) {
            int m=1+rnd()%6;
            base[ids[x]][ids[y]]=m;
            for(int i=0;i<m;++i)d.change(ids[x],ids[y],1);
        }
        auto want=base;
        for(int x=0;x<n;++x)for(int y=0;y<n;++y)if(want[x][y]&&rnd()%6==0)
            want[x][y]=0,++removed;
        const int sr=1+rnd()%(n-1),tr=rnd()%sr,s=ids[sr],t=ids[tr];
        want[s][t]=1;
        int visits=0;
        bool got=d.search(s,t,[&](int u,int v){return want[u][v]>0;},visits);
        assert(got==dag(want));
        if(got){
            d.stable_after(s,t);++stable;
            for(int u=0;u<n;++u)for(int v=0;v<n;++v)
                if(want[u][v])assert(d.rank[u]<d.rank[v]);
        } else {
            ++cyclic;
            if(i<4200) {
                auto got=d.single_cuts(t,s,[&](int a,int b){return want[a][b]>0;});
                vector<std::pair<int,int>> expected;
                for(int a=0;a<n;++a)for(int b=0;b<n;++b)if(want[a][b]&&!(a==s&&b==t)){
                    int saved=want[a][b];want[a][b]=0;
                    if(dag(want))expected.emplace_back(a,b);
                    want[a][b]=saved;
                    ++cut_oracle;
                }
                std::sort(got.begin(),got.end());assert(got==expected);
                cuts_found+=got.size();
            }
        }
    }
    for(int i=0;i<NP;++i){
        auto m=make(5+rnd()%18,rnd);
        vector<int> a(m.owner.size(),-1);
        auto order=m.greedy(a);
        DagSearch st(m,order,a);
        assert(st.verify()&&st.total==replay(m,m.commands(order,a)));
        for(int z=0;z<STEPS;++z){
            int box=rnd()%(m.n+1)-1,j=rnd()%a.size();
            if(z%7==0)st.adjacent(rnd()%(m.n-1),3.0);
            else st.move(j,box,i%4,3.0);
            assert(st.verify());
        }
        assert(st.best==replay(m,m.commands(st.best_order,st.best_alloc)));
    }
    int evaluated=0;
    for(int i=0;i<3600;++i) {
        auto m=make(8,rnd);
        std::vector<int> a(m.owner.size(),-1),order(m.n);
        std::iota(order.begin(),order.end(),0);
        DagSearch st(m,order,a);
        vector<int> j(a.size());std::iota(j.begin(),j.end(),0);std::shuffle(j.begin(),j.end(),rnd);
        j.resize(std::min<int>(j.size(),rnd()%12));
        const int b=rnd()%m.n,H=m.hardness[b],q=1<<j.size();
        int brute=H;
        for(int mask=0;mask<q;++mask) {
            int dam=0,cost=0;
            for(int k=0;k<int(j.size());++k)if(mask>>k&1){dam+=m.damage[m.owner[j[k]]][b];++cost;}
            brute=std::min(brute,cost+std::max(0,H-dam));
            ++evaluated;
        }
        auto k=j;assert(st.normalize(b,k)==brute);
    }
    std::cout<<"Kahn "<<NG<<" stable "<<stable<<" cycles "<<cyclic<<" removed "<<removed
        <<"; cut-oracle removals "<<cut_oracle<<", valid single cuts "<<cuts_found<<"; full-state checks "<<NP*STEPS<<"; charge subsets "<<evaluated<<" for 3600 hands-on costs\n";
}
