#pragma once
#include "strip48.hpp"

namespace pathdose48 {
using namespace std;
struct Layout {
    int n=0,spine=0;
    vector<vector<int>> paths;
};
/// Independent colored paths, joined only through a port at the first cell.
/// Every other grid adjacency may remain a wall, even on folded paths.
static Layout path_layout(int n,int k,int q,int spine) {
    assert(0<=spine&&spine<n&&q>0);
    Layout b{n,spine,{}};
    for(auto [dir,w]:array<pair<int,int>,2>{{{-1,spine},{1,n-1-spine}}}){
        if(!w)continue;
        const int height=(q+w-1)/w;
        for(int r=0;r+height<=n&&int(b.paths.size())<k;r+=height){
            vector<int> p;p.reserve(q);
            for(int a=0;a<q;++a){
                const int dr=a/w,j=a%w;
                const int col=spine+dir*(1+((dr&1)?w-1-j:j));
                p.push_back((r+dr)*n+col);
            }
            b.paths.push_back(move(p));
        }
    }
    return b;
}
static Layout choose_layout(int n,int k,int q) {
    Layout a{n,0,{}};
    for(int c=0;c<n;++c){
        auto b=path_layout(n,k,q,c);
        if(b.paths.size()>a.paths.size())a=move(b);
        if(int(a.paths.size())==k)break;
    }
    return a;
}
template<class Plate>
void emit(Plate& p,const strip48::Size& s,const Layout& g){
    const int n=p.N,q=p.q;
    assert(g.n==p.N&&int(g.paths.size())==p.K);
    p.horiz.assign(n,vector<int>(n-1,1));p.vert.assign(n-1,vector<int>(n,1));
    p.ops.clear();p.ops.reserve(s.ops);p.pours=p.used=0;p.count=s.units;
    p.ready.assign(p.K,q);p.awake.assign(p.K,false);
    for(int r=0;r+1<n;++r)p.vert[r][g.spine]=0;
    const auto open=[&](int a,int b){
        int r=a/n,c=a%n,x=b/n,y=b%n;
        assert(abs(r-x)+abs(c-y)==1);
        (r==x?p.horiz[r][min(c,y)]:p.vert[min(r,x)][c])=0;
    };
    const auto edge=[&](int a,int b){
        int r=a/n,c=a%n,x=b/n,y=b%n;
        assert(abs(r-x)+abs(c-y)==1);
        p.edge(r,c,x,y);
    };
    const auto inlet=[&](int a){return a/n*n+g.spine;};
    const auto pour_in=[&](int a,int k){p.pour(a/n,a%n,k);};
    const auto serve=[&](){p.ops.push_back({2,0,g.spine,0,0});};
    vector<bool> all(n*n,false);
    for(int k=0;k<p.K;++k)if(s.units[k]){
        ++p.used;
        const auto& row=g.paths[k];
        assert(int(row.size())==q&&abs(row[0]%n-g.spine)==1);
        for(int j=0;j<q;++j){
            int u=row[j];assert(u>=0&&u<n*n&&u%n!=g.spine&&!all[u]);all[u]=true;
            if(j)open(row[j-1],u);
        }
    }
    vector<int> remaining=s.units,used_now(p.K),chosen;chosen.reserve(min(q,p.K));
    for(int t=0;t<p.H;++t){
        const auto& recipe=p.recipes[t];
        if(recipe[0]==255){p.pour(0,g.spine,recipe[1]);serve();continue;}
        chosen.clear();
        for(int j=0;j<q;++j){int k=recipe[j];if(!used_now[k]++)chosen.push_back(k);}
        for(int k:chosen){
            const auto& row=g.paths[k];
            const int first=q-p.ready[k],last=first+used_now[k]-1;
            assert(0<=first&&last<q);
            if(!p.awake[k]){
                assert(first==0);p.awake[k]=true;
                pour_in(row[0],k);
            }
            if(last+1<q)edge(row[last],row[last+1]);
            edge(first?row[first-1]:inlet(row[0]),row[first]);
            p.ready[k]-=used_now[k];remaining[k]-=used_now[k];used_now[k]=0;
        }
        serve();
        for(int k:chosen)if(!p.ready[k]&&remaining[k]>0){
            const int a=g.paths[k][0];edge(a,inlet(a));pour_in(a,k);p.ready[k]=q;
        }
    }
    assert(p.pours==s.pours&&int(p.ops.size())==s.ops);
}
} // namespace pathdose48
