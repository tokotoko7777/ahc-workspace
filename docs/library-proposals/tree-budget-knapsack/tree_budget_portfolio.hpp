// https://github.com/tokotoko7777/ahc-workspace
#pragma once
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>

namespace portfolio {
template<int N,int K>
struct Forest {
    static constexpr int BAD=-1000000000;
    static_assert(N>=2&&K>=1&&K<=255);
    using Row=std::array<int,K+1>;
    struct Node {
        int parent=-2,cost=0,reward=0,units=0,unit_reward=0;
    };
    std::array<Node,N> node;
    // A value score is always exact for the specified frozen tree model.
    std::array<Row,N> down,outside;
    int root=N-1, reachable=0, best=BAD;
    std::array<int,N> forced_node{},forced_upgrade{};
    static Row unreachable(){Row a;a.fill(BAD);return a;}
    static Row identity(){auto a=unreachable();a[0]=0;return a;}
    static Row allow_skip(Row child){child[0]=std::max(child[0],0);return child;}
    static int max_score(const Row& a){return *std::max_element(a.begin(),a.end());}
    static Row bind(const Row& a,const Row& b){
        auto c=unreachable();
        for(int i=0;i<=K;++i)if(a[i]>BAD){
            for(int j=0;i+j<=K;++j)if(b[j]>BAD){
                c[i+j]=std::max(c[i+j],a[i]+b[j]);
            }
        }
        return c;
    }
    bool numeric_input()const{
        int64_t bound=0;
        for(const auto& v:node)if(v.parent!=-2){
            if(v.cost<0||v.units<0)return false;
            const auto abs64=[](int32_t x){return x>=0?int64_t(x):-int64_t(x);};
            const int slots=v.cost>K?0:std::min(v.units,K-v.cost);
            bound+=abs64(v.reward)+int64_t(slots)*abs64(v.unit_reward);
            if(bound>=-int64_t(BAD))return false;
        }
        return true;
    }
    Row local(int u,int minimum_upgrade=0)const{
        Row a=unreachable();
        const auto& v=node[u];
        assert(v.cost>=0&&v.units>=0);
        if(v.cost>K)return a;
        for(int z=minimum_upgrade;z<=std::min(v.units,K-v.cost);++z)
            a[v.cost+z]=v.reward+z*v.unit_reward;
        return a;
    }
    struct Certificate {
        std::array<uint8_t,N> selected{},upgrades{};
        int spent=0,value=BAD;
    };
    // Rebuild one optimum certificate after optionally committing a first
    // reachable node (or one upgrade on that node). The selected ancestor
    // chain is forced; an independent replay can authenticate this result.
    bool reconstruct(Certificate& cert,int forced=-1,bool upgrade=false)const{
        if(root<0||root>=N||node[root].parent!=-1||reachable<=0||forced<-1||
           (upgrade&&forced<0)||!numeric_input())return false;
        std::array<int,N> order,next,head,allocated;
        std::array<Row,N> table;
        std::array<bool,N> required{};
        int max_visit=N;
        for(int a=forced;a>=0;a=node[a].parent){
            if(a>=N||node[a].parent==-2||!max_visit--)return false;
            required[a]=true;
        }
        head.fill(-1);next.fill(-1);allocated.fill(-1);
        for(int u=0;u<N;++u)if(u!=root&&node[u].parent!=-2){
            const int p=node[u].parent;
            if(p<0||p>=N||p==u||node[p].parent==-2)return false;
            next[u]=head[p];head[p]=u;
        }
        int reached=1;order[0]=root;
        for(int f=0;f<reached;++f)for(int v=head[order[f]];v>=0;v=next[v]){
            if(reached>=N)return false;
            order[reached++]=v;
        }
        if(reached!=reachable)return false;
        const auto allowed=[&](int v){return required[v]?table[v]:allow_skip(table[v]);};
        for(int f=reached-1;f>=0;--f){
            const int u=order[f];
            table[u]=local(u,upgrade&&u==forced);
            for(int v=head[u];v>=0;v=next[v])table[u]=bind(table[u],allowed(v));
        }
        const int limit=int(std::max_element(table[root].begin(),table[root].end())-table[root].begin());
        cert={};cert.spent=limit;cert.value=table[root][limit];
        if(cert.value==BAD)return false;
        allocated[root]=limit;
        std::array<Row,N+1> pref;
        std::array<int,N> kids;
        for(int f=0;f<reached;++f){
            const int u=order[f];
            int left=allocated[u];
            if(left<0)continue;
            cert.selected[u]=1;
            pref[0]=local(u,upgrade&&u==forced);
            int k=0;
            for(int v=head[u];v>=0;v=next[v]){
                kids[k]=v;pref[k+1]=bind(pref[k],allowed(v));++k;
            }
            assert(pref[k][left]==table[u][left]);
            for(int i=k-1;i>=0;--i){
                const int v=kids[i];
                const auto row=allowed(v);
                int have=-1;
                for(int b=0;b<=left;++b)if(row[b]>BAD&&pref[i][left-b]>BAD&&
                    row[b]+pref[i][left-b]==pref[i+1][left]){have=b;break;}
                if(have<0)return false;
                if(have||required[v]||row[0]>0)allocated[v]=have;
                left-=have;
            }
            assert(left>=node[u].cost&&left-node[u].cost<=node[u].units);
            cert.upgrades[u]=uint8_t(left-node[u].cost);
        }
        if(forced>=0&&(!cert.selected[forced]||(upgrade&&!cert.upgrades[forced])))return false;
        return true;
    }
    bool go(){
        std::array<int,N> head,next,order;
        head.fill(-1);next.fill(-1);
        forced_node.fill(BAD);forced_upgrade.fill(BAD);
        reachable=0;best=BAD;
        if(root<0||root>=N||node[root].parent!=-1||!numeric_input())return false;
        int mentioned=1;
        for(int u=0;u<N;++u)if(u!=root&&node[u].parent!=-2){
            auto p=node[u].parent;
            if(p<0||p>=N||p==u||node[p].parent==-2)return false;
            next[u]=head[p];head[p]=u;++mentioned;
        }
        order[0]=root;int finished=1;
        for(int f=0;f<finished;++f)for(int child=head[order[f]];child>=0;child=next[child]){
            if(finished>=N)return false;
            order[finished++]=child;
        }
        if(finished!=mentioned)return false; // there was a cycle or a disconnected node.
        reachable=finished;
        for(int f=finished-1;f>=0;--f){
            const int u=order[f];
            down[u]=local(u);
            for(int child=head[u];child>=0;child=next[child])
                down[u]=bind(down[u],allow_skip(down[child]));
        }
        best=max_score(down[root]);
        outside[root]=identity();
        std::array<Row,N+1> pref;
        std::array<int,N> kids;
        for(int f=0;f<finished;++f){
            const int u=order[f];
            auto base=bind(outside[u],local(u));
            int width=0;
            for(int child=head[u];child>=0;child=next[child])kids[width++]=child;
            // prefix[i] only includes parents and actual siblings to the left.
            pref[0]=base;
            for(int i=0;i<width;++i)pref[i+1]=bind(pref[i],allow_skip(down[kids[i]]));
            auto suf=identity();
            for(int i=width-1;i>=0;--i){
                outside[kids[i]]=bind(pref[i],suf);
                suf=bind(suf,allow_skip(down[kids[i]]));
            }
            const auto outer=bind(outside[u],suf);
            forced_node[u]=max_score(pref[width]);
            if(node[u].units>0)forced_upgrade[u]=max_score(bind(outer,local(u,1)));
        }
        return true;
    }
};
}  // namespace portfolio
