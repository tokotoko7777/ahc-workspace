// Own frozen aligned solver: https://github.com/tokotoko7777/ahc-workspace/tree/fb4acc4255f313b63cc46c95b3965fc983b2d528
#pragma GCC optimize("O3")
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <vector>
#if !defined(AHC031_NO_ALIGNMENT) && !defined(AHC031_SINGLE_STRIP) && !defined(AHC031_ALIGN_CUTS)
#define AHC031_ALIGN_CUTS
#endif
#ifdef AHC031_ALIGN_CUTS
#include <cassert>
#include <numeric>
#include <vector>

struct OrderedCutPlacement {
    int reward;
    std::vector<int> cuts;
};

// Place ordered cuts between fixed endpoints 0 and length. The number of
// gaps equals min_gap.size(), and each has a positive minimum length. Each
// internal cut collects reward_at[coordinate]. O(gaps * (slack + 1)).
inline OrderedCutPlacement maximize_ordered_cut_reward(
    int length,const std::vector<int>& min_gap,const std::vector<int>& reward_at) {
    assert(!min_gap.empty() && int(reward_at.size())==length+1);
    for(int gap:min_gap) assert(gap>0);
    const int slack=length-std::accumulate(min_gap.begin(),min_gap.end(),0);
    assert(slack>=0);
    const int k=int(min_gap.size())-1;
    if(!k) return {0,{}};
    std::vector<int> previous(slack+1),current(slack+1),positions(k);
    std::vector<int> predecessor(k*(slack+1));
    int minimum=0;
    for(int i=0;i<k;++i) {
        minimum+=min_gap[i];
        positions[i]=minimum;
        int best=0;
        for(int extra=0;extra<=slack;++extra) {
            // Cumulative slack is nondecreasing from one cut to the next.
            if(previous[extra]>previous[best]) best=extra;
            current[extra]=previous[best]+reward_at[minimum+extra];
            predecessor[i*(slack+1)+extra]=best;
        }
        previous.swap(current);
    }
    int extra=0;
    for(int e=1;e<=slack;++e) if(previous[e]>previous[extra]) extra=e;
    OrderedCutPlacement answer{previous[extra],positions};
    for(int i=k-1;i>=0;--i) {
        answer.cuts[i]+=extra;
        extra=predecessor[i*(slack+1)+extra];
    }
    return answer;
}

#endif

struct Box {int a,b,c,d;};
struct Layout {std::vector<int> ends,width;};
using Score=long long;
struct Solver {
    int w,d,n,h=0;
    int H()const{return h>0?h:w;}
    std::vector<std::vector<int>> area;
    uint32_t random=1854671119;
    unsigned roll(unsigned bound) {
        random^=random<<13;random^=random>>17;random^=random<<5;
        return random%bound;
    }
    Score evaluate(const Layout& l,std::vector<std::vector<Box>>* out=nullptr) const {
        Score cost=1;
        int left=0,first=0;
        for(int g=0;g<int(l.ends.size());++g) {
            int end=l.ends[g],wide=l.width[g],count=end-first;
            int fixed[50]{}, heights[50], cuts[50], old[50];
            int fixed_sum=0;
            for(int j=0;j<count;++j) {
                int peak=0;
                for(int t=0;t<d;++t) peak=std::max(peak,area[t][first+j]);
                fixed[j]=(peak+wide-1)/wide;
                fixed_sum+=fixed[j];
            }
            for(int t=0;t<d;++t) {
                int sum=0;
                if(fixed_sum<=H()) {
                    for(int j=0;j<count;++j) heights[j]=fixed[j];
                    sum=fixed_sum;
                } else {
                    for(int j=0;j<count;++j) {
                        const int v=area[t][first+j];
                        heights[j]=(v+wide-1)/wide;
                        sum+=heights[j];
                    }
                    // The first reduction of a nonintegral height costs less
                    // area than any subsequent full-width reduction.
                    while(sum>H()) {
                        int jbest=-1,loss=wide+1;
                        for(int j=0;j<count;++j) if(heights[j]>1) {
                            int value=std::clamp(area[t][first+j]-(heights[j]-1)*wide,0,wide);
                            if(value<loss) loss=value,jbest=j;
                        }
                        if(loss==wide) {
                            int take=std::min(heights[jbest]-1,sum-H());
                            heights[jbest]-=take;sum-=take;
                        } else {
                            --heights[jbest];--sum;
                        }
                    }
                }
                heights[count-1]+=H()-sum;
                int coordinate=0;
                for(int j=0;j<count;++j) {
                    int next=coordinate+heights[j];
                    cost+=100LL*std::max(0,area[t][first+j]-heights[j]*wide);
                    if(out) (*out)[t][first+j]={coordinate,left,next,left+wide};
                    cuts[j]=next;coordinate=next;
                }
                if(t) {
                    int i=0,j=0,difference=0;
                    while(i<count-1 && j<count-1) {
                        if(old[i]==cuts[j]) ++i,++j;
                        else if(old[i]<cuts[j]) ++i,++difference;
                        else ++j,++difference;
                    }
                    cost+=1LL*wide*(difference+2*(count-1)-i-j);
                }
                std::copy_n(cuts,count-1,old);
            }
            left+=wide;first=end;
        }
        return cost;
    }
#ifdef AHC031_ALIGN_CUTS
    Score align(const Layout& l,std::vector<std::vector<Box>>& boxes,Score cost) const {
        for(int sweep=0;sweep<4;++sweep) {
            bool improved=false;
            int first=0;
            for(int g=0;g<int(l.ends.size());++g) {
                const int end=l.ends[g],width=l.width[g],count=end-first;
                if(count>1) for(int index=0;index<d;++index) {
                    const int day=(sweep&1)?d-index-1:index;
                    std::vector<int> gaps(count);
                    int min_sum=0;
                    for(int j=first;j<end;++j) {
                        const int needed=(area[day][j]+width-1)/width;
                        const Box& box=boxes[day][j];
                        // Preserve area on deficit rows and preserve enough
                        // area on rows that fully satisfy the request.
                        min_sum+=gaps[j-first]=std::min(needed,box.c-box.a);
                    }
                    if(min_sum==H()) continue;
                    std::vector<int> reward(H()+1);
                    if(day>0) for(int j=first;j<end-1;++j) ++reward[boxes[day-1][j].c];
                    if(day+1<d) for(int j=first;j<end-1;++j) ++reward[boxes[day+1][j].c];
                    int old=0;
                    for(int j=first;j<end-1;++j) old+=reward[boxes[day][j].c];
                    auto placement=maximize_ordered_cut_reward(H(),gaps,reward);
                    if(placement.reward<=old) continue;
                    improved=true;
                    cost-=2LL*width*(placement.reward-old);
                    int top=0;
                    for(int j=first;j<end;++j) {
                        auto& b=boxes[day][j];
                        int bottom=(j==end-1)?H():placement.cuts[j-first];
                        auto penalty=[&](int height) {return std::max(0,area[day][j]-height*width);};
                        cost+=100LL*(penalty(bottom-top)-penalty(b.c-b.a));
                        b.a=top;b.c=bottom;top=bottom;
                    }
                }
                first=end;
            }
            if(!improved) break;
        }
        return cost;
    }
#endif
    Layout construct(int m,int shape) {
        Layout result;
        std::vector<int> cuts;
        if(shape==0) for(int i=1;i<m;++i) cuts.push_back(i*n/m);
        else if(shape==1) for(int i=1;i<m;++i) cuts.push_back(n-m+i);
        else {
            for(int i=1;i<n;++i) cuts.push_back(i);
            for(int i=0;i<m-1;++i) std::swap(cuts[i],cuts[i+roll(n-1-i)]);
            cuts.resize(m-1);
            std::sort(cuts.begin(),cuts.end());
        }
        cuts.push_back(n);
        result.ends=cuts;
        std::vector<int> requests;
        int total=0,first=0;
        for(int e:cuts) {
            int peak=0;
            for(auto& row:area)
                peak=std::max(peak,std::accumulate(row.begin()+first,row.begin()+e,0));
            requests.push_back(peak);
            total+=peak;first=e;
        }
        int assigned=0;
        for(int i=0;i<m;++i) {
            auto width=1+int(1LL*(w-m)*requests[i]/total);
            result.width.push_back(width);
            assigned+=width;
        }
        for(int i=m-1;assigned<w;--i,++assigned) ++result.width[i];
        return result;
    }
};
#include <bits/stdc++.h>
using namespace std;
#ifndef AHC031_VERTICAL_MODE
#define AHC031_VERTICAL_MODE 0
#endif
#ifndef AHC031_SPINE
#define AHC031_SPINE 1
#endif
#ifndef AHC031_SPINE_SLOT
#define AHC031_SPINE_SLOT 112
#endif
#ifndef AHC031_SPINE_RESERVE
#define AHC031_SPINE_RESERVE 680
#endif
#ifndef AHC031_TIME_MODE
#define AHC031_TIME_MODE 2
#endif
#ifndef AHC031_COMPRESS
#define AHC031_COMPRESS 1
#endif
#ifndef AHC031_RELABEL
#define AHC031_RELABEL 0
#endif
#ifndef AHC031_TEMP_RESERVE
#define AHC031_TEMP_RESERVE 370
#endif
#ifndef AHC031_TOTAL_MS
#define AHC031_TOTAL_MS 2150
#endif
#ifndef AHC031_MODE
#define AHC031_MODE 2
#endif

