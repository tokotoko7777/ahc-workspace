#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;
// Query-local canonical comparisons, composed only in their proven direction.
struct Kernel {
    int n,m,L;
    vector<pair<int,int>> p;
    vector<vector<int>> g,t;
    vector<int> owner,seen,label;
    vector<vector<int>> before;
    vector<uint16_t> costs;
    int epoch=0;
    int code(int x,int y) const {if(x>y)swap(x,y);return x*n+y;}
    Kernel(int n,int m,int l):n(n),m(m),L(l),p(n),g(m),t(m),owner(n),seen(n*n),label(n*n),before(n*n),costs(n*n){}
    uint16_t pred(int e){
        if(!costs[e]){
            auto [x,y]=p[e/n];auto [u,v]=p[e%n];
            const int dx=x-u,dy=y-v;costs[e]=1+int(sqrt(double(dx*dx+dy*dy)));
        }
        return costs[e]-1;
    }
    void ingest(const vector<int>& q,const vector<pair<int,int>>& edges){
        vector<vector<int>> adj(q.size());
        auto local=[&](int x){auto it=find(q.begin(),q.end(),x);assert(it!=q.end());return it-q.begin();};
        for(auto [a,b]:edges){
            const int x=local(a),y=local(b);
            adj[x].push_back(y);adj[y].push_back(x);
        }
        vector<int> path;
        for(int i=0;i<(int)q.size();++i){
            auto go=[&](auto&& self,int u,int par)->void{
                if(u>i&&path.size()>=2){
                    int e=code(q[i],q[u]);assert(e<n*n);
                    before[e].insert(before[e].end(),path.begin(),path.end());
                }
                for(int v:adj[u])if(v!=par){
                    path.push_back(code(q[u],q[v]));self(self,v,u);path.pop_back();
                }
            };
            go(go,i,-1);
        }
    }
    void dedup(){
        for(auto& w:before){
            if(w.size()<=1)continue;
            sort(w.begin(),w.end());
            w.erase(unique(w.begin(),w.end()),w.end());
        }
    }
    struct Answer{vector<vector<int>> result;vector<array<int,6>> log;int64_t checked=0;int blocks=0;bool limited=false;};
    Answer run(int depth,int64_t work) {
        Answer a; a.result=t;
        vector<vector<int>> adj(n);
        vector<int> parent(n),tin(n),tout(n);
        const int swap_cap=200;
        for(int z=0;z<m;++z){
            if(int(g[z].size())<=L)continue;
            ++a.blocks;
            while(a.log.size()<swap_cap){
                for(int v:g[z])adj[v].clear();
                for(int e:a.result[z]){
                    auto x=e/n,y=e%n;
                    adj[x].push_back(y);adj[y].push_back(x);
                }
                int clk=0;
                auto dfs=[&](auto&& self,int v,int pr)->void{
                    parent[v]=pr;tin[v]=clk++;
                    for(int w:adj[v])if(w!=pr)self(self,w,v);
                    tout[v]=clk;
                };
                dfs(dfs,g[z][0],-1);
                assert(clk==(int)g[z].size());
                tuple<int,int,int,int> best{INT_MAX,INT_MAX,INT_MAX,INT_MAX};
                int slot=-1,next=-1,dep=0,via=-1;
                for(int i=0;i<(int)a.result[z].size()&&a.checked<work;++i){
                    int e=a.result[z][i],u=e/n,v=e%n;
                    const int lower=(parent[u]==v)?u:v;
                    const auto is_inside=[&](int x){return tin[lower]<=tin[x]&&tin[x]<tout[lower];};
                    ++epoch;
                    auto check=[&](int f,int p,int d){
                        assert(++a.checked>0);
                        if(seen[f]==epoch)return;
                        seen[f]=epoch;
                        const int x=f/n,y=f%n;
                        if(owner[x]!=z||owner[y]!=z||is_inside(x)==is_inside(y))return;
                        const auto merit=tuple{int(pred(f))-int(pred(e)),d,f,e};
                        if(merit<best)best=merit,slot=i,next=f,dep=d,via=p;
                    };
                    for(int f:before[e]){
                        if(a.checked>=work)break;
                        check(f,-1,1);
                    }
                    if(depth>=2)for(int mid:before[e]){
                        if(a.checked>=work)break;
                        for(int f:before[mid]){
                            if(a.checked>=work)break;
                            check(f,mid,2);
                        }
                    }
                }
                if(slot<0)break;
                const int old=a.result[z][slot];
                assert(old!=next);
                a.result[z][slot]=next;
                a.log.push_back({z,old,next,dep,via,get<0>(best)});
                if(a.checked>=work)break;
            }
            if(a.checked>=work||a.log.size()>=swap_cap){a.limited=true;break;}
        }
        return a;
    }
};
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    assert(argc==3);
    int mode=atoi(argv[1]);int64_t work=atoll(argv[2]);
    assert(mode>=1&&mode<=2&&work>0);
    int n,m,L;if(!(cin>>n>>m>>L))return 1;
    assert(n>=3&&n<=800&&L>=3&&L<=15);
    Kernel k(n,m,L);
    for(auto& [a,b]:k.p)cin>>a>>b;
    for(int j=0;j<m;++j){
        int s;cin>>s;assert(s>=1);
        auto& g=k.g[j];auto& t=k.t[j];g.resize(s);t.resize(s-1);
        for(int& v:g){cin>>v;k.owner[v]=j;}
        for(int& e:t){int a,b;cin>>a>>b;e=k.code(a,b);}
    }
    int count;cin>>count;
    assert(0<=count&&count<=400);
    for(int i=0;i<count;++i){
        int s;cin>>s;assert(2<=s&&s<=L);
        vector<int> q(s);for(auto& v:q)cin>>v;
        vector<pair<int,int>> e(s-1);for(auto& [a,b]:e)cin>>a>>b;
        k.ingest(q,e);
    }
    k.dedup();
    const auto r=k.run(mode,work);
    cout<<r.log.size()<<' '<<r.checked<<' '<<r.blocks<<' '<<r.limited<<'\n';
    for(auto& z:r.log)cout<<z[0]<<' '<<z[1]<<' '<<z[2]<<' '<<z[3]<<' '<<z[4]<<' '<<z[5]<<'\n';
    for(auto& row:r.result){
        cout<<row.size();for(int u:row)cout<<' '<<u;cout<<'\n';
    }
}

