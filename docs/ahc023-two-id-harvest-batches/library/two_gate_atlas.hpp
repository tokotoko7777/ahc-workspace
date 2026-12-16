#pragma once
// https://github.com/tokotoko7777/ahc-workspace
// One nonnegative blocker ID per closed cell and at most one cell per ID.
#include <algorithm>
#include <cassert>
#include <vector>
#include <array>
#include <utility>
namespace ahc_two_gate {
using IdPair=std::pair<int,int>;
struct RouteOptions {
    bool free=false;
    std::vector<int> single;
    std::vector<IdPair> chain;
};
class Atlas {
    const std::vector<std::vector<int>>* edges_=nullptr;
    int entrance=-1,component=-1;
    std::vector<int> label,owner;
    std::vector<std::vector<int>> touch;
    std::vector<std::array<int,4>> adjacent;
    std::vector<unsigned char> degree,front;
    std::vector<RouteOptions> options;
public:
    Atlas()=default;
    Atlas(const std::vector<std::vector<int>>& graph,int root,
          const std::vector<int>& off,bool emitOptions=true) {
        const int n=graph.size();assert(n==int(off.size()));
        edges_=&graph;entrance=root;owner=off;label.assign(n,-1);
        degree.assign(n,0);front.assign(n,0);adjacent.resize(n);
        std::vector<int> q(n);int count=0;
        for(int v=0;v<n;++v)if(off[v]<0&&label[v]<0){
            int sz=1;q[0]=v;label[v]=count;
            for(int i=0;i<sz;++i)for(int w:graph[q[i]])if(off[w]<0&&label[w]<0){
                label[w]=count;q[sz++]=w;
            }
            ++count;
        }
        component=label[root];
        touch.resize(count);
        for(int v=0;v<n;++v)if(off[v]>=0){
            for(int w:graph[v])if(label[w]>=0){
                const int c=label[w];auto& ar=adjacent[v];
                assert(degree[v]<=4);
                if(std::find(ar.begin(),ar.begin()+degree[v],c)==ar.begin()+degree[v]){
                    assert(degree[v]<4);
                    ar[degree[v]++]=c;touch[c].push_back(v);
                    if(c==component)front[v]=1;
                }
            }
            if(v==root)front[v]=1;
        }
        if(!emitOptions)return;
        options.resize(count+n);
        if(component>=0)options[component].free=true;
        std::vector<std::vector<int>> near(n);
        // Links need not be physical edges: one already-open component can
        // act as a wire between two closed cells. Only generate edges from a
        // closed vertex the entrance could already reach by opening it alone.
        for(int a=0;a<n;++a)if(front[a]){
            for(int b:graph[a])if(off[b]>=0&&!front[b])near[b].push_back(a);
            for(int j=0;j<degree[a];++j)for(int b:touch[adjacent[a][j]])if(!front[b]){
                near[b].push_back(a);
            }
        }
        auto tidy=[](auto& x){
            std::sort(x.begin(),x.end());x.erase(std::unique(x.begin(),x.end()),x.end());
        };
        for(int v=0;v<n;++v)if(off[v]>=0){
            auto& opt=options[count+v];
            if(front[v])opt.single.push_back(off[v]);
            else {
                tidy(near[v]);
                for(int w:near[v])opt.chain.push_back(std::minmax(off[v],off[w]));
                tidy(opt.chain);
            }
        }
        for(int c=0;c<count;++c)if(c!=component){
            auto& a=options[c];
            for(int v:touch[c]){
                const auto& b=options[count+v];
                if(front[v])a.single.push_back(owner[v]);
                else a.chain.insert(a.chain.end(),b.chain.begin(),b.chain.end());
            }
            tidy(a.single);tidy(a.chain);
        }
    }
    const RouteOptions& route(int v)const{
        return options[label[v]<0?int(touch.size())+v:label[v]];
    }
    bool wall(int v)const{return owner[v]>=0;}
    int cellOwner(int v)const{return owner[v];}
    template<class V> bool reaches(int v,int idA,int idB,const V& idCell)const {
        auto actual=[&](int id){
            if(id<0)return -1;
            const int w=idCell[id];
            return w>=0&&owner[w]==id?w:-1;
        };
        int a=actual(idA), b=actual(idB);
        if(component<0 && a!=entrance && b!=entrance)return false;
        if(component>=0&&label[v]==component)return true;
        auto leads=[&](int w,int z){
            if(w<0)return false;
            if(w==z)return true;
            const int c=label[z];
            if(c<0)return false;
            const auto& adj=adjacent[w];
            return std::find(adj.begin(),adj.begin()+degree[w],c)!=adj.begin()+degree[w];
        };
        const bool first=a>=0&&front[a], second=b>=0&&front[b];
        if((first&&leads(a,v))||(second&&leads(b,v)))return true;
        if(a<0||b<0||!(first||second)||a==b)return false;
        if(!leads(first?b:a,v) && !(first&&second))return false;
        if(first&&second)return false; // the direct test already covered both.
        const auto& g=(*edges_)[a];
        bool link=std::find(g.begin(),g.end(),b)!=g.end();
        if(!link)for(int i=0;i<degree[a];++i)for(int j=0;j<degree[b];++j)
            link|=adjacent[a][i]==adjacent[b][j];
        return link&&leads(first?b:a,v);
    }
};
}