namespace regimes {
using Clock=chrono::steady_clock;
constexpr int MAX=50, GMAX=10, FINAL_MS=2150;

struct Row {
    array<int,GMAX+1> x{};
    array<int,MAX> y{};
};
struct Plan {
    vector<int> ends;
    vector<Row> rows;
    int blocks=1,forced=0;
};
struct Cost {
    Score area=0,h=0,v=0;
    Score value()const{return 1+area+h+v;}
};

int equal_count(const int* a,const int* za,const int* b,const int* zb){
    int z=0;
    while(a<za&&b<zb){
        if(*a==*b){++z;++a;++b;}
        else if(*a<*b)++a;
        else ++b;
    }
    return z;
}

Score area_cost(const Solver& s,const Plan& p){
    Score cost=0;
    for(int d=0;d<s.d;++d){
        int l=0;
        const auto& r=p.rows[d];
        for(int g=0;g<int(p.ends.size());++g){
            int height=0,width=r.x[g+1]-r.x[g];
            for(int j=l;j<p.ends[g];++j){
                cost+=100LL*max(0,s.area[d][j]-(r.y[j]-height)*width);
                height=r.y[j];
            }
            l=p.ends[g];
        }
    }
    return cost;
}

Score vertical(const Solver& s,const Plan& p){
    Score z=0;
    const int g=p.ends.size();
    for(int d=1;d<s.d;++d){
        const auto& a=p.rows[d-1];const auto& b=p.rows[d];
        z+=2LL*s.H()*(g-1-equal_count(a.x.data()+1,a.x.data()+g,b.x.data()+1,b.x.data()+g));
    }
    return z;
}

Cost score(const Solver& s,const Plan& p){
    Cost c{area_cost(s,p),0,vertical(s,p)};
    const int g=p.ends.size();
    vector<int> length(s.d);
    for(int d=0;d<s.d;++d){
        const auto& a=p.rows[d];
        for(int i=0,j=0;i<g;j=p.ends[i++])
            length[d]+=(p.ends[i]-j-1)*(a.x[i+1]-a.x[i]);
    }
    for(int d=1;d<s.d;++d){
        const auto& a=p.rows[d-1];const auto& b=p.rows[d];
        int i=0,j=0,common=0;
        while(i<g&&j<g){
            const int width=min(a.x[i+1],b.x[j+1])-max(a.x[i],b.x[j]);
            const int ai=i?p.ends[i-1]:0,bj=j?p.ends[j-1]:0;
            if(width>0){
                common+=width*equal_count(a.y.data()+ai,a.y.data()+p.ends[i]-1,
                                          b.y.data()+bj,b.y.data()+p.ends[j]-1);
            }
            if(a.x[i+1]==b.x[j+1])++i,++j;
            else if(a.x[i+1]<b.x[j+1])++i;
            else ++j;
        }
        c.h+=length[d-1]+length[d]-2*common;
    }
    return c;
}

vector<vector<Box>> boxes(const Solver& s,const Plan& p){
    vector<vector<Box>> b(s.d,vector<Box>(s.n));
    for(int d=0;d<s.d;++d){
        auto& r=p.rows[d];
        for(int i=0,j=0;i<int(p.ends.size());j=p.ends[i++]){
            int top=0;
            for(int k=j;k<p.ends[i];++k){
                b[d][k]={top,r.x[i],r.y[k],r.x[i+1]};top=r.y[k];
            }
        }
    }
    return b;
}

int deficiency(const vector<int>& a,int l,int r,int width,int W,int* heights=nullptr){
    array<int,MAX> h;
    array<pair<int,int>,MAX> last;
    int total=0,m=0;
    for(int k=l;k<r;++k){
        const int v=a[k];
        h[k]=(v+width-1)/width;
        total+=h[k];
        if(h[k]>1)
            last[m++]={v-(h[k]-1)*width,k};
    }
    int loss=0,excess=max(0,total-W);
    if(excess){
        sort(last.begin(),last.begin()+m);
        for(int i=0;i<m&&excess>0;++i){loss+=last[i].first;--h[last[i].second];--excess;--total;}
        if(excess){
            loss+=excess*width;
            if(heights)for(int j=l;j<r&&excess;++j){
                const int take=min(excess,h[j]-1);
                h[j]-=take;excess-=take;total-=take;
            }
        }
    }
    if(heights){
        h[r-1]+=W-total;
        for(int j=l;j<r;++j)heights[j-l]=h[j];
    }
    return loss;
}
int minimum_width(const vector<int>& a,int l,int r,int W,int X=0){
    if(X==0)X=W;
    int area=accumulate(a.begin()+l,a.begin()+r,0);
    // ceil heights can add less than the number of units. The upper end
    // also handles an individually infeasible column (the sentinel W+1).
    int low=min(X+1,max(1,(area+W-1)/W));
    int high=min(X+1,max(low,(area+W-(r-l))/(W-(r-l)+1)));
    auto feasible=[&](int x){
        int h=0;
        for(int j=l;j<r;++j)h+=(a[j]+x-1)/x;
        return h<=W;
    };
    if(high<=X&&!feasible(high))high=X+1;
    while(low<high){
        const int mid=(low+high)/2;
        if(feasible(mid))high=mid;
        else low=mid+1;
    }
    return low;
}
using Required=vector<vector<int>>;
struct Interval {
    int l,r;
    vector<int> minwidth;
    array<int,GMAX+1> x{};
    bool feasible=true;
};

Required requirements(const Solver& s,const vector<int>& ends){
    Required a(s.d,vector<int>(ends.size()));
    for(int d=0;d<s.d;++d)
        for(int g=0,l=0;g<int(ends.size());l=ends[g++])
            a[d][g]=minimum_width(s.area[d],l,ends[g],s.H(),s.w);
    return a;
}

vector<int> cost_recovery(const Solver& s,const vector<int>& ends,int d,vector<int> widths){
    int total=accumulate(widths.begin(),widths.end(),0);
    vector<int> old(ends.size()),delta(ends.size());
    auto loss=[&](int i,int width){
        return deficiency(s.area[d],i?ends[i-1]:0,ends[i],width,s.H());
    };
    auto refresh=[&](int i){
        old[i]=loss(i,widths[i]);
        delta[i]=widths[i]>1?loss(i,widths[i]-1)-old[i]:INT_MAX;
    };
    for(int g=0;g<int(ends.size());++g)refresh(g);
    while(total>s.w){
        const int x=min_element(delta.begin(),delta.end())-delta.begin();
        assert(widths[x]>=2);
        --widths[x];--total;refresh(x);
    }
    return widths;
}

vector<Interval> split(const Solver& s,const vector<int>& ends,const Required& r){
    const int d=s.d,g=ends.size();
    vector<int> dp(d+1,100),prev(d+1,-1);
    dp[0]=0;
    for(int a=0;a<d;++a){
        vector<int> widest(g,0);
        for(int b=a;b<d;++b){
            for(int i=0;i<g;++i)widest[i]=max(widest[i],r[b][i]);
            const bool fit=accumulate(widest.begin(),widest.end(),0)<=s.w;
            if(!fit&&b>a)break;
            if(dp[a]+1<dp[b+1]){
                dp[b+1]=dp[a]+1;prev[b+1]=a;
            }
            if(!fit)break;
        }
    }
    vector<Interval> m;
    for(int b=d;b>0;b=prev[b]){
        const int a=prev[b];assert(a>=0);
        vector<int> widest(g);
        for(int i=a;i<b;++i)for(int j=0;j<g;++j)widest[j]=max(widest[j],r[i][j]);
        const bool fit=accumulate(widest.begin(),widest.end(),0)<=s.w;
        if(!fit){
            assert(a+1==b);
            widest=cost_recovery(s,ends,a,std::move(widest));
        }
        m.push_back({a,b,std::move(widest),{},fit});
    }
    reverse(m.begin(),m.end());
    return m;
}

array<int,GMAX+1> get_x(const vector<int>& width){
    array<int,GMAX+1> x{};
    for(int i=0;i<int(width.size());++i)x[i+1]=x[i]+width[i];
    return x;
}

void align_x(const Solver& s,vector<Interval>& v,const vector<int>& pref){
    const int k=pref.size();
    const auto base=get_x(pref);
    assert(base[k]==s.w);
    for(int sweep=0;sweep<3;++sweep)for(int t=0;t<int(v.size());++t){
        const int i=(sweep&1)?int(v.size())-1-t:t;
        vector<int> reward(s.w+1);
        for(int j=1;j<k;++j){
            ++reward[base[j]];
            if(sweep&&i>0)reward[v[i-1].x[j]]+=GMAX+1;
            if(sweep&&i+1<int(v.size()))reward[v[i+1].x[j]]+=GMAX+1;
        }
        const auto cuts=maximize_ordered_cut_reward(s.w,v[i].minwidth,reward).cuts;
        v[i].x[0]=0;v[i].x[k]=s.w;
        copy(cuts.begin(),cuts.end(),v[i].x.begin()+1);
    }
}

Plan make(const Solver& s,const vector<int>& ends,const vector<Interval>& blocks){
    Plan p{ends,vector<Row>(s.d),int(blocks.size()),0};
    const int g=ends.size();
    for(const auto& v:blocks){
        p.forced+=!v.feasible;
        for(int d=v.l;d<v.r;++d)p.rows[d].x=v.x;
        int start=0;
        for(int i=0;i<g;++i){
            const int end=ends[i],width=v.x[i+1]-v.x[i];
            array<int,MAX> peak{};
            for(int d=v.l;d<v.r;++d)for(int j=start;j<end;++j)peak[j]=max(peak[j],s.area[d][j]);
            int shared=0;
            for(int j=start;j<end;++j)shared+=peak[j]=(peak[j]+width-1)/width;
            if(shared<=s.H())peak[end-1]+=s.H()-shared;
            for(int d=v.l;d<v.r;++d){
                auto& row=p.rows[d];
                array<int,MAX> buf;
                const int* h;
                if(shared<=s.H())h=peak.data()+start;
                else{
                    deficiency(s.area[d],start,end,width,s.H(),buf.data());
                    h=buf.data();
                }
                int z=0;
                for(int j=start;j<end;++j)row.y[j]=z+=h[j-start];
                assert(z==s.H());
            }
            start=end;
        }
    }
    return p;
}

Plan static_plan(const Solver& s,const Layout& l){
    return make(s,l.ends,vector<Interval>{{0,s.d,l.width,get_x(l.width),true}});
}

void align_y(const Solver& s,Plan& p,int passes,Clock::time_point stop){
    const int G=p.ends.size();
    vector<int> gaps,reward(s.H()+1);
    for(int round=0;round<passes;++round){
        bool better=false;
        for(int k=0;k<s.d;++k){
            if(Clock::now()>=stop)return;
            const int d=(round&1)?s.d-1-k:k;
            auto& r=p.rows[d];
            for(int g=0;g<G;++g){
                const int l=g?p.ends[g-1]:0,z=p.ends[g],n=z-l;
                if(n<2)continue;
                const int w=r.x[g+1]-r.x[g];
                gaps.resize(n);
                int minsum=0;
                for(int j=l;j<z;++j){
                    const int height=r.y[j]-(j==l?0:r.y[j-1]);
                    minsum+=gaps[j-l]=min(height,(s.area[d][j]+w-1)/w);
                }
                if(minsum==s.H())continue;
                fill(reward.begin(),reward.end(),0);
                for(int adj=d-1;adj<=d+1;adj+=2)if(adj>=0&&adj<s.d){
                    const auto& q=p.rows[adj];
                    for(int j=0;j<G;++j){
                        const int common=min(r.x[g+1],q.x[j+1])-max(r.x[g],q.x[j]);
                        if(common<=0)continue;
                        for(int k=j?p.ends[j-1]:0;k<p.ends[j]-1;++k)reward[q.y[k]]+=common;
                    }
                }
                int was=0;
                for(int j=l;j<z-1;++j)was+=reward[r.y[j]];
                auto place=maximize_ordered_cut_reward(s.H(),gaps,reward);
                if(place.reward>was){
                    copy(place.cuts.begin(),place.cuts.end(),r.y.begin()+l);
                    better=true;
                }
            }
        }
        if(!better)break;
    }
}

template<class T>
string bytes(const T& a){return string(a.begin(),a.end());}

struct Book {
    unordered_map<string,Required> data;
    int hits=0;
    const Required& get(const Solver& s,const vector<int>& ends){
        auto key=bytes(ends);
        auto [a,fresh]=data.try_emplace(std::move(key));
        if(fresh)a->second=requirements(s,ends);
        else ++hits;
        return a->second;
    }
};

struct Best {
    Plan p;
    Layout origin;
    Cost c;
    int source=0;
};
struct Counters{
    int fixed_trials=0,block_trials=0,pruned=0,aligned=0,updates=0,tries=0,seen=0,phase_cut=0,cached=0;
};

void offer(const Solver& s,Best& b,Plan trial,const Layout& l,int source,int passes,Clock::time_point stop,Counters& stats){
    auto sc=score(s,trial);
    // Fixed geometry's minimum area deficiency and actual vertical cost
    // are a lower bound before optimizing horizontal cuts.
    if(sc.area+sc.v+1>=b.c.value()){++stats.pruned;return;}
    if(Clock::now()>=stop){++stats.phase_cut;return;}
    ++stats.aligned;
    align_y(s,trial,passes,stop);
    auto now=score(s,trial);
    assert(now.value()<=sc.value());
    if(now.value()<b.c.value()){
        b={std::move(trial),l,now,source};
        ++stats.updates;
    }
}

void try_fixed(const Solver& s,Best& b,const Layout& l,Book& cache,int passes,Clock::time_point stop,Counters& stats,bool check_projection){
    ++stats.fixed_trials;
    offer(s,b,static_plan(s,l),l,1,passes,stop,stats);
    if(!check_projection||Clock::now()>=stop)return;
    const auto& need=cache.get(s,l.ends);
    vector<int> across(l.ends.size());
    for(const auto& r:need)for(int j=0;j<int(r.size());++j)across[j]=max(across[j],r[j]);
    if(accumulate(across.begin(),across.end(),0)>s.w)return;
    vector<Interval> blocks{{0,s.d,std::move(across),{},true}};
    align_x(s,blocks,l.width);
    if(blocks[0].x==get_x(l.width))return;
    Layout modified=l;
    for(int i=0;i<int(l.width.size());++i)modified.width[i]=blocks[0].x[i+1]-blocks[0].x[i];
    offer(s,b,make(s,l.ends,blocks),modified,1,passes,stop,stats);
}

void try_blocks(const Solver& s,Best& b,const Layout& l,Book& cache,int passes,Clock::time_point stop,Counters& stats){
    ++stats.block_trials;
    const auto& req=cache.get(s,l.ends);
    auto blocks=split(s,l.ends,req);
    align_x(s,blocks,l.width);
    offer(s,b,make(s,l.ends,blocks),l,2,passes,stop,stats);
}

Layout old_layout(Solver& s) {
    Layout answer{{s.n},{s.w}};
    Score best=s.evaluate(answer);
    for(int m=2;best>1&&m<=min(10,s.n);++m)for(int restart=0;restart<4&&best>1;++restart){
        Layout current=s.construct(m,restart);
        Score score=s.evaluate(current);
        for(int step=0;step<48;++step){
            if(score<best)best=score,answer=current;
            if(best==1)break;
            Layout next=current;
            if(step%4==0){
                int i=s.roll(m-1);
                int j=next.ends[i]+(s.roll(2)==0?1:-1);
                if(j>=next.ends[i+1]||j<=(i?next.ends[i-1]:0))continue;
                next.ends[i]=j;
            }else{
                int a=s.roll(m),b=s.roll(m-1);
                if(b>=a)++b;
                int change=1+s.roll(step<24?36:13);
                if(next.width[a]<=change)continue;
                next.width[a]-=change;next.width[b]+=change;
            }
            Score cost=s.evaluate(next);
            if(cost<=score)current=std::move(next),score=cost;
        }
        if(score<best)best=score,answer=current;
    }
    return answer;
}
Best old_result(Solver& s){
    const auto l=old_layout(s);
    vector<vector<Box>> b(s.d,vector<Box>(s.n));
    Score a=s.evaluate(l,&b);
    a=s.align(l,b,a);
    Plan p{l.ends,vector<Row>(s.d),1,0};
    for(int d=0;d<s.d;++d){
        p.rows[d].x=get_x(l.width);
        for(int j=0;j<s.n;++j)p.rows[d].y[j]=b[d][j].c;
    }
    auto c=score(s,p);
    assert(a==c.value());
    return {std::move(p),l,c,0};
}
Layout variation(Solver& s,const Layout& base,int t){
    const int n=s.n;
    if(t%7==0||base.ends.size()==1)
        return s.construct(2+s.roll(min(10,n)-1),s.roll(4));
    auto l=base;
    const int g=l.ends.size();
    if(s.roll(3)==0){
        const int i=s.roll(g-1),left=i?l.ends[i-1]:0;
        l.ends[i]=clamp(l.ends[i]+(s.roll(2)?1:-1)*(1+int(s.roll(3))),left+1,l.ends[i+1]-1);
    }else{
        int a=s.roll(g),b=s.roll(g-1);
        if(b>=a)++b;
        const int k=min(l.width[a]-1,1+int(s.roll(37)));
        l.width[a]-=k;l.width[b]+=k;
    }
    return l;
}

void run(Solver& s,Best& best,int mode,Clock::time_point stop,Counters& c){
    Book mem;
    Layout original=best.origin;
    if(best.c.value()==1||s.n<2)return;
    try_fixed(s,best,original,mem,4,stop,c,true);
    if((mode==2||mode==4)&&Clock::now()<stop)
        try_blocks(s,best,original,mem,4,stop,c);
    if(mode>=3){c.cached=mem.hits;return;}
    set<tuple<int,vector<int>,vector<int>>> seen;
    for(int t=0;Clock::now()<stop&&best.c.value()>1;++t){
        ++c.tries;
        const auto l=variation(s,best.origin,t);
        const int block=(mode==2&&t%3==1);
        if(!seen.emplace(block,l.ends,l.width).second){++c.seen;continue;}
        if(block)
            try_blocks(s,best,l,mem,2,stop,c);
        else
            try_fixed(s,best,l,mem,2,stop,c,t%5==1);
    }
    c.cached=mem.hits;
}
} // namespace regimes

