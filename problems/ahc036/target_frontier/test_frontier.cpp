#define AHC036_FRONTIER_TEST
#include "target_frontier.cpp"
#include <deque>

using namespace std;
using frontier::Graph;
using frontier::invalid;

int explicit_search(const Graph& g,const vector<int>& a,int cap,const vector<int>& tasks) {
    const int n=g.size(),w=int(a.size())-cap+2,T=tasks.size();
    vector<vector<bool>> green(w,vector<bool>(n));
    for(int i=1;i<w;++i)for(int j=0;j<cap;++j)green[i][a[i-1+j]]=true;
    auto index=[&](int k,int v,int b){return (k*n+v)*w+b;};
    vector<int> dist((T+1)*n*w,invalid);
    deque<array<int,4>> pq;
    auto offer=[&](int k,int v,int b,int d,int cost){
        auto &x=dist[index(k,v,b)];
        if(x<=d)return;
        x=d;
        if(cost)pq.push_back({k,v,b,d});
        else pq.push_front({k,v,b,d});
    };
    offer(!tasks.empty()&&tasks[0]==0,0,0,0,0);
    while(!pq.empty()){
        auto [k,v,b,d]=pq.front();pq.pop_front();
        if(d!=dist[index(k,v,b)])continue;
        if(k==T)return d;
        for(int u:g[v])if(green[b][u])offer(k+(u==tasks[k]),u,b,d,0);
        for(int c=1;c<w;++c)if(c!=b)offer(k,v,c,d+1,1);
    }
    return invalid;
}

void verify(const Graph& g,const vector<int>& a,int cap,const vector<int>& goals,const Plan& p) {
    assert(p.source==a);
    assert(p.actions.size()<=100000);
    int v=0,m=(!goals.empty()&&goals[0]==0),c=0;
    vector<int> active(cap,-1);
    for(auto h:p.actions) {
        if(h.length){
            ++c;assert(h.length==cap&&h.b==0&&h.a>=0&&h.a+cap<=int(a.size()));
            copy(a.begin()+h.a,a.begin()+h.a+cap,active.begin());
        }else{
            assert(find(g[v].begin(),g[v].end(),h.a)!=g[v].end());
            assert(find(active.begin(),active.end(),h.a)!=active.end());
            v=h.a;
            if(m<int(goals.size())&&v==goals[m])++m;
        }
    }
    assert(m==int(goals.size())&&c==p.signals);
}

int main() {
    auto forever=Clock::time_point::max();
    Graph chain{{1},{0,2},{1}};
    vector<int> a{0,1,2},q{1,2};
    auto greedy=window_route(chain,q,a,2,forever);
    auto whole=frontier::plan_trip(chain,q,a,2,forever);
    assert(greedy.signals==2&&whole.signals==1);
    verify(chain,a,2,q,whole);
    mt19937 rng(360684);
    int finite=0,wins=0,max_gap=0,not_cover=0;
    for(int j=0;j<4600;++j){
        const int n=2+rng()%8;Graph g(n);
        auto edge=[&](int v,int u){g[u].push_back(v);g[v].push_back(u);};
        for(int v=1;v<n;++v)edge(v,rng()%v);
        for(int v=0;v<n;++v)for(int u=v+1;u<n;++u)
            if(rng()%4==0&&find(g[v].begin(),g[v].end(),u)==g[v].end())edge(v,u);
        vector<int> a(n);
        if(j%6){iota(a.begin(),a.end(),0);shuffle(a.begin(),a.end(),rng);}
        else for(auto& a_i:a)a_i=rng()%n;
        for(int dup=rng()%5;dup>0;--dup)a.push_back(rng()%n);
        const int cap=1+rng()%a.size();
        vector<int> goals(1+rng()%8);
        int last=0;
        for(int& u:goals){u=rng()%(n-1);if(u>=last)++u;last=u;}
        const int ordinary=explicit_search(g,a,cap,goals);
        const auto p=frontier::plan_trip(g,goals,a,cap,forever);
        assert(p.signals==ordinary);
        if(ordinary==invalid){++not_cover;continue;}
        ++finite;verify(g,a,cap,goals,p);
        const auto greedy=window_route(g,goals,a,cap,forever);
        assert(greedy.signals>=ordinary&&greedy.signals<invalid);
        verify(g,a,cap,goals,greedy);
        wins+=greedy.signals>ordinary;
        max_gap=max(max_gap,greedy.signals-ordinary);
    }
    cout<<"3-city fixture: 2 -> 1\n"
        <<"Exact: 4600/4600, legal finite "<<finite<<", no trip "<<not_cover
        <<", greedy strictly worse "<<wins<<", max gap "<<max_gap<<'\n';
}
