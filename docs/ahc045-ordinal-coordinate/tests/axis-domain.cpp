#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include "../library/integer-distance-axis-domain.hpp"
using namespace std;
using namespace ahc045_axis;
using P=array<int,2>;
using E=pair<int,int>;
static E edge(int a,int b){return minmax(a,b);}
static int slow(const P& a,const P& b){
    int d=0;
    int q=(a[0]-b[0])*(a[0]-b[0])+(a[1]-b[1])*(a[1]-b[1]);
    while((d+1)*(d+1)<=q)++d;
    return d;
}
static vector<E> query(const vector<P>& p, const vector<int>& q){
    vector<tuple<int,int,int>> e;
    for(int x:q)for(int y:q)if(x<y)e.emplace_back(slow(p[x],p[y]),x,y);
    sort(e.begin(),e.end());
    vector<int> par(p.size());iota(par.begin(),par.end(),0);
    auto f=[&](int x){while(par[x]!=x)x=par[x]=par[par[x]];return x;};
    vector<E> answer;
    for(auto [d,u,v]:e){
        int a=f(u),b=f(v);
        if(a!=b){par[a]=b;answer.emplace_back(u,v);}
    }
    sort(answer.begin(),answer.end());
    return answer;
}
static vector<pair<E,E>> clauses(const vector<int>& part,const vector<E>& tree,int n){
    vector<vector<int>> g(n);
    for(auto [x,y]:tree){g[x].push_back(y);g[y].push_back(x);}
    vector<pair<E,E>> out;
    for(int a:part){
        vector<E> path;
        auto rec=[&](auto&& self,int v,int parent)->void{
            if(v>a&&path.size()>1)for(E small:path)out.emplace_back(small,edge(v,a));
            for(int u:g[v])if(u!=parent){
                path.push_back(edge(u,v));self(self,u,v);path.pop_back();
            }
        };
        rec(rec,a,-1);
    }
    sort(out.begin(),out.end());out.erase(unique(out.begin(),out.end()),out.end());
    return out;
}
int main(){
    long long single=0,two_count=0,ties=0,checked=0,overs=0,matched=0,rejected=0;
    mt19937 rng(608649513);
    // Real-sized integer overflow and floor/square endpoints.
    for(int a=0;a<=15000;++a)for(int x:{-1,0,1,2*a,2*a+1}){
        long long q=1LL*a*a+x;
        if(q<0)continue;
        i64 d=isqrt(q);assert(d*d<=q && (d+1)*(d+1)>q);
    }
    // Exhaustive one-varying-edge directions on small signed coordinates.
    for(int v=-3;v<=3;++v)for(int y=-4;y<=4;++y)for(int k=-1;k<=6;++k)
      for(int before=0;before<2;++before){
        Domain set(-9,9);
        if(before)set.require_at_most(v,y,k);else set.require_at_least(v,y,k);
        auto band=set.ranges();
        for(int u=-9;u<=9;++u){
            int d=slow({u,y},{v,0});
            bool ok=before?d<=k:d>=k;
            bool predicted=any_of(band.begin(),band.end(),[&](E a){return a.first<=u&&u<=a.second;});
            assert(ok==predicted);
            ++single;
        }
    }
    // Exhaustive both-varying-edge test, including both canonical tie directions.
    for(int s=-4;s<=4;++s)for(int l=-4;l<=4;++l)
      for(int b=-4;b<=4;++b)for(int c=-4;c<=4;++c)
       for(int delta=0;delta<2;++delta){
        Domain z(-9,9);z.require_order(s,b,l,c,delta);
        auto r=z.ranges();
        for(int u=-9;u<=9;++u){
            const int a=slow({u,0},{s,b}),bb=slow({u,0},{l,c});
            bool expected=(a+delta<=bb);
            bool predicted=any_of(r.begin(),r.end(),[&](E a){return a.first<=u&&u<=a.second;});
            assert(!expected||predicted);
            ++two_count;ties+=a==bb;
        }
    }
    // Randomized actual MST query comparison: preserving the clauses exactly
    // iff the independently recomputed canonical MST response stays identical.
    for(int instance=0;instance<1200;++instance){
        const int n=4+rng()%9;
        vector<P> p(n),low(n),high(n);
        for(int v=0;v<n;++v)for(int a=0;a<2;++a){
            low[v][a]=int(rng()%18)-9;high[v][a]=low[v][a]+rng()%12;
            p[v][a]=low[v][a]+rng()%(high[v][a]-low[v][a]+1);
        }
        vector<vector<int>> qs;vector<vector<E>> trees;vector<pair<E,E>> constraints;
        for(int i=0;i<6;++i){
            vector<int> q(n);iota(q.begin(),q.end(),0);shuffle(q.begin(),q.end(),rng);
            q.resize(3+rng()%(n-2));qs.push_back(q);trees.push_back(query(p,q));
            auto add=clauses(q,trees.back(),n);constraints.insert(constraints.end(),add.begin(),add.end());
        }
        for(int step=0;step<40;++step){
            const int v=rng()%n,axis=rng()&1,other=1-axis;
            Domain dom(low[v][axis],high[v][axis]);
            for(auto [s,l]:constraints){
                bool sv=s.first==v||s.second==v,lv=l.first==v||l.second==v;
                int si=s.first^s.second^v,li=l.first^l.second^v;
                int delta=s>l;
                if(sv&&lv)dom.require_order(p[si][axis],p[si][other]-p[v][other],
                      p[li][axis],p[li][other]-p[v][other],delta);
                else if(sv)dom.require_at_most(p[si][axis],p[si][other]-p[v][other],slow(p[l.first],p[l.second])-delta);
                else if(lv)dom.require_at_least(p[li][axis],p[li][other]-p[v][other],slow(p[s.first],p[s.second])+delta);
            }
            auto raw=dom.ranges();vector<int> good;
            int previous=p[v][axis];
            for(int t=low[v][axis];t<=high[v][axis];++t){
                p[v][axis]=t;bool valid=true;
                for(int i=0;i<int(qs.size());++i)valid&=query(p,qs[i])==trees[i];
                bool clause=all_of(constraints.begin(),constraints.end(),[&](auto v){
                   auto [s,l]=v;return pair{slow(p[s.first],p[s.second]),s}<pair{slow(p[l.first],p[l.second]),l};
                });
                bool propose=any_of(raw.begin(),raw.end(),[&](E a){return a.first<=t&&t<=a.second;});
                assert(clause==valid && (!valid||propose));
                if(valid){good.push_back(t);++matched;}
                else if(propose)++overs;
                else ++rejected;
                ++checked;
            }
            assert(find(good.begin(),good.end(),previous)!=good.end());
            p[v][axis]=good[rng()%good.size()];
        }
    }
    cout<<"one "<<single<<" pair "<<two_count<<" raw_ties "<<ties<<" oracle_axes "<<checked
        <<" accepted "<<matched<<" superset_rejections "<<overs<<" excluded "<<rejected<<'\n';
}