namespace temporal31 {
using Clock=regimes::Clock;
using regimes::Plan;
using regimes::Cost;
const Score Inf=(1LL<<58);
struct Stat{long long states=0,updates=0,singles=0,pairs=0,gain=0;};
Stat st;
int overlap(int a,int b,int c,int d){return max(0,min(b,d)-max(a,c));}
struct OneDay{
    int day=-1,y0=0,yend=0,width=0,v0=0,v1=0,v2=0;
    array<int,1001> unary_bonus{};
};
struct Track {
    const Solver& s;
    const Plan& p;
    int g,j,k,l,r;
    vector<OneDay> u;
    vector<int> b;
    Track(const Solver& s,const Plan& p,int g,int j,int k,int l,int r)
        :s(s),p(p),g(g),j(j),k(k),l(l),r(r),u(r-l),b(r-l){
        const int first=g?p.ends[g-1]:0;
        const int groups=p.ends.size();
        for(int d=l;d<r;++d){
            auto& x=u[d-l];const auto& q=p.rows[d];
            x.day=d;x.y0=j==first?0:q.y[j-1];x.yend=q.y[k+1];
            x.width=q.x[g+1]-q.x[g];
            x.v0=s.area[d][j];x.v1=s.area[d][j+1];x.v2=k>j?s.area[d][k+1]:0;
            for(int e:{d-1,d+1})if(0<=e&&e<s.d){
                const auto& n=p.rows[e];
                bool inside=e>=l&&e<r;
                for(int h=0;h<groups;++h){
                    int span=overlap(q.x[g],q.x[g+1],n.x[h],n.x[h+1]);
                    if(!span)continue;
                    for(int z=h?p.ends[h-1]:0;z+1<p.ends[h];++z)
                        if(!(inside&&h==g&&(z==j||z==k)))
                           x.unary_bonus[n.y[z]]+=2*span;
                }
                if(e<d&&inside)b[d-l]=2*overlap(q.x[g],q.x[g+1],n.x[g],n.x[g+1]);
            }
        }
    }
    Score own(int t,int x,int y=-1)const{
        const auto& v=u[t];
        const int h0=x-v.y0,h1=(y<0?v.yend:y)-x,h2=y<0?0:v.yend-y;
        if(h0<=0||h1<=0||(k>j&&h2<=0))return Inf;
        Score loss=100LL*(max(0,v.v0-v.width*h0)+max(0,v.v1-v.width*h1)+(k>j?max(0,v.v2-v.width*h2):0));
        return loss-v.unary_bonus[x]-(y<0?0:v.unary_bonus[y]);
    }
    Score old()const {
        Score z=0;
        for(int d=l;d<r;++d){
            const auto& y=p.rows[d].y;z+=own(d-l,y[j],k>j?y[k]:-1);
            if(d==l)continue;
            const auto& x=p.rows[d-1].y;
            z-=b[d-l]*((y[j]==x[j]||(k>j&&y[j]==x[k]))+(k>j&&(y[k]==x[j]||y[k]==x[k])));
        }
        return z;
    }
    vector<int> critical(bool compressed=true)const{
        vector<int> result;
        vector<int> benefit(s.w+1);
        auto offer=[&](int z,int rank){if(1<=z&&z<s.w)benefit[z]+=rank;};
        if(!compressed && j==k){for(int z=1;z<s.w;++z)result.push_back(z);return result;}
        for(int d=l;d<r;++d){
            const auto& y=p.rows[d].y;
            auto& t=u[d-l];
            offer(y[j],1<<20);if(k>j)offer(y[k],1<<20);
            offer(t.y0+1,64);offer(t.yend-1,64);
            if(k>j){offer(t.y0+2,64);offer(t.yend-2,64);}
            int h0=(t.v0+t.width-1)/t.width,h1=(t.v1+t.width-1)/t.width,h2=(t.v2+t.width-1)/t.width;
            for(int a:{h0,h0-1})offer(t.y0+a,96);
            for(int a:{h1,h1-1})
                if(j==k)offer(t.yend-a,96);
                else offer(y[j]+a,48),offer(y[k]-a,48);
            if(k>j)for(int a:{h2,h2-1})offer(t.yend-a,96);
            for(int z=t.y0+1;z<t.yend;++z)if(t.unary_bonus[z])offer(z,t.unary_bonus[z]);
        }
        for(int z=1;z<s.w;++z)if(benefit[z]>0)result.push_back(z);
        if(k>j&&result.size()>84){
            sort(result.begin(),result.end(),[&](int a,int b){return pair{benefit[a],a}>pair{benefit[b],b};});
            const int baseline=count_if(result.begin(),result.end(),[&](int v){return benefit[v]>=(1<<20);});
            result.resize(max(84,baseline));
            sort(result.begin(),result.end());
        }
        return result;
    }
};

bool single(const Track& t,Plan& p,bool compress=true) {
    auto x=t.critical(compress);
    const int s=x.size(),D=t.r-t.l;
    if(!s)return false;
    vector<Score> dp(s,Inf),next(s,Inf);
    vector<uint16_t> prev(size_t(D)*s);
    for(int j=0;j<s;++j)dp[j]=t.own(0,x[j]);
    for(int d=1;d<D;++d){
        const int best=min_element(dp.begin(),dp.end())-dp.begin();
        for(int j=0;j<s;++j){
            Score z=t.own(d,x[j]);
            next[j]=Inf;
            if(z>=Inf)continue;
            if(dp[j]-t.b[d]<=dp[best]){
                next[j]=z+dp[j]-t.b[d];prev[d*s+j]=j;
            }else{
                next[j]=z+dp[best];prev[d*s+j]=best;
            }
        }
        swap(dp,next);
    }
    int k=min_element(dp.begin(),dp.end())-dp.begin();
    Score was=t.old(),now=dp[k];
    assert(now<=was);
    ++st.singles;st.states+=D*s;
    if(now>=was)return false;
    for(int d=D-1;d>=0;--d){p.rows[t.l+d].y[t.j]=x[k];if(d)k=prev[d*s+k];}
    ++st.updates;st.gain+=was-now;
    return true;
}

bool two(const Track& t,Plan& p) {
    auto lab=t.critical();
    const int S=lab.size(),D=t.r-t.l,B=S*S;
    if(S<2)return false;
    assert(B<65536);
    vector<Score> dp(B,Inf),next(B,Inf),at(S,Inf);
    vector<uint16_t> prev(size_t(D)*B);
    vector<int> arg(S),init;
    for(int i=0;i<S;++i)for(int j=i+1;j<S;++j){
        int id=i*S+j;dp[id]=t.own(0,lab[i],lab[j]);if(dp[id]<Inf)init.push_back(id);
    }
    for(int d=1;d<D;++d){
        fill(at.begin(),at.end(),Inf);
        int global=-1;
        for(int id:init)if(dp[id]<Inf){
            int i=id/S,j=id%S;
            if(dp[id]<at[i])at[i]=dp[id],arg[i]=id;
            if(dp[id]<at[j])at[j]=dp[id],arg[j]=id;
            if(global<0||dp[id]<dp[global])global=id;
        }
        assert(global>=0);
        fill(next.begin(),next.end(),Inf);
        vector<int> feasible;feasible.reserve(init.size()+20);
        for(int i=0;i<S;++i)for(int j=i+1;j<S;++j){
            int idx=i*S+j;
            Score local=t.own(d,lab[i],lab[j]);
            if(local>=Inf)continue;
            Score val=dp[global];int src=global;
            const int reward=t.b[d];
            if(at[i]-reward<val)val=at[i]-reward,src=arg[i];
            if(at[j]-reward<val)val=at[j]-reward,src=arg[j];
            if(dp[idx]-2LL*reward<val)val=dp[idx]-2LL*reward,src=idx;
            next[idx]=val+local;prev[d*B+idx]=src;
            feasible.push_back(idx);
        }
        swap(dp,next);swap(init,feasible);
    }
    int k=min_element(dp.begin(),dp.end())-dp.begin();
    Score was=t.old(),now=dp[k];
    assert(now<=was);
    ++st.pairs;st.states+=D*B;
    if(now>=was)return false;
    for(int d=D-1;d>=0;--d){
        auto& y=p.rows[t.l+d].y;
        y[t.j]=lab[k/S];y[t.k]=lab[k%S];
        if(d)k=prev[d*B+k];
    }
    ++st.updates;st.gain+=was-now;
    return true;
}
struct TrackID{int g,j,z;};
vector<TrackID> all(const Plan& p) {
    vector<TrackID> x;
    for(int g=0;g<int(p.ends.size());++g)for(int j=g?p.ends[g-1]:0;j+1<p.ends[g];++j)x.push_back({g,j,p.ends[g]-1});
    return x;
}
bool sweep(const Solver& s,regimes::Best& best,int passes,int mode,Clock::time_point stop){
    auto& p=best.p;
    const Score saved=st.gain;
    auto q=all(p);
    if(q.empty())return false;
    const auto old=best.c;
    for(int round=0;round<passes;++round){
        bool changed=false;
        if(round&1)reverse(q.begin(),q.end());
        for(auto [g,j,z]:q){
            if(Clock::now()>=stop)break;
            Track t(s,p,g,j,j,0,s.d);
            changed|=single(t,p,AHC031_COMPRESS!=0);
        }
        if(mode>=2)for(auto [g,j,z]:q){
            if(Clock::now()>=stop)break;
            if(j+1>=z)continue;
            Track t(s,p,g,j,j+1,0,s.d);
            changed|=two(t,p);
        }
        if(!changed||Clock::now()>=stop)break;
    }
    if(mode>=3)for(int i=0;i<80&&Clock::now()<stop;++i){
        const auto [g,j,z]=q[(i*37+i/7)%q.size()];
        const int l=(i*13+i/5)%s.d,r=min(s.d,l+5+(i%11));
        if(r-l<=1)continue;
        const bool pair=i%2&&j+1<z;
        Track t(s,p,g,j,j+pair,l,r);
        if(pair)two(t,p);else single(t,p,AHC031_COMPRESS!=0);
    }
    best.c=regimes::score(s,p);
    assert(old.value()-best.c.value()==st.gain-saved);
    return best.c.value()<old.value();
}
pair<vector<vector<Box>>,Score> labels(const Solver& s,vector<vector<Box>> b){
    Score gain=0;
    for(int d=0;d<s.d;++d){
        const auto get=[](const Box& q){return (q.c-q.a)*(q.d-q.b);};
        for(int k=0;k<s.n;++k)gain+=100LL*max(0,s.area[d][k]-get(b[d][k]));
        stable_sort(b[d].begin(),b[d].end(),[&](const Box&a,const Box&c){return get(a)<get(c);});
        for(int k=0;k<s.n;++k)gain-=100LL*max(0,s.area[d][k]-get(b[d][k]));
    }
    assert(gain>=0);return {std::move(b),gain};
}
} // namespace temporal31

