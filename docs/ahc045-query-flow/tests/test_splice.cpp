#pragma GCC optimize("O3")
#include "../library/certified_query_splice.hpp"
#include <vector>
#include <iostream>
#include <random>
#include <cmath>
#include <numeric>
#include <tuple>
using namespace std;
using namespace ahc_query_splice;
int main(){
    mt19937 rng(4712479);
    int total=0,dirty=0,strict=0,zero=0,disc=0,distinct=0;
    for(int test=0;test<18000;++test){
        const int n=test%450==0?800:3+rng()%60,k=min(n,3+int(rng()%13));
        vector<Edge> xy(n),ed;vector<int> ids(n);iota(ids.begin(),ids.end(),0);
        vector<Edge> alternatives;
        for(int i=0;i<n;++i){
            xy[i]={rng()%55,rng()%55};
            if(i)ed.emplace_back(i,rng()%i);
        }
        shuffle(ids.begin(),ids.end(),rng);ids.resize(k);
        auto w=[&](Edge e){auto [a,b]=e;const int dx=xy[a].first-xy[b].first,dy=xy[a].second-xy[b].second;return int(sqrt(double(dx*dx+dy*dy)));};
        auto rank=[&](Edge e){e=normalized(e);return tuple{w(e),e.first,e.second};};
        for(int i=0;i<k;++i)for(int j=0;j<i;++j)alternatives.push_back(normalized({ids[i],ids[j]}));
        sort(alternatives.begin(),alternatives.end(),[&](auto a,auto b){return rank(a)<rank(b);});
        vector<Edge> ret;
        vector<int> d(n);iota(d.begin(),d.end(),0);
        auto rt=[&](int u){while(d[u]!=u)u=d[u];return u;};
        for(auto e:alternatives)if(rt(e.first)!=rt(e.second)){d[rt(e.first)]=rt(e.second);ret.push_back(e);}
        assert(ret.size()==size_t(k-1));
        int det=0,in=0;
        for(auto e:ed)if(find(ids.begin(),ids.end(),e.first)!=ids.end()&&find(ids.begin(),ids.end(),e.second)!=ids.end()){
            ++in;det+=find(ret.begin(),ret.end(),normalized(e))==ret.end();
        }
        auto tx=plan(n,ed,ids,ret,[&](int a,int b){return float(w({a,b}));});
        assert(int(tx.size())==det);dirty+=det;distinct+=det>1;disc+=in!=k-1&&det>0;total++;
        auto original=ed;
        for(auto x:tx){
            const auto q=normalized(ed[x.slot]),f=normalized(ret[x.oracle_slot]);
            assert(rank(f)<rank(q));strict+=w(f)<w(q);zero+=w(f)==w(q);
            // Independent BFS verifies that the new edge actually reconnects
            // the two components, not merely that its true weight is cheaper.
            vector<vector<int>> graph(n);
            for(int i=0;i<n-1;++i)if(i!=x.slot){
                auto [a,b]=ed[i];graph[a].push_back(b);graph[b].push_back(a);
            }
            vector<int> stack{f.first};vector<unsigned char> seen(n);seen[f.first]=1;
            while(!stack.empty()){
                int v=stack.back();stack.pop_back();
                for(int a:graph[v])if(!seen[a])seen[a]=1,stack.push_back(a);
            }
            assert(!seen[f.second]&&seen[q.first]!=seen[q.second]);ed[x.slot]=f;
        }
        iota(d.begin(),d.end(),0);
        for(auto [a,b]:ed){assert(rt(a)!=rt(b));d[rt(a)]=rt(b);}
        for(int i=1;i<n;++i)assert(rt(0)==rt(i));
    }
    cout<<total<<" randomized trees, "<<dirty<<" witnessed exchanges ("<<strict<<" shorter, "<<zero<<" ties), "<<distinct<<" multi-cut queries, "<<disc<<" disconnected old induced subgraphs.\n";
}
