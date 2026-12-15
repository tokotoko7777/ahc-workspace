#pragma GCC optimize("O3")
#include "certified_mst.hpp"
#include <iostream>
#include <numeric>
#include <random>
#include <set>

using namespace std;
using namespace certified_mst;

struct Dsu {
    vector<int> p;
    Dsu(int n):p(n) {iota(p.begin(),p.end(),0);}
    int root(int x) {return p[x]==x?x:p[x]=root(p[x]);}
    bool join(int x,int y) {
        x=root(x);y=root(y);
        if(x==y) return false;
        p[x]=y;return true;
    }
};

vector<Edge> kruskal(const vector<int>& part,int n,const vector<int>& real) {
    vector<tuple<int,int,int>> raw;
    for(int a:part) for(int b:part) if(a<b) raw.emplace_back(real[a*n+b],a,b);
    sort(raw.begin(),raw.end());
    Dsu d(n);
    vector<Edge> tree;
    for(auto [w,a,b]:raw) if(d.join(a,b)) tree.emplace_back(a,b);
    return tree;
}

void witnesses(const vector<int>& part,int n,const vector<int>& real,vector<Edge>& proof) {
    const auto tree=kruskal(part,n,real);
    vector<vector<int>> adjacency(n);
    set<Edge> in_tree;
    for(auto [a,b]:tree) {
        adjacency[a].push_back(b);adjacency[b].push_back(a);
        in_tree.emplace(a,b);
    }
    for(int a:part) for(int b:part) if(a<b && !in_tree.contains({a,b})) {
        // Find a path by BFS, independently from the production DFS.
        vector<int> prev(n,-1),q={a};
        prev[a]=a;
        for(size_t f=0;f<q.size()&&prev[b]<0;++f) {
            for(int v:adjacency[q[f]]) if(prev[v]<0) {
                prev[v]=q[f];q.push_back(v);
            }
        }
        assert(prev[b]>=0);
        int e=edge_id(a,b,n);
        for(int v=b;v!=a;v=prev[v]) {
            int f=edge_id(v,prev[v],n);
            assert(pair(real[f],f)<pair(real[e],e));
            proof.emplace_back(e,f);
        }
    }
}

int inspect(const vector<Edge>& tree,int n,const vector<int>& weights) {
    assert(tree.size()==size_t(n-1));
    Dsu d(n);
    int sum=0;
    for(auto [x,y]:tree) {
        assert(0<=x&&x<n&&0<=y&&y<n&&d.join(x,y));
        sum+=weights[edge_id(x,y,n)];
    }
    return sum;
}

int main() {
    {
        // Two earlier edges are internal to the cut. The only usable edge is 2-3.
        vector<int> xy={0,5,2,3};
        vector<int> true_cost(16);
        vector<float> proxy(16,1);
        for(int a=0;a<4;++a) for(int b=a+1;b<4;++b) true_cost[4*a+b]=abs(xy[a]-xy[b]);
        vector<int> whole={0,1,2,3};
        vector<Edge> src={{0,1},{0,2},{1,3}},proof;
        witnesses(whole,4,true_cost,proof);
        sort(proof.begin(),proof.end());
        WitnessIndex index(4,proof);
        vector<Edge> trace;
        const auto z=repair(4,whole,src,proxy,index,Clock::time_point::max(),&trace);
        assert(z.swaps==1&&z.remaining==0&&trace==vector<Edge>({{1,11}}));
        assert(inspect(src,4,true_cost)==5);
    }
    mt19937 rng(45'075'125);
    uint64_t exchange_count=0,equal=0,relayed=0,full=0;
    constexpr int tests=4600;
    for(int tr=0;tr<tests;++tr) {
        const int n=3+rng()%28;
        vector<int> all(n),xy(n),yy(n),real(n*n);
        vector<float> estimate(n*n);
        iota(all.begin(),all.end(),0);
        for(int i=0;i<n;++i) xy[i]=rng()%20,yy[i]=rng()%20;
        for(int i=0;i<n;++i) for(int j=i+1;j<n;++j) {
            int x=xy[i]-xy[j],y=yy[i]-yy[j];
            real[i*n+j]=tr%3==0 ? int(sqrt(x*x+y*y)) : tr%3==1 ? int(rng()%10) : 5;
            estimate[i*n+j]=rng()%41;
        }
        vector<Edge> proof;
        if(tr%5==0) {
            witnesses(all,n,real,proof);
            ++full;
        } else {
            int q=2+rng()%25;
            for(int t=0;t<q;++t) {
                auto part=all;
                shuffle(part.begin(),part.end(),rng);
                part.resize(3+rng()%(min(15,n)-2));
                witnesses(part,n,real,proof);
            }
        }
        sort(proof.begin(),proof.end());
        proof.erase(unique(proof.begin(),proof.end()),proof.end());
        WitnessIndex ix(n,proof);
        shuffle(all.begin(),all.end(),rng);
        vector<Edge> res,trace;
        for(int i=1;i<n;++i) res.emplace_back(all[i],all[rng()%i]);
        const auto old=res;
        auto z=repair(n,all,res,estimate,ix,Clock::time_point::max(),&trace);
        assert(z.dead==0&&z.remaining==0&&z.exhausted==0&&z.swaps==int(trace.size()));
        assert(inspect(res,n,real)<=inspect(old,n,real));
        if(tr%5==0) assert(inspect(res,n,real)==inspect(kruskal(all,n,real),n,real));
        relayed+=z.inserted_bad;
        auto tree=old;
        for(auto [e,f]:trace) {
            assert(pair(real[f],f)<pair(real[e],e));
            assert(binary_search(proof.begin(),proof.end(),Edge(e,f)));
            equal+=real[f]==real[e];
            int i=find_if(tree.begin(),tree.end(),[&](Edge g) {
                return edge_id(g.first,g.second,n)==e;
            })-tree.begin();
            assert(i<int(tree.size()));
            tree[i]={f/n,f%n};
            inspect(tree,n,real);
            ++exchange_count;
        }
        assert(tree==res);
    }
    cout<<"tests="<<tests<<" swaps="<<exchange_count<<" ties="<<equal
        <<" relays="<<relayed<<" full_query="<<full<<'\n';
}