namespace vertical31 {
using Clock=regimes::Clock;
using regimes::Plan;
constexpr Score INF=1LL<<57;
using temporal31::overlap;
struct Stats {long long gain=0,updates=0,paths=0,states=0;};
Stats stats;
struct Station {
    int l=0,r=0,old=0,degree=0;
    array<Score,1001> unary{};
};
struct Shift {
    array<int,4> same{};
};
int gy(const Plan&p,int a,int g,int b,int h){
    const int x=g?p.ends[g-1]:0,y=h?p.ends[h-1]:0;
    return regimes::equal_count(p.rows[a].y.data()+x,p.rows[a].y.data()+p.ends[g]-1,
                                p.rows[b].y.data()+y,p.rows[b].y.data()+p.ends[h]-1);
}
int covered(int l,int r,int x,int y){return max(0,min(r,y)-max(l,x));}
struct Axis {
    const Solver& s;
    const Plan& p;
    int sep,B,E;
    vector<Station> f;
    vector<Shift> relation;
    vector<int> positions;
    Axis(const Solver&s,const Plan&p,int sep,int B,int E,int cap=90)
        :s(s),p(p),sep(sep),B(B),E(E),f(E-B),relation(E-B) {
        const int G=p.ends.size();
        vector<int> merit(s.w+1);
        const auto offer=[&](int x,int d){if(1<=x&&x<s.w)merit[x]+=d;};
        const auto range_group=[&](int g){return pair{g?p.ends[g-1]:0,p.ends[g]};};
        const auto [i0,i1]=range_group(sep-1);
        const auto [i2,i3]=range_group(sep);
        const int lines0=i1-i0-1,lines1=i3-i2-1;
        for(int a=B;a<E;++a){
            auto& x=f[a-B];const auto& v=p.rows[a];
            x.l=v.x[sep-1];x.r=v.x[sep+1];x.old=v.x[sep];
            x.degree=(a>0)+(a+1<s.d);
            offer(x.old,1<<20);offer(x.l+1,80);offer(x.r-1,80);
            for(int z:{0,1})for(int i=z?i2:i0;i<(z?i3:i1);++i){
                const int first=z?i2:i0;
                int h=v.y[i]-(i==first?0:v.y[i-1]);
                int w=(s.area[a][i]+h-1)/h;
                for(int q:{w-1,w})offer(z?x.r-q:x.l+q,70);
            }
            for(int e:{a-1,a+1})if(0<=e&&e<s.d){
                const auto& q=p.rows[e];
                for(int j=1;j<G;++j)
                    if(j!=sep||e<B||e>=E)offer(q.x[j],x.l<q.x[j]&&q.x[j]<x.r?110:0);
            }
        }
        for(int i=25;i<s.w;i+=25)offer(i,1);
        for(int i=1;i<s.w;++i)if(merit[i])positions.push_back(i);
        if(int(positions.size())>cap){
            sort(positions.begin(),positions.end(),[&](int a,int b){return pair{merit[a],a}>pair{merit[b],b};});
            int root=count_if(positions.begin(),positions.end(),[&](int x){return merit[x]>=(1<<20);});
            positions.resize(max(root,cap));sort(positions.begin(),positions.end());
        }
        for(int a=B;a<E;++a){
            auto& u=f[a-B];
            const auto& v=p.rows[a];
            for(int x:positions){
                u.unary[x]=INF;
                if(x<=u.l||x>=u.r)continue;
                Score price=1LL*u.degree*(lines0*(x-u.l)+lines1*(u.r-x));
                for(int side:{0,1})for(int j=side?i2:i0;j<(side?i3:i1);++j){
                    int w=side?u.r-x:x-u.l;
                    int h=v.y[j]-(j==(side?i2:i0)?0:v.y[j-1]);
                    price+=100LL*max(0,s.area[a][j]-w*h);
                }
                u.unary[x]=price;
            }
            for(int e:{a-1,a+1})if(0<=e&&e<s.d){
                bool live=e>=B&&e<E;
                const auto& v=p.rows[e];
                int y[2][regimes::GMAX]{};
                for(int h=0;h<G;++h){
                    if(live&&(h==sep-1||h==sep))continue;
                    y[0][h]=gy(p,a,sep-1,e,h);
                    y[1][h]=gy(p,a,sep,e,h);
                }
                for(int x:positions)if(u.unary[x]<INF){
                    int common=0;
                    for(int h=0;h<G;++h){
                        if(live&&(h==sep-1||h==sep))continue;
                        common+=y[0][h]*covered(u.l,x,v.x[h],v.x[h+1])
                                +y[1][h]*covered(x,u.r,v.x[h],v.x[h+1]);
                    }
                    u.unary[x]-=2LL*common;
                    for(int h=1;h<G;++h)
                        if((!live||h!=sep)&&v.x[h]==x){u.unary[x]-=2LL*s.H();break;}
                }
            }
            if(a>B)for(int i=0;i<2;++i)for(int j=0;j<2;++j)
                relation[a-B].same[i*2+j]=gy(p,a-1,sep-1+i,a,sep-1+j);
        }
    }
    Score edge(int i,int x,int y)const{
        const auto& a=f[i-1];const auto& b=f[i];const auto& c=relation[i].same;
        int len=c[0]*overlap(a.l,x,b.l,y)+c[1]*overlap(a.l,x,y,b.r)
               +c[2]*overlap(x,a.r,b.l,y)+c[3]*overlap(x,a.r,y,b.r);
        return -2LL*(len+(x==y?s.H():0));
    }
    Score old()const{
        Score z=0;
        for(int i=0;i<int(f.size());++i){
            z+=f[i].unary[f[i].old];
            if(i)z+=edge(i,f[i-1].old,f[i].old);
        }
        return z;
    }
};
bool update(const Axis&t,Plan& p){
    const auto& x=t.positions;
    const int N=x.size(),D=t.E-t.B;
    if(!N)return false;
    vector<Score> dp(N,INF),next(N,INF);
    vector<uint16_t> prev(size_t(D)*N);
    vector<int> active;
    for(int i=0;i<N;++i){dp[i]=t.f[0].unary[x[i]];if(dp[i]<INF)active.push_back(i);}
    for(int d=1;d<D;++d){
        vector<int> got;got.reserve(active.size());
        for(int j=0;j<N;++j){
            Score add=t.f[d].unary[x[j]];next[j]=INF;
            if(add>=INF)continue;
            Score best=INF;int end=-1;
            for(int i:active){
                Score v=dp[i]+t.edge(d,x[i],x[j]);
                if(v<best)best=v,end=i;
            }
            assert(end>=0);prev[d*N+j]=end;next[j]=best+add;got.push_back(j);
        }
        stats.states+=1LL*active.size()*got.size();
        swap(active,got);swap(next,dp);
    }
    int k=min_element(dp.begin(),dp.end())-dp.begin();
    ++stats.paths;
    Score before=t.old(),after=dp[k];assert(after<=before);
    if(after>=before)return false;
    ++stats.updates;stats.gain+=before-after;
    for(int d=D-1;d>=0;--d){
        p.rows[t.B+d].x[t.sep]=x[k];if(d)k=prev[d*N+k];
    }
    return true;
}
bool sweep(const Solver&s,regimes::Best& b,int mode,Clock::time_point stop){
    const Score old=b.c.value(),saved=stats.gain;
    const int G=b.p.ends.size();
    for(int pass=0;pass<2;++pass){
        bool changed=false;
        for(int i=1;i<G;++i){
            if(Clock::now()>=stop)break;
            const int t=pass%2?G-i:i;
            Axis q(s,b.p,t,0,s.d);changed|=update(q,b.p);
        }
        if(!changed)break;
    }
    if(mode>=2)for(int k=0;k<35&&G>1&&Clock::now()<stop;++k){
        int i=1+k%(G-1),lo=(11*k+3*(k/(G-1)))%s.d,hi=min(s.d,lo+6+k%9);
        if(hi<=lo+1)continue;
        Axis q(s,b.p,i,lo,hi,60);update(q,b.p);
    }
    b.c=regimes::score(s,b.p);
    assert(old-b.c.value()==stats.gain-saved);
    return b.c.value()<old;
}
} // namespace vertical31

