#ifndef GEOMETRY056_HPP
#define GEOMETRY056_HPP
#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

namespace geometry056 {
using i64 = std::int64_t;
using Win = std::pair<int,int>;  // [first,second)
using Windows = std::pair<Win,Win>; // temporal order
struct Conflict {
    int color;
    std::array<std::vector<int>,2> time;
};
struct Cap {};
struct Budget {
    i64 limits_geo = 100000, limits_touches = 1200000, limits_dag = 2000000;
    i64 geo=0, counter=0, witness=0, dag=0;
    void start() {
        if (geo == limits_geo) throw Cap{};
        ++geo;
    }
    void scan(bool is_witness) {
        if (counter + witness == limits_touches) throw Cap{};
        if (is_witness) ++witness; else ++counter;
    }
    void edge() {
        if (dag == limits_dag) throw Cap{};
        ++dag;
    }
};
bool has(Win w,int t) { return w.first<=t&&t<w.second; }
bool separated(Win a,Win b,int gap) {
    return a.second+gap<=b.first||b.second+gap<=a.first;
}
Windows ordered(Win a,Win b) {
    if (b<a) std::swap(a,b);
    return {a,b};
}
template<class T> void distinct_add(std::vector<T>& xs,T x,size_t limit) {
    if(xs.size()<limit&&std::find(xs.begin(),xs.end(),x)==xs.end())
        xs.push_back(x);
}
std::vector<Win> anchored(int t,Win side,int w,bool maximal) {
    std::vector<Win> r;
    if(!has(side,t)) return r;
    int hi=std::min(w,side.second-side.first);
    for(int len=(maximal?hi:1);len<=hi;++len)
        for(int a=std::max(side.first,t-len+1);a<=std::min(t,side.second-len);++a)
            r.emplace_back(a,a+len);
    std::sort(r.begin(),r.end());
    return r;
}
std::array<Win,2> sides(Win w,int X,int gap) {
    return {Win{0,std::max(0,w.first-gap)}, Win{std::min(X,w.second+gap),X}};
}
bool brute_cert(const std::vector<Conflict>& cs,const std::vector<Win>& ws) {
    for(const auto& c:cs) {
        bool pass=false;
        for(const auto& ts:c.time) {
            bool covered=true;
            for(int t:ts) if(std::none_of(ws.begin(),ws.end(),[&](Win w){return has(w,t);})) {
                covered=false; break;
            }
            if(covered){ pass=true; break; }
        }
        if(!pass) return false;
    }
    return true;
}
struct Result {
    std::optional<Win> one;
    std::optional<Windows> two;
    std::vector<Win> ones;
    std::vector<Windows> twos;
    bool done=false;
    const char* status1()const { return one?"yes":done?"no":"unknown"; }
    const char* status2()const { return two?"yes":done?"no":"unknown"; }
};
Result search(const std::vector<Conflict>& cs,int X,int width,int gap,Budget& b) {
    if(X<1||width<1||gap<1) throw std::runtime_error("geometry dimensions");
    Result out;
    if(cs.empty()) {
        out.one=Win{0,1};
        if(X>=gap+2) out.two=Windows{{0,1},{gap+1,gap+2}};
        out.done=true;
        return out;
    }
    // At one old time exactly one (colour,state) fires.
    std::vector<int> owner(X,-1);
    std::vector<int> taken(2*cs.size()), total(2*cs.size());
    std::set<int> bad;
    for(int c=0;c<int(cs.size());++c) {
        bad.insert(c);
        for(int side=0;side<2;++side) {
            int k=2*c+side;
            total[k]=int(cs[c].time[side].size());
            if(!total[k]) throw std::runtime_error("empty support");
            int last=-1;
            for(int t:cs[c].time[side]) {
                if(t<=last||t<0||t>=X||owner[t]>=0) throw std::runtime_error("bad occurrence");
                last=t; owner[t]=k;
            }
        }
    }
    auto mark=[&](int t,int d) {
        b.scan(false);
        int k=owner[t];
        if(k<0) return;
        bool was=taken[k]==total[k];
        taken[k]+=d;
        if(taken[k]<0||taken[k]>total[k]) throw std::runtime_error("coverage update");
        if(was!=(taken[k]==total[k])) {
            int i=k/2;
            if(taken[2*i]==total[2*i]||taken[2*i+1]==total[2*i+1]) bad.erase(i);
            else bad.insert(i);
        }
    };
    auto range=[&](Win w,int d){ for(int t=w.first;t<w.second;++t) mark(t,d); };
    auto move=[&](Win a,Win w) {
        // All successive starts on one side are increasing; intersection stays marked.
        if(a.first>w.first||a.second>w.second) throw std::runtime_error("slide order");
        range({a.first,std::min(a.second,w.first)},-1);
        range({std::max(a.second,w.first),w.second},1);
    };
    auto expose=[&](Win first) {
        int i=*bad.begin(); std::array<int,2> values{-1,-1};
        for(int s=0;s<2;++s) for(int t:cs[i].time[s]) {
            b.scan(true);
            if(!has(first,t)) { values[s]=t; break; }
        }
        if(values[0]<0||values[1]<0) throw std::runtime_error("inconsistent uncovered key");
        return values;
    };
    try {
        std::vector<Win> first;
        for(int t:expose({0,0})) {
            auto list=anchored(t,{0,X},width,false);
            first.insert(first.end(),list.begin(),list.end());
        }
        std::sort(first.begin(),first.end());
        first.erase(std::unique(first.begin(),first.end()),first.end());
        for(Win I:first) {
            b.start(); range(I,1);
            const auto regions=sides(I,X,gap);
            if(bad.empty()) {
                if(!out.one) out.one=I;
                distinct_add(out.ones,I,12);
                if(!out.two) for(Win side:regions) if(side.first<side.second) {
                    int len=std::min(width,side.second-side.first);
                    out.two=ordered(I,{side.first,side.first+len});
                    break;
                }
            } else if(out.twos.size()<6) {
                const auto needed=expose(I);
                for(Win side:regions) {
                    std::vector<Win> second;
                    for(int t:needed) {
                        auto list=anchored(t,side,width,true);
                        second.insert(second.end(),list.begin(),list.end());
                    }
                    std::sort(second.begin(),second.end());
                    second.erase(std::unique(second.begin(),second.end()),second.end());
                    std::optional<Win> prev;
                    for(Win J:second) {
                        b.start();
                        if(prev) move(*prev,J); else range(J,1);
                        prev=J;
                        if(bad.empty()) {
                            auto candidate=ordered(I,J);
                            if(!out.two) out.two=candidate;
                            distinct_add(out.twos,candidate,6);
                            if(out.twos.size()==6) break;
                        }
                    }
                    if(prev) range(*prev,-1);
                    if(out.twos.size()==6) break;
                }
            }
            range(I,-1);
            if(bad.size()!=cs.size()) throw std::runtime_error("interval rollback");
        }
        out.done=true;
    } catch(const Cap&) {
        // The scratch counter is discarded. Earlier witnesses were recorded only after valid tests.
    }
    return out;
}

int support_cover_relaxed(const std::vector<int>& times,int width) {
    auto it=times.begin();
    for(int k=0;k<3;k++){
        if(it==times.end()) return k;
        it=std::lower_bound(it,times.end(),*it+width);
    }
    return 3;
}
} // namespace geometry056
#endif
