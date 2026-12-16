#pragma once
// https://github.com/tokotoko7777/ahc-workspace
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <vector>
namespace ahc_phase {
class Boundary {
    std::array<unsigned,8> edge{};
    // Roots touch this subset of managed cells. Existing required external
    // components (other than the root component) must touch some reached cell.
    unsigned rootCells=0, fixedClosed=0, insideNeed=0;
    bool impossible=false;
    int length=0;
    std::vector<unsigned> externalNeed;
public:
    struct Answer {unsigned reach;bool ok;};
    template<class U,class A,class B>
    Boundary(const std::vector<std::vector<int>>& g,int root,const std::vector<int>& cells,
              const U& closed,const A& plant,const B& harvest) {
        const int n=g.size();length=cells.size();
        assert(length<=8 && n<=400);
        std::array<int,400> index,component;
        index.fill(-1);component.fill(-1);
        for(int j=0;j<length;++j){
            const int v=cells[j];assert(index[v]<0);index[v]=j;
            if(closed[v])fixedClosed|=1u<<j;
            if(plant[v]||harvest[v])insideNeed|=1u<<j;
        }
        int count=0,queue[400];
        std::vector<unsigned> touches;std::vector<uint8_t> need;
        for(int v=0;v<n;++v)if(index[v]<0){
            if(closed[v]){
                if(plant[v]||harvest[v])impossible=true;
                continue;
            }
            if(component[v]>=0)continue;
            unsigned mask=0;bool required=false;
            int end=1;queue[0]=v;component[v]=count;
            for(int i=0;i<end;++i){
                const int u=queue[i];required|=plant[u]||harvest[u];
                for(int w:g[u]){
                    if(index[w]>=0)mask|=1u<<index[w];
                    else if(!closed[w]&&component[w]<0)component[w]=count,queue[end++]=w;
                }
            }
            ++count;touches.push_back(mask);need.push_back(required);
        }
        const int r=component[root],idx=index[root];
        if(idx>=0)rootCells=1u<<idx;
        else if(r>=0)rootCells=touches[r];
        for(int i=0;i<length;++i)for(int w:g[cells[i]])if(index[w]>=0)
            edge[i]|=1u<<index[w];
        for(int c=0;c<count;++c){
            const unsigned z=touches[c];
            for(unsigned b=z;b;b&=b-1)edge[std::countr_zero(b)]|=z;
            if(c!=r&&need[c]){
                if(!z)impossible=true;else externalNeed.push_back(z);
            }
        }
        std::sort(externalNeed.begin(),externalNeed.end());
        externalNeed.erase(std::unique(externalNeed.begin(),externalNeed.end()),externalNeed.end());
    }
    Answer solve(unsigned closed)const {
        const unsigned mask=((1u<<length)-1)&~(closed|fixedClosed);
        unsigned visited=rootCells&mask,open=visited;
        while(open){
            const unsigned v=std::countr_zero(open);open&=open-1;
            const unsigned discover=edge[v]&mask&~visited;
            visited|=discover;open|=discover;
        }
        bool ok=!impossible&&(insideNeed&~visited)==0;
        if(ok)for(unsigned u:externalNeed)if(!(u&visited)){ok=false;break;}
        return {visited,ok};
    }
    int allClosedAlready()const{return fixedClosed;}
};
}