namespace spine31 {
using Clock=regimes::Clock;
struct Stat{long long tries=0,kept=0,deficit_prunes=0,groups=0;int besth=0,bestk=0;};
Stat stats;
struct Decision {
    vector<vector<int>> first,second;
    Score insufficient=0;
};
using Banks = vector<vector<uint64_t>>;
int picked_sum(const vector<int>& a,const vector<int>& comb){
    int v=0;for(int i:comb)v+=a[i];return v;
}
vector<int> balance(const vector<int>& a,int count,int target,int lo,int hi){
    constexpr int quantum=192;
    const int n=a.size();
    vector<int> wt(n);int maxv=0;
    for(int i=0;i<n;++i)maxv+=wt[i]=(a[i]+quantum/2)/quantum;
    const int w=(maxv+64)/64;
    Banks b(count+1,vector<uint64_t>(w));
    vector<vector<uint16_t>> via(count+1,vector<uint16_t>(maxv+1,UINT16_MAX));
    b[0][0]=1;
    for(int i=0;i<n;++i){
        const int d=wt[i]/64,o=wt[i]%64;
        for(int k=min(count,i+1);k>=1;--k){
            for(int j=d;j<w;++j){
                uint64_t take=b[k-1][j-d]<<o;
                if(o&&j>d)take|=b[k-1][j-d-1]>>(64-o);
                uint64_t x=take&~b[k][j];
                b[k][j]|=take;
                while(x){
                    int idx=64*j+countr_zero(x);x&=x-1;
                    assert(idx<=maxv);
                    via[k][idx]=i;
                }
            }
        }
    }
    auto weight=[&](int s){
        return 1000000LL*(max(0,lo-s)+max(0,s-hi))+abs(s-target);
    };
    Score best=(1LL<<61);vector<int> answer;
    int aim=min(maxv,target/quantum),found=0;
    for(int off=0;off<=maxv&&found<24;++off)for(int dx:{off,-off}){
        if(!dx&&found)continue;
        int p=aim+dx;
        if(p<0||p>maxv||via[count][p]==UINT16_MAX)continue;
        vector<int> z;
        for(int k=count;k>=1;--k){
            int i=via[k][p];assert(i<n);
            z.push_back(i);p-=wt[i];
        }
        assert(p==0);++found;
        Score f=weight(picked_sum(a,z));
        if(f<best)best=f,answer=std::move(z);
        if(!best)break;
    }
    assert(int(answer.size())==count);
    vector<unsigned char> used(n);for(int i:answer)used[i]=1;
    int val=picked_sum(a,answer);
    // Repair rounding against the exact requested areas, not their bins.
    for(int iter=0;iter<8;++iter){
        int x=-1,y=-1;Score base=weight(val),better=base;
        for(int i=0;i<n;++i)if(used[i])for(int j=0;j<n;++j)if(!used[j]){
            Score g=weight(val-a[i]+a[j]);
            if(g<better)better=g,x=i,y=j;
        }
        if(x<0)break;
        val+=a[y]-a[x];used[x]=0;used[y]=1;
    }
    answer.clear();
    for(int j=0;j<n;++j)if(used[j])answer.push_back(j);
    return answer;
}
Decision assign(const Solver& s,int h,int k,Clock::time_point stop){
    Decision q;
    const int a=h*s.w,b=(s.H()-h)*s.w;
    for(int d=0;d<s.d;++d){
        if((d&3)==0&&Clock::now()>=stop)return {};
        const auto& request=s.area[d];
        int total=accumulate(request.begin(),request.end(),0);
        auto left=balance(request,k,int(1LL*total*h/s.H()),total-b,a);
        int vl=picked_sum(request,left);
        q.insufficient+=100LL*(max(0,vl-a)+max(0,total-vl-b));
        vector<int> right;
        for(int i=0,j=0;i<s.n;++i){
            if(j<int(left.size())&&i==left[j])++j;else right.push_back(i);
        }
        q.first.push_back(std::move(left));q.second.push_back(std::move(right));
    }
    return q;
}
Solver build(const Solver& s,const vector<vector<int>>& ids,int h){
    Solver x;
    x.n=ids.front().size();x.w=s.w;x.h=h;x.d=s.d;
    x.area.assign(s.d,{});
    for(int d=0;d<s.d;++d)for(int j:ids[d])x.area[d].push_back(s.area[d][j]);
    return x;
}
bool offer(const Solver& s,vector<vector<Box>>& solution,Score& best,int h,int k,
           Clock::time_point stop,int ms){
    const auto deadline=min(stop,Clock::now()+chrono::milliseconds(ms));
    if(h<1||h>=s.H()||k<1||k>=s.n)return false;
    ++stats.tries;
    auto a=assign(s,h,k,deadline);
    if(a.first.empty()||Clock::now()>=deadline)return false;
    if(a.insufficient+1>=best){++stats.deficit_prunes;return false;}
    auto top=build(s,a.first,h),bot=build(s,a.second,s.H()-h);
    auto x=regimes::old_result(top);
    if(Clock::now()>=stop)return false;
    auto y=regimes::old_result(bot);
    if(Clock::now()>=stop)return false;
    const auto middle=Clock::now()+(deadline-Clock::now())/2;
    regimes::Counters c,g;
    if(Clock::now()<middle)regimes::run(top,x,2,middle,c);
    if(Clock::now()<deadline)regimes::run(bot,y,2,deadline,g);
    auto b0=regimes::boxes(top,x.p),b1=regimes::boxes(bot,y.p);
    // The seam at y=h is constant across all days and is disjoint from
    // each band's internal horizontal segments. Vertical segments touch,
    // but do not overlap across the seam. Objective decomposes exactly.
    Score value=x.c.value()+y.c.value()-1;
    if(value>=best)return false;
    for(int d=0;d<s.d;++d){
        for(int j=0;j<int(a.first[d].size());++j)
            solution[d][a.first[d][j]]=b0[d][j];
        for(int j=0;j<int(a.second[d].size());++j){
            auto q=b1[d][j];q.a+=h;q.c+=h;
            solution[d][a.second[d][j]]=q;
        }
    }
    best=value;stats.besth=h;stats.bestk=k;++stats.kept;stats.groups=x.p.ends.size()+y.p.ends.size();
    return true;
}
void search(const Solver& s,vector<vector<Box>>& b,Score& best,Clock::time_point stop){
    constexpr pair<int,int> setups[]={{500,0},{330,0},{670,0},{440,0},{580,0},{500,-1},{500,1},{310,-1},{690,1},{540,-2},{460,2},{400,0},{600,0}};
    for(auto [h,delta]:setups){
        if(Clock::now()+chrono::milliseconds(18)>=stop||best<=1)break;
        int k=clamp((s.n*h+500)/1000+delta,1,s.n-1);
        offer(s,b,best,h,k,stop,AHC031_SPINE_SLOT);
    }
}
} // namespace spine31

