#pragma once
#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <unordered_map>
#include <utility>
#include <vector>

// Each day d queries an external exact legal phase contract twice: phase d−1
// with previously living crops, then phase d with next-day living crops.
// phase masks contain bits reachable at individual sites, or -1 if a fixed
// external operation is unreachable with that chosen mask. Ties are canonical.
namespace local_calendar {
constexpr int width=6,cut=(1<<width)-1,sites_max=3;
struct Lot {
    int latest,harvest,value,capacity;
};
struct Problem {
    int l=1,r=1,n=1;
    // ids[p]=0 means empty. Lot 0 is a dummy, not a valid action.
    std::vector<Lot> kind{{0,0,0,0}};
    std::vector<std::array<std::vector<int>,sites_max>> allow;
    std::vector<std::array<int,1<<sites_max>> phase;
};
struct Install {int p,site,kind;};
struct Work {
    long long transitions=0,retained=0;
    int peak=1;
};
struct Answer{
    int value=0;
    bool finished=true;
    std::vector<Install> path;
    Work work;
};
inline Answer optimize(const Problem& x,long long max_work){
    assert(1<=x.n&&x.n<=sites_max&&1<=x.l&&x.l<=x.r&&x.kind.size()<=cut+1&&max_work>0);
    const int days=x.r-x.l+1;
    assert(int(x.phase.size())==days+1&&int(x.allow.size())==days);
    struct Rec {int value,prev,adds;};
    std::vector<std::unordered_map<int,Rec>> tape(days+1);
    tape[0].emplace(0,Rec{0,0,0});
    Work count;
    for(int t=0;t<days;++t){
        int day=x.l+t;
        auto& src=tape[t];auto& next=tape[t+1];
        next.reserve(std::min<std::size_t>(32768,src.size()*4+8));
        for(const auto& [key,record]:src){
            int active=0;
            std::array<int,cut+1> stock{};
            std::array<int,sites_max> carry{};
            for(int i=0;i<x.n;++i)
                if(int c=key>>(width*i)&cut){
                    carry[i]=c;active|=1<<i;++stock[c];
                    assert(x.kind[c].harvest>=day);
                }
            int reach=x.phase[t][active];
            if(reach<0)continue;
            auto rec=[&](auto&& self,int i,int after,int pen,int harvest,int adds,int gain)->bool {
                if(i==x.n){
                    if(++count.transitions>max_work)return false;
                    int rr=x.phase[t+1][pen];
                    if(rr<0||(harvest&rr)!=harvest)return true;
                    const int q=record.value+gain;
                    auto z=next.try_emplace(after,Rec{q,key,adds}).first;
                    if(q>z->second.value||(q==z->second.value&&std::pair{key,adds}<
                                              std::pair{z->second.prev,z->second.adds}))
                        z->second={q,key,adds};
                    return true;
                }
                const int bit=1<<i,shift=width*i;
                if(const int c=carry[i]){
                    if(x.kind[c].harvest==day)return self(self,i+1,after,pen,harvest|bit,adds,gain);
                    return self(self,i+1,after|(c<<shift),pen|bit,harvest,adds,gain);
                }
                if(!self(self,i+1,after,pen,harvest,adds,gain))return false;
                if(!(reach&bit))return true;
                for(int c:x.allow[t][i]){
                    const auto k=x.kind[c];
                    assert(0<c&&c<int(x.kind.size())&&day<=k.latest&&k.harvest<=x.r&&k.harvest>=day);
                    if(stock[c]>=k.capacity)continue;
                    ++stock[c];
                    const bool due=k.harvest==day;
                    if(!self(self,i+1,after|(due?0:(c<<shift)),pen|(due?0:bit),harvest|(due?bit:0),
                             adds|(c<<shift),gain+k.value))return false;
                    --stock[c];
                }
                return true;
            };
            if(!rec(rec,0,0,0,0,0,0))return {0,false,{},count};
        }
        count.retained+=next.size();
        count.peak=std::max(count.peak,int(next.size()));
    }
    auto z=tape.back().find(0);
    if(z==tape.back().end())return {-1,true,{},count};
    Answer out{z->second.value,true,{},count};
    int state=0;
    for(int t=days;t>0;--t){
        const auto back=tape[t].at(state);
        for(int i=0;i<x.n;++i)if(int c=back.adds>>(width*i)&cut)out.path.push_back({x.l+t-1,i,c});
        state=back.prev;
    }
    assert(state==0);
    std::reverse(out.path.begin(),out.path.end());
    return out;
}
}
