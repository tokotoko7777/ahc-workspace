#pragma once
#include "batch_lane.hpp"
// A contiguous pure-dose lane next to an always empty collector after each serving.
// Uses the original Plate geometry interface, and leaves recipes unchanged.
namespace strip48 {
using namespace std;
struct Size {
    int ops=0, pours=0, mixed=0;
    vector<int> units, occurs;
};
template<class Plate> Size size_of(const Plate& p,bool direct,bool moving=false) {
    assert(!moving||direct);
    Size s;
    s.units.assign(p.K,0);s.occurs.assign(p.K,0);
    vector<int> last(p.K,-1);
    for(int t=0;t<p.H;++t){
        const auto& r=p.recipes[t];
        if(r[0]==255) continue;
        ++s.mixed;
        for(int j=0;j<p.q;++j){
            int k=r[j];assert(0<=k&&k<p.K);
            ++s.units[k];s.occurs[k]+=(last[k]!=t);last[k]=t;
        }
    }
    s.pours=p.H-s.mixed;s.ops=2*(p.H-s.mixed)+s.mixed;
    for(int k=0;k<p.K;++k){
        int u=s.units[k],n=s.occurs[k];
        if(u){
            const auto summary=ahc::batch_usage(p.q,u);
            const int cycles=summary.fills,exhausted=summary.depleted;
            s.pours+=cycles+!direct;
            s.ops+=moving?2*n-exhausted+2*cycles-1:4*n-exhausted+(direct?0:2*cycles);
        }
    }
    return s;
}
template<class Plate> void emit(Plate& p, const Size& b, bool direct, bool compact=false) {
    assert(!compact||direct);
    const auto row=[&](int k){int g=k/p.per;return compact?3*(g/2)+((g&1)?2:0):p.valve(k);};
    const auto highway=[&](int k){int g=k/p.per;return compact?3*(g/2)+1:p.bus(k);};
    p.horiz.assign(p.N,vector<int>(p.N-1,1));p.vert.assign(p.N-1,vector<int>(p.N,1));
    for(int r=0;r+1<p.N;++r)p.vert[r][0]=0; // common path
    for(int band=0;band<p.bands;++band){
        const int r=highway(band*p.per);
        assert(r<p.N&&row(band*p.per)<p.N);
        fill(p.horiz[r].begin(),p.horiz[r].end(),0);
    }
    p.ops.clear();p.ops.reserve(b.ops);p.pours=p.used=0;p.count=b.units;
    p.ready.assign(p.K,p.q);p.awake.assign(p.K,false);
    for(int k=0;k<p.K;++k)if(b.units[k]){
        ++p.used;
        int donor=p.donor(k),v=row(k),l=p.left(k),r=l+p.q-1;
        assert(1<=l&&r<p.N);
        for(int c=l;c<r;++c)p.horiz[v][c]=0;
        if(!direct){
            for(int c=l;c<r;++c)p.horiz[donor][c]=0;
            // Exactly one reserve/strip edge; all strip/collector edges closed.
            p.vert[min(donor,v)][r]=0;
        }
    }
    vector<int> remaining=b.units;
    vector<int> used_now(p.K);
    vector<array<int,3>> links;links.reserve(p.q);
    vector<int> used_tubes;used_tubes.reserve(p.q);
    for(int t=0;t<p.H;++t){
        const auto& r=p.recipes[t];
        if(r[0]==255){
            p.pour(2,0,r[1]);p.serve();continue;
        }
        used_tubes.clear();
        for(int j=0;j<p.q;++j){
            int k=r[j];
            if(!used_now[k]++)used_tubes.push_back(k);
        }
        links.clear();
        for(int k:used_tubes){
            int d=p.donor(k),v=row(k),l=p.left(k),bus=highway(k),right=l+p.q-1;
            int first=right+1-p.ready[k],last=first+used_now[k]-1;
            assert(l<=first&&last<=right);
            if(!p.awake[k]){
                assert(first==l);
                p.awake[k]=true;
                if(direct)p.pour(v,l,k);
                else {p.pour(d,l,k);p.pour(d,l,k);p.edge(d,right,v,right);}
            }
            if(last<right)p.edge(v,last,v,last+1); // disconnect selected k cells before opening bus
            p.edge(v,first,bus,first);
            links.push_back({k,first,last});
            p.ready[k]-=used_now[k];remaining[k]-=used_now[k];used_now[k]=0;
        }
        p.serve();
        for(auto [k,first,last]:links)p.edge(row(k),first,highway(k),first);
        for(auto [k,first,last]:links){
            int d=p.donor(k),v=row(k),l=p.left(k),right=l+p.q-1;
            if(first>l)p.edge(v,first-1,v,first); // connect two empty intervals
            if(!p.ready[k]){
                if(remaining[k]>0){
                    if(direct)p.pour(v,l,k);
                    else {p.edge(d,right,v,right);p.pour(d,l,k);p.edge(d,right,v,right);}
                }
                p.ready[k]=p.q;
            }
        }
    }
    assert(p.pours==b.pours&&int(p.ops.size())==b.ops);
}

// Same connected strip but keep the prefix open to the collector.
// Move its sole closed seam (or the initial fixed outlet) forward, never
// closing/opening around every serving. Refill only after a complete serving.
template<class Plate> void emit_moving(Plate& p,const Size& s,bool compact) {
    const auto row=[&](int k){int g=k/p.per;return compact?3*(g/2)+((g&1)?2:0):p.valve(k);};
    const auto highway=[&](int k){int g=k/p.per;return compact?3*(g/2)+1:p.bus(k);};
    p.horiz.assign(p.N,vector<int>(p.N-1,1));p.vert.assign(p.N-1,vector<int>(p.N,1));
    for(int r=0;r+1<p.N;++r)p.vert[r][0]=0;
    for(int band=0;band<p.bands;++band){
        const int r=highway(band*p.per);
        assert(r<p.N&&row(band*p.per)<p.N);
        fill(p.horiz[r].begin(),p.horiz[r].end(),0);
    }
    p.ops.clear();p.ops.reserve(s.ops);p.pours=p.used=0;p.count=s.units;
    p.ready.assign(p.K,p.q);p.awake.assign(p.K,false);
    for(int k=0;k<p.K;++k)if(s.units[k]){
        ++p.used;
        const int v=row(k),l=p.left(k),r=l+p.q-1;
        assert(1<=l&&r<p.N);
        for(int c=l;c<r;++c)p.horiz[v][c]=0;
    }
    vector<int> remaining=s.units,used_now(p.K);
    vector<int> chosen;chosen.reserve(p.q);
    for(int t=0;t<p.H;++t){
        const auto& recipe=p.recipes[t];
        if(recipe[0]==255){
            p.pour(2,0,recipe[1]);p.serve();continue;
        }
        chosen.clear();
        for(int j=0;j<p.q;++j){int k=recipe[j];if(!used_now[k]++)chosen.push_back(k);}
        for(int k:chosen){
            const int v=row(k),l=p.left(k),right=l+p.q-1;
            const int first=right+1-p.ready[k],last=first+used_now[k]-1;
            assert(l<=first&&last<=right);
            if(!p.awake[k]){
                // This strip was never connected to the collector.
                assert(first==l);
                p.awake[k]=true;p.pour(v,l,k);
            }
            if(last<right)p.edge(v,last,v,last+1); // isolate still-live suffix before opening
            if(first==l)p.edge(v,l,highway(k),l); // the opening for a newly full strip
            else p.edge(v,first-1,v,first); // earlier spent part can stay on the collector
            p.ready[k]-=used_now[k];remaining[k]-=used_now[k];used_now[k]=0;
        }
        p.serve();
        // All open prefixes and the collector are dry now (never refill halfway through taking a recipe).
        for(int k:chosen)if(!p.ready[k]&&remaining[k]>0){
            const int v=row(k),l=p.left(k);
            p.edge(v,l,highway(k),l);p.pour(v,l,k);p.ready[k]=p.q;
        }
    }
    assert(p.pours==s.pours&&int(p.ops.size())==s.ops);
}
} // namespace strip48