namespace templates31 {
using Clock=regimes::Clock;
struct Edge {int c,l,r; auto operator<=>(const Edge&)const=default;};
using Walls=array<vector<Edge>,2>;
int capacity(Box b){return (b.c-b.a)*(b.d-b.b);}
auto key(Box b){return tuple(capacity(b),b.a,b.b,b.c,b.d);}
bool cmp(Box a,Box b){return key(a)<key(b);}
Walls walls(const vector<Box>& box,int h,int w){
    Walls e;for(auto [a,b,c,d]:box){
        if(a>0)e[0].push_back({a,b,d});
        if(c<h)e[0].push_back({c,b,d});
        if(b>0)e[1].push_back({b,a,c});
        if(d<w)e[1].push_back({d,a,c});
    }
    for(auto& v:e){
        sort(v.begin(),v.end());int i=0;
        for(auto q:v){
            if(i&&v[i-1].c==q.c&&q.l<=v[i-1].r)v[i-1].r=max(v[i-1].r,q.r);
            else v[i++]=q;
        }
        v.resize(i);
    }
    return e;
}
int length(const Walls& a){
    int n=0;for(auto& e:a)for(auto q:e)n+=q.r-q.l;return n;
}
int overlap(const Walls& a,const Walls& b){
    int n=0;
    for(int k=0;k<2;++k){
        size_t i=0,j=0;const auto &u=a[k],&v=b[k];
        while(i<u.size()&&j<v.size()){
            Edge x=u[i],y=v[j];
            if(x.c<y.c){++i;continue;}
            if(y.c<x.c){++j;continue;}
            n+=max(0,min(x.r,y.r)-max(x.l,y.l));
            i+=x.r<=y.r;j+=y.r<=x.r;
        }
    }
    return n;
}
struct Shape {vector<Box> b;Walls e;vector<Score> u;int n;};
struct Pool {
    vector<Shape> t;
    vector<vector<int>> trans,order;
    const Solver& s;
    explicit Pool(const Solver& s_):order(s_.d,vector<int>(s_.n)),s(s_){
        for(int d=0;d<s.d;++d){
            iota(order[d].begin(),order[d].end(),0);
            stable_sort(order[d].begin(),order[d].end(),[&](int a,int b){return s.area[d][a]<s.area[d][b];});
        }
    }
    int add(vector<Box> b){
        sort(b.begin(),b.end(),cmp);
        for(int i=0;i<int(t.size());++i)if(equal(t[i].b.begin(),t[i].b.end(),b.begin(),
                    [](Box a,Box b){return key(a)==key(b);}))return i;
        Shape a{std::move(b),{},vector<Score>(s.d),0};a.e=walls(a.b,s.H(),s.w);a.n=length(a.e);
        vector<int> cap;for(auto x:a.b)cap.push_back(capacity(x));
        for(int d=0;d<s.d;++d)for(int j=0;j<s.n;++j)
            a.u[d]+=100LL*max(0,s.area[d][order[d][j]]-cap[j]);
        vector<int> e;
        for(int i=0;i<int(t.size());++i){
            int w=a.n+t[i].n-2*overlap(a.e,t[i].e);
            trans[i].push_back(w);e.push_back(w);
        }
        e.push_back(0);trans.push_back(std::move(e));t.push_back(std::move(a));
        return int(t.size())-1;
    }
    pair<Score,vector<int>> solve()const{
        const int m=t.size();
        vector<Score> p(m),q(m);
        vector<vector<int>> from(s.d,vector<int>(m));
        for(int j=0;j<m;++j)p[j]=t[j].u[0];
        for(int d=1;d<s.d;++d){
            for(int j=0;j<m;++j){
                const int* e=trans[j].data();
                Score v=p[j];int best=j;
                for(int i=0;i<m;++i)if(p[i]+e[i]<v)v=p[i]+e[best=i];
                q[j]=t[j].u[d]+v;from[d][j]=best;
            }
            p.swap(q);
        }
        int j=min_element(p.begin(),p.end())-p.begin();
        Score v=p[j]+1;vector<int> path(s.d);
        for(int d=s.d-1;d>=0;--d){path[d]=j;j=from[d][j];}
        return {v,std::move(path)};
    }
    vector<vector<Box>> reconstruct(const vector<int>& p)const{
        vector<vector<Box>> b(s.d,vector<Box>(s.n));
        for(int d=0;d<s.d;++d)for(int j=0;j<s.n;++j)b[d][order[d][j]]=t[p[d]].b[j];
        return b;
    }
};
vector<Box> strips(Solver& q,const vector<int>& end,const vector<int>& preference){
    auto w=regimes::requirements(q,end)[0];
    if(accumulate(w.begin(),w.end(),0)>q.w)w=regimes::cost_recovery(q,end,0,std::move(w));
    int left=q.w-accumulate(w.begin(),w.end(),0);
    if(!preference.empty())for(int j=0;j<int(w.size());++j){int u=min(left,max(0,preference[j]-w[j]));w[j]+=u;left-=u;}
    w.back()+=left;
    return regimes::boxes(q,regimes::static_plan(q,Layout{end,w}))[0];
}
// Peak envelope: splitting by count or demand is only a template generator;
// real choice is the full multi-day objective, never this proxy.
void guillotine(vector<Box>& b,Box z,const vector<int>& demand,const vector<int>& sum,int l,int r,int mode,int depth){
    if(r-l==1){b[l]=z;return;}
    int hh=z.c-z.a,ww=z.d-z.b;
    int k=l+(r-l)/2;
    if(mode&1){
        int t=sum[l]+(sum[r]-sum[l])/2;
        k=clamp(int(lower_bound(sum.begin()+l+1,sum.begin()+r,t)-sum.begin()),l+1,r-1);
    }
    bool x=ww>=hh;
    if((mode&2)&&depth==0)x=!x;
    if((x?ww:hh)<2)x=!x;
    int dim=x?ww:hh,a0=x?hh:ww;
    // Guarantee each child has at least one unit cell per customer.
    int lo=(k-l+a0-1)/a0,hi=dim-(r-k+a0-1)/a0;
    if(lo>hi){x=!x;dim=x?ww:hh;a0=x?hh:ww;lo=(k-l+a0-1)/a0;hi=dim-(r-k+a0-1)/a0;}
    if(lo>hi){const int half=dim/2;k=l+clamp(k-l,max(1,r-l-(dim-half)*a0),min(r-l-1,half*a0));lo=hi=half;}
    assert(1<=lo&&lo<=hi&&hi<dim&&k>l&&k<r);
    int d0=sum[k]-sum[l],d1=sum[r]-sum[k],fitsLo=(d0+a0-1)/a0,fitsHi=dim-(d1+a0-1)/a0;
    int m=clamp(int((1LL*d0*dim+(d0+d1)/2)/max(1,d0+d1)),lo,hi);
    if(max(lo,fitsLo)<=min(hi,fitsHi))m=clamp(m,max(lo,fitsLo),min(hi,fitsHi));
    Box f=z,g=z;
    if(x)f.d=g.b=z.b+m;else f.c=g.a=z.a+m;
    guillotine(b,f,demand,sum,l,k,mode,depth+1);guillotine(b,g,demand,sum,k,r,mode,depth+1);
}
struct Stats {Score gain0=0,gain1=0,gain2=0;int count=0,epochs=0,new_days=0;long long us=0;};
Stats stats;
void search(const Solver& s,const regimes::Plan& p,vector<vector<Box>>& b,Score& value,int mode,Clock::time_point deadline){
    auto start=Clock::now();
    if(value<=1)return;
    Pool pool(s);for(auto x:b)pool.add(std::move(x));int original=pool.t.size(),level1=original;
    auto best=pool.solve();assert(best.first<=value);
    stats.gain0=value-best.first;
    if(mode>=2&&best.first>1){
        struct Window{int a,b;Score priority;};
        vector<Window> windows;
        for(int len:{2,3,4,6,8,12,18,32})for(int a=0;a+len<=s.d;++a){
            Score loss=0;
            for(int d=a;d<a+len;++d){
                loss+=pool.t[best.second[d]].u[d];
                if(d>a)loss+=pool.trans[best.second[d-1]][best.second[d]];
            }
            if(loss)windows.push_back({a,a+len,100*loss/(2+len)});
        }
        stable_sort(windows.begin(),windows.end(),[](auto a,auto b){return a.priority>b.priority;});
        Solver q{ s.w,1,s.n,s.H(),{vector<int>(s.n)} };
        int processed=0;
        for(auto [a,e,ignore]:windows){
            if(Clock::now()+chrono::milliseconds(5)>=deadline||pool.t.size()>110||processed++>=68)break;
            auto& peak=q.area[0];fill(peak.begin(),peak.end(),0);
            for(int d=a;d<e;++d)for(int i=0;i<s.n;++i)peak[i]=max(peak[i],s.area[d][pool.order[d][i]]);
            vector<int> w;const auto& r=p.rows[(a+e-1)/2];for(int i=0;i<int(p.ends.size());++i)w.push_back(r.x[i+1]-r.x[i]);
            pool.add(strips(q,p.ends,w));
            if(mode>=3){
                vector<int> sum{0};for(int x:peak)sum.push_back(sum.back()+x);
                vector<Box> boxes(s.n);
                for(int k=0;k<4;++k){guillotine(boxes,{0,0,s.H(),s.w},peak,sum,0,s.n,k,0);pool.add(boxes);}
            }
        }
        if(int(pool.t.size())>original){
            auto q=pool.solve();assert(q.first<=best.first);
            stats.gain1=best.first-q.first;best=std::move(q);
        }
        level1=pool.t.size();
    }
    if(mode>=4&&best.first>1){
        // Interpolate two observed vertical skeletons without making either
        // source geometry's individual day mandatory. Repair heights on the
        // per-rank peaks of the pair's whole late/early window.
        Solver q{s.w,1,s.n,s.H(),{vector<int>(s.n)}};
        for(int d=1;d<s.d;++d){
            if(Clock::now()+chrono::milliseconds(7)>=deadline||pool.t.size()>144)break;
            if(best.second[d-1]==best.second[d])continue;
            auto& demand=q.area[0];
            for(int j=0;j<s.n;++j)demand[j]=max(s.area[d-1][pool.order[d-1][j]],s.area[d][pool.order[d][j]]);
            for(int k:{1,2,3}){
                auto v=regimes::requirements(q,p.ends)[0];
                int prev=0;
                for(int j=0;j<int(v.size());++j){
                    int h=(k*p.rows[d].x[j+1]+(4-k)*p.rows[d-1].x[j+1])/4;v[j]=h-prev;prev=h;
                }
                if(*min_element(v.begin(),v.end())>=1)
                    pool.add(regimes::boxes(q,regimes::static_plan(q,Layout{p.ends,v}))[0]);
            }
        }
        if(int(pool.t.size())>level1){
            auto q=pool.solve();assert(q.first<=best.first);
            stats.gain2=best.first-q.first;best=std::move(q);
        }
    }
    stats.count=pool.t.size();
    for(int d=0;d<s.d;++d){stats.epochs+=d==0||best.second[d]!=best.second[d-1];stats.new_days+=best.second[d]>=original;}
    if(best.first<value){value=best.first;b=pool.reconstruct(best.second);}
    stats.us=chrono::duration_cast<chrono::microseconds>(Clock::now()-start).count();
}
} // namespace templates31
namespace columns31 {
using Clock=regimes::Clock;
using Cut=vector<uint16_t>;
struct Stats{int tried=0,edits=0,states=0;Score gain=0;long long us=0;};
Stats stats;
Cut get(const regimes::Row& r,int l,int h){return Cut(r.y.begin()+l,r.y.begin()+h-1);}
int equal(const Cut& a,const Cut& b){
    int x=0;size_t i=0,j=0;while(i<a.size()&&j<b.size()){
        if(a[i]<b[j])++i;else if(a[i]>b[j])++j;else ++x,++i,++j;
    }return x;
}
int span(const regimes::Row&a,const regimes::Row&b,int i,int j){
    return max(0,min(a.x[i+1],b.x[j+1])-max(a.x[i],b.x[j]));
}
bool update(const Solver& s,regimes::Best& best,int g,int mode,Clock::time_point stop){
    auto& p=best.p;const int D=s.d,H=s.H(),G=p.ends.size(),first=g?p.ends[g-1]:0,last=p.ends[g];
    if(last-first<=1||D<=1)return false;
    vector<Cut> pool;vector<int> old(D); 
    auto add=[&](Cut q){auto i=find(pool.begin(),pool.end(),q);if(i!=pool.end())return int(i-pool.begin());pool.push_back(std::move(q));return int(pool.size())-1;};
    for(int d=0;d<D;++d)old[d]=add(get(p.rows[d],first,last));
    if(mode>=2)for(int len:{2,3,5,8,D})for(int a=0;a+len<=D&&pool.size()<64;++a){
        auto peak=s.area[a];int wmin=INT_MAX,wmax=1,wmed=p.rows[a+len/2].x[g+1]-p.rows[a+len/2].x[g];
        for(int d=a;d<a+len;++d){
            const auto& q=p.rows[d];int w=q.x[g+1]-q.x[g];wmin=min(wmin,w);wmax=max(wmax,w);
            for(int j=first;j<last;++j)peak[j]=max(peak[j],s.area[d][j]);
        }
        for(int width:{wmin,wmed,wmax}){
            int h[50];regimes::deficiency(peak,first,last,width,H,h);
            Cut cuts;int y=0;
            for(int j=0;j<last-first-1;++j){y+=h[j];cuts.push_back(y);}
            add(std::move(cuts));
        }
    }
    const int K=pool.size();if(K<=1)return false;
    vector<vector<pair<int,Cut>>> fixed(D);vector<int> common(D);
    for(int d=0;d<D;++d){
        const auto& r=p.rows[d];
        if(d)common[d]=span(r,p.rows[d-1],g,g);
        for(int t:{d-1,d+1})if(0<=t&&t<D){
            for(int j=0,l=0;j<G;l=p.ends[j++]){
                const int w=j==g?0:span(r,p.rows[t],g,j);
                if(w&&p.ends[j]-l>1)fixed[d].push_back({2*w,get(p.rows[t],l,p.ends[j])});
            }
        }
    }
    vector<vector<uint16_t>> common_y(K,vector<uint16_t>(K));
    for(int i=0;i<K;++i)for(int j=0;j<=i;++j)common_y[i][j]=common_y[j][i]=equal(pool[i],pool[j]);
    auto mono=[&](int d,int i){
        int y=0,w=p.rows[d].x[g+1]-p.rows[d].x[g];
        int penalty=0;
        for(int j=first;j<last;++j){
            const int z=(j+1==last)?H:pool[i][j-first];
            penalty+=100*max(0,s.area[d][j]-(z-y)*w);y=z;
        }
        for(const auto& [w,u]:fixed[d])penalty-=w*equal(u,pool[i]);
        return penalty;
    };
    vector<Score> dp(K),tmp(K);vector<vector<int>> from(D,vector<int>(K,-1));
    Score old_cost=0;
    for(int d=0;d<D;++d){
        if((d&7)==0&&Clock::now()>=stop)return false;
        int weight=2*common[d];
        old_cost+=mono(d,old[d]);if(d)old_cost-=weight*common_y[old[d]][old[d-1]];
        for(int j=0;j<K;++j){
            Score z=0;int k=-1;
            if(d){
                const uint16_t* c=common_y[j].data();
                z=dp[j]-weight*c[j];k=j;
                for(int i=0;i<K;++i)if(dp[i]-weight*c[i]<z)z=dp[i]-weight*c[k=i];
            }
            tmp[j]=z+mono(d,j);from[d][j]=k;
        }
        dp.swap(tmp);
    }
    ++stats.tried;stats.states+=D*K;
    int k=min_element(dp.begin(),dp.end())-dp.begin();
    Score gain=old_cost-dp[k];
    if(!gain)return false;assert(gain>0);
    for(int d=D-1;d>=0;--d){copy(pool[k].begin(),pool[k].end(),p.rows[d].y.begin()+first);k=from[d][k];}
    const auto exact=regimes::score(s,p);assert(best.c.value()-gain==exact.value());
    best.c=exact;++stats.edits;stats.gain+=gain;return true;
}
void sweep(const Solver& s,regimes::Best& b,int mode,Clock::time_point deadline){
    auto start=Clock::now();
    for(int pass=0;pass<2&&Clock::now()<deadline;++pass){
        bool improved=false;const int G=b.p.ends.size();
        for(int k=0;k<G&&Clock::now()<deadline;++k)improved|=update(s,b,pass?G-1-k:k,mode,deadline);
        if(!improved)break;
    }
    stats.us+=chrono::duration_cast<chrono::microseconds>(Clock::now()-start).count();
}
} // namespace columns31

