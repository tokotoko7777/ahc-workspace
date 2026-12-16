#pragma once
// https://github.com/tokotoko7777/ahc-workspace
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <vector>
namespace ahc_phase_stream {
class Boundary {
    std::array<unsigned,8> edge{};
    std::array<uint8_t,256> required;
    unsigned rootSet=0,closedHere=0,wantsHere=0,requiredSize=0,all=0;
    bool impossible=false;
public:
    struct Answer {unsigned reach;bool ok;};
    template<class Z,class A,class B>
    Boundary(const std::vector<std::vector<int>>& g,int root,const std::vector<int>& cells,
             const Z& closed,const A& plant,const B& harvest) {
        assert(cells.size()<=8&&g.size()<=400);
        const int n=g.size();all=(1u<<cells.size())-1;
        std::array<uint8_t,400> local{},seen{};
        std::array<uint8_t,256> dedup{};
        for(unsigned i=0;i<cells.size();++i){
            const int v=cells[i];assert(local[v]==0);
            const unsigned b=1u<<i;local[v]=b;
            if(closed[v])closedHere|=b;
            if(plant[v]||harvest[v])wantsHere|=b;
        }
        rootSet=local[root];
        for(const int v:cells){
            const int i=std::countr_zero(unsigned(local[v]));
            for(int u:g[v])edge[i]|=local[u];
        }
        int queue[400];
        for(int start=0;start<n;++start){
            if(local[start]||seen[start])continue;
            if(closed[start]){
                if(plant[start]||harvest[start])impossible=true;
                continue;
            }
            int head=0,len=1;
            seen[start]=1;queue[0]=start;
            unsigned toward=0;bool containsRoot=false,obligation=false;
            while(head<len){
                int v=queue[head++];
                containsRoot|=v==root;obligation|=plant[v]||harvest[v];
                for(int u:g[v]){
                    if(local[u])toward|=local[u];
                    else if(!seen[u]&&!closed[u])seen[u]=1,queue[len++]=u;
                }
            }
            for(unsigned b=toward;b;b&=b-1)edge[std::countr_zero(b)]|=toward;
            if(containsRoot)rootSet=toward;
            else if(obligation){
                if(!toward)impossible=true;
                else if(!dedup[toward])dedup[toward]=1,required[requiredSize++]=toward;
            }
        }
    }
    Answer solve(unsigned proposed) const {
        const unsigned available=all&~(proposed|closedHere);
        unsigned visited=available&rootSet,q=visited;
        while(q){
            const unsigned a=std::countr_zero(q);q&=q-1;
            const unsigned z=edge[a]&available&~visited;
            visited|=z;q|=z;
        }
        bool ok=!impossible&&!(wantsHere&~visited);
        if(ok)for(unsigned j=0;j<requiredSize;++j)if(!(required[j]&visited)){ok=false;break;}
        return {visited,ok};
    }
    int allClosedAlready()const{return closedHere;}
};
}