#ifndef AHC031_TEMPLATE
#define AHC031_TEMPLATE 3
#endif
#ifndef AHC031_TEMPLATE_RESERVE
#define AHC031_TEMPLATE_RESERVE 105
#endif
#ifndef AHC031_COL
#define AHC031_COL 0
#endif
#ifndef AHC031_TEST
int main(){
    const auto start=regimes::Clock::now();
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Solver s;
    if(!(cin>>s.w>>s.d>>s.n))return 1;
    s.area.assign(s.d,vector<int>(s.n));
    for(auto& row:s.area)for(int& a:row)cin>>a;
    auto best=regimes::old_result(s);
    const auto root=best.c;
    regimes::Counters stats;
    const auto end=start+chrono::milliseconds(AHC031_TOTAL_MS);
    const auto workend=end-chrono::milliseconds(AHC031_TEMPLATE?min(AHC031_TEMPLATE_RESERVE,AHC031_TOTAL_MS/3):0);
    const auto stop=AHC031_SPINE?workend-chrono::milliseconds(min(AHC031_SPINE_RESERVE,AHC031_TOTAL_MS/2)):workend;
    if constexpr(AHC031_MODE){
        if constexpr(AHC031_TIME_MODE>0||AHC031_VERTICAL_MODE>0){
            const auto front=stop-chrono::milliseconds(min(AHC031_TEMP_RESERVE,AHC031_TOTAL_MS/2));
            regimes::run(s,best,AHC031_MODE,front,stats);
            if constexpr(AHC031_VERTICAL_MODE>0){
                if(best.c.value()>1&&regimes::Clock::now()<stop)
                    vertical31::sweep(s,best,AHC031_VERTICAL_MODE,stop-chrono::milliseconds(AHC031_TIME_MODE?45:6));
            }
            if constexpr(AHC031_TIME_MODE>0){
                if(best.c.value()>1&&regimes::Clock::now()<stop)
                    temporal31::sweep(s,best,3,AHC031_TIME_MODE,stop);
            }
            const auto now=regimes::Clock::now();
            if(best.c.value()>1&&now+chrono::milliseconds(55)<stop){
                regimes::run(s,best,AHC031_MODE,stop-chrono::milliseconds(28),stats);
                if(regimes::Clock::now()<stop)
                    temporal31::sweep(s,best,1,1,stop);
            }
        }else regimes::run(s,best,AHC031_MODE,stop,stats);
    }
    if constexpr(AHC031_COL>0) columns31::sweep(s,best,AHC031_COL,min(workend+chrono::milliseconds(80),end-chrono::milliseconds(16)));
    auto output=regimes::boxes(s,best.p);
    Score actual=best.c.value();
    if constexpr(AHC031_SPINE)spine31::search(s,output,actual,workend);
    if constexpr(AHC031_TEMPLATE>0)templates31::search(s,best.p,output,actual,AHC031_TEMPLATE,end);
    Score rgain=0;
    if constexpr(AHC031_RELABEL){
        auto t=temporal31::labels(s,std::move(output));output=std::move(t.first);rgain=t.second;
    }
#ifdef AHC031_STATS
    cerr<<"REGIMES "<<root.value()<<' '<<root.area<<' '<<root.h<<' '<<root.v
        <<' '<<best.c.value()<<' '<<best.c.area<<' '<<best.c.h<<' '<<best.c.v
        <<' '<<best.source<<' '<<best.p.blocks<<' '<<best.p.forced<<' '<<stats.fixed_trials<<' '<<stats.block_trials
        <<' '<<stats.pruned<<' '<<stats.aligned<<' '<<stats.updates<<' '<<stats.tries<<' '<<stats.seen<<' '
        <<stats.phase_cut<<' '<<stats.cached<<'\n';
#endif
#ifdef AHC031_TEMP_STATS
    auto c=columns31::stats;cerr<<"COLUMN "<<c.tried<<' '<<c.edits<<' '<<c.states<<' '<<c.gain<<' '<<c.us<<'\n';
    auto a=templates31::stats;cerr<<"TEMPLATE "<<a.gain0<<' '<<a.gain1<<' '<<a.gain2<<' '<<a.count<<' '<<a.epochs<<' '<<a.new_days<<' '<<a.us<<'\n';
    auto t=temporal31::st;
    cerr<<"TEMP "<<t.singles<<' '<<t.pairs<<' '<<t.updates<<' '<<t.states<<' '<<t.gain<<' '<<rgain<<'\n';
    auto u=vertical31::stats;cerr<<"VERT "<<u.paths<<' '<<u.updates<<' '<<u.gain<<' '<<u.states<<'\n';
    auto b=spine31::stats;cerr<<"SPINE "<<b.tries<<' '<<b.kept<<' '<<b.besth<<' '<<b.bestk<<' '<<actual-rgain<<'\n';
#endif
    for(const auto& day:output)for(auto [a,b,c,d]:day)
        cout<<a<<' '<<b<<' '<<c<<' '<<d<<'\n';
}
#endif
