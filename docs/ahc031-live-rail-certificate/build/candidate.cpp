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
#define AHC031_TOTAL_MS 2380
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
#ifndef AHC031_RAILS
#define AHC031_RAILS 15
#endif
#ifndef AHC031_RAIL_MS
#define AHC031_RAIL_MS 215
#endif
#ifndef AHC031_RAIL_GATE
#define AHC031_RAIL_GATE 1
#endif
namespace rails31{
using Clock=regimes::Clock;
constexpr int INF=1'000'000'000;
using V=vector<int>;
struct Rng{
    uint32_t s=135819531U;
    unsigned next(unsigned n){s^=s<<13;s^=s>>17;s^=s<<5;return s%n;}
};
struct Sheet{vector<V> ids, cuts;};
struct Stat{int layouts=0,rejects=0,kept=0,proposals=0,edit=0,dp=0,DPshort=0;Score gain=0;};
Stat stats;
int spare(const Solver&s){
    int a=INT_MAX;
    for(auto&v:s.area)a=min(a,s.H()*s.w-accumulate(v.begin(),v.end(),0));
    return a;
}
int reserve(const Solver& s){
    if constexpr(AHC031_RAILS==0)return 0;
    if(!AHC031_RAIL_GATE)return min(AHC031_RAIL_MS,AHC031_TOTAL_MS/2);
    int sl=spare(s),pad=s.n*max(1,s.H()/32);
    if(sl<=pad)return 0;
    if(sl<=max(8*pad,s.w*20))return min(AHC031_RAIL_MS/4,AHC031_TOTAL_MS/8);
    return min(AHC031_RAIL_MS,AHC031_TOTAL_MS/2);
}
V rewards(int H,int w,const V& a,const V& b){
    V v(H+1);
    for (auto p:{&a,&b})for(int x:*p)v[x]+=2*w;
    return v;
}
int wall_cost(int w,const V& lhs,const V& rhs){
    return w*(int(lhs.size()+rhs.size())-2*regimes::equal_count(lhs.data(),lhs.data()+lhs.size(),rhs.data(),rhs.data()+rhs.size()));
}
int penalty(const V& a,const V&cuts,int w,int H){
    assert(!a.empty()&&a.size()==cuts.size()+1);
    int val=0,p=0;
    for(int i=0;i<int(a.size());++i){
        int y=i<int(cuts.size())?cuts[i]:H;
        val+=100*max(0,a[i]-w*(y-p));p=y;
    }
    return val;
}
int unary(const V&a,const V&c,int w,int H,const V &reward,int degree){
    int v=penalty(a,c,w,H)+degree*w*c.size();
    for(int y:c)v-=reward[y];
    return v;
}
// O(k H). At each y the zero-loss predecessor prefix and the positive-loss
// affine window are disjoint and can be maintained independently.
pair<int,V> exact(const V& a,int w,int H,const V& reward,int degree,bool slow=false){
    const int k=a.size();
    if(k==1)return {100*max(0,a[0]-w*H),{}};
    V pred((H+1)*k),left(H+1,INF),right(H+1,INF),dq(H+1);
    left[0]=0;
    const int slope=100*w;
    for(int i=0;i<k;++i){
        int ceil=(a[i]+w-1)/w;
        fill(right.begin(),right.end(),INF);
        int front=0,tail=0,pref=INF,par=-1;
        for(int y=1;y<=H-(k-1-i);++y){
            int best=INF,q=-1;
            if(slow){
                for(int x=0;x<y;++x)if(left[x]!=INF){
                    int c=left[x]+100*max(0,a[i]-w*(y-x));
                    if(c<best)best=c,q=x;
                }
            }else{
                int x=y-ceil;
                if(x>=0&&left[x]<pref)pref=left[x],par=x;
                while(front<tail&&dq[front]<=x)++front;
                int z=y-1;
                if(z>x&&left[z]!=INF){
                    int val=left[z]+slope*z;
                    while(front<tail&&left[dq[tail-1]]+slope*dq[tail-1]>val)--tail;
                    dq[tail++]=z;
                }
                best=pref;q=par;
                if(front<tail){
                    int x=dq[front],v=left[x]+100*a[i]+slope*(x-y);
                    if(v<best||(v==best&&x<q))best=v,q=x;
                }
            }
            if(q>=0){
                right[y]=best+(i+1<k?degree*w-reward[y]:0);
                pred[i*(H+1)+y]=q;
            }
        }
        left.swap(right);
    }
    assert(left[H]!=INF);
    V c(k-1);
    for(int i=k-1,y=H;i>=0;--i){int q=pred[i*(H+1)+y];if(i)c[i-1]=q;y=q;}
    return {left[H],std::move(c)};
}
struct A {int i,z,val;};
V anchored(const V& a,int w,int H,const V& reward,const V& anchors,int degree){
    const int k=a.size(),q=k-1;
    V gap(k),low(q);int v=0;
    for(int j=0;j<k;++j){gap[j]=(a[j]+w-1)/w;v+=gap[j];if(j<q)low[j]=v;}
    if(!q)return {};
    if(v>H)return exact(a,w,H,reward,degree).second;
    if(v==H)return low;
    if(anchors.empty())return low;
    const int slack=H-v;
    if((slack+1)*q<=10*int(anchors.size())*q){
        auto cuts=maximize_ordered_cut_reward(H,gap,reward);return cuts.cuts;
    }
    struct Node{int prev,id,e,score;};
    vector<Node> nodes{{-1,-1,0,0}};
    V xs;
    for(int i=0;i<q;++i)for(int y:anchors)if(y>=low[i]&&y<=low[i]+slack)xs.push_back(y-low[i]);
    if(xs.empty())return low;
    sort(xs.begin(),xs.end());xs.erase(unique(xs.begin(),xs.end()),xs.end());
    V f(xs.size()+1);int winner=0;
    for(int i=0;i<q;++i){
        int at=nodes.size();
        for(int y:anchors)if(y>=low[i]&&y<=low[i]+slack){
            int e=y-low[i],k=int(lower_bound(xs.begin(),xs.end(),e)-xs.begin())+1,q=0;
            for(int j=k;j>0;j-=j&-j)if(nodes[f[j]].score>nodes[q].score)q=f[j];
            nodes.push_back({q,i,e,nodes[q].score+reward[y]});
            if(nodes.back().score>nodes[winner].score)winner=nodes.size()-1;
        }
        for(int j=at;j<int(nodes.size());++j){
            int k=int(lower_bound(xs.begin(),xs.end(),nodes[j].e)-xs.begin())+1;
            for(;k<int(f.size());k+=k&-k)if(nodes[j].score>nodes[f[k]].score)f[k]=j;
        }
    }
    V c=low,ds(q,-1);
    for(int t=winner;t>0;t=nodes[t].prev)ds[nodes[t].id]=nodes[t].e;
    for(int j=0,e=0;j<q;++j){if(ds[j]>=0)e=ds[j];c[j]+=e;}
    return c;
}
V values(const V&a,const V&ids){
    V v;v.reserve(ids.size());for(int i:ids)v.push_back(a[i]);return v;
}
int height_sum(const V& a,const V& id,int w) {
    int z=0;for(int x:id)z+=(a[x]+w-1)/w;
    return z;
}
V cheap_cut(const V& a,int w,int H){
    V c,ids(a.size());iota(ids.begin(),ids.end(),0);int b[50];
    regimes::deficiency(a,0,a.size(),w,H,b);
    for(int i=0,p=0;i+1<int(a.size());++i){p+=b[i];c.push_back(p);}
    return c;
}
V ordered(V x,bool mirror,int style){
    sort(x.begin(),x.end());if(mirror)reverse(x.begin(),x.end());
    if(style==1&&x.size()>=3)rotate(x.begin(),x.begin()+x.size()/2,x.end());
    if(style==2&&x.size()>=3){
        V v;for(int j=0,k=int(x.size())-1;j<=k;){v.push_back(x[k--]);if(j<=k)v.push_back(x[j++]);}x.swap(v);
    }
    return x;
}
int floorloss(int H,const V&a,const V& ids,int w){
    int sum=0;for(int j:ids)sum+=a[j];
    return 100*max(0,sum-H*w);
}
int sum_layout(const Solver&s,const V&w,const vector<Sheet>& days){
    int t=1;
    for(int d=0;d<s.d;++d)for(int j=0;j<int(w.size());++j){
        t+=penalty(values(s.area[d],days[d].ids[j]),days[d].cuts[j],w[j],s.H());
        if(d)t+=wall_cost(w[j],days[d-1].cuts[j],days[d].cuts[j]);
    }
    return t;
}
struct Setting{V widths;int scheme=0,style=0,invert=0;};
int fill(const V&a,const V&w,int H,V&load,Sheet& sheet,int variant,Rng&rng,const V* quotas=nullptr) {
    const int n=a.size(),g=w.size();
    load.assign(g,0);sheet.ids.assign(g,{});sheet.cuts.assign(g,{});
    V sum(g), perm(n);iota(perm.begin(),perm.end(),0);
    reverse(perm.begin(),perm.end());
    if(variant>=5)for(int i=1;i<n;++i){int j=i+int(rng.next(min(4,n-i)));swap(perm[i],perm[j]);}
    // Fill every rail initially but do not predetermine its final number of requests.
    for(int t=0;t<n;++t){
        int j=perm[t],choose=-1,left=n-t;
        int empty=count_if(sheet.ids.begin(),sheet.ids.end(),[](auto &x){return x.empty();});
        int best=INF;
        for(int k=0;k<g;++k){
            if(left==empty&&!sheet.ids[k].empty())continue;
            if(quotas&&int(sheet.ids[k].size())>=(*quotas)[k])continue;
            const int next=load[k]+(a[j]+w[k]-1)/w[k];
            const int over=max(0,next-H)*w[k]-max(0,load[k]-H)*w[k];
            const int spare=H-next;
            const int tie=(variant%5==0?abs(spare)*w[k]/4:
                variant%5==1?abs(spare)*w[k]/8+next*64:
                variant%5==2?next*64+abs(spare)*w[k]/32:
                variant%5==3?next*700:
                (H-load[k])*w[k]/8+next*80);
            int s=min(INF-1,over*800+tie);
            if(s<best)best=s,choose=k;
        }
        assert(choose>=0);
        sheet.ids[choose].push_back(j);
        load[choose]+=(a[j]+w[choose]-1)/w[choose];
        sum[choose]+=a[j];
    }
    auto score=[&](){
        int out=0;
        for(int k=0;k<g;++k){
            const int miss=max(0,load[k]-H);
            // Exact once there is integer overflow; ignore empty (no empties).
            if(miss){
                V v=values(a,sheet.ids[k]);out+=regimes::deficiency(v,0,v.size(),w[k],H);
            }
        }
        return out;
    };
    int cost=score();
    // Search fast rounded-load proposals, verify moves against area shortfall.
    for(int iter=0;iter<12&&cost>0;++iter){
        using T=tuple<int,int,int,int,int>;
        vector<T> cand;
        for(int k=0;k<g;++k)if(load[k]>H)
          for(int l=0;l<g;++l)if(l!=k){
            const int old=max(0,load[k]-H)*w[k]+max(0,load[l]-H)*w[l];
            for(int i=0;i<int(sheet.ids[k].size());++i)
              for(int j=-1;j<int(sheet.ids[l].size());++j){
                if(j<0&&(sheet.ids[k].size()==1||quotas))continue;
                int u=a[sheet.ids[k][i]],v=j<0?0:a[sheet.ids[l][j]];
                int K=load[k]+(v+w[k]-1)/w[k]-(u+w[k]-1)/w[k];
                int L=load[l]+(u+w[l]-1)/w[l]-(v+w[l]-1)/w[l];
                int n=(max(0,K-H)*w[k]+max(0,L-H)*w[l])-old;
                if(n<0)cand.emplace_back(n,k,l,i,j);
              }
          }
        if(cand.empty())break;
        sort(cand.begin(),cand.end());
        bool ok=false;
        for(int z=0;z<min(3,int(cand.size()));++z){
            auto [delta,k,l,i,j]=cand[z];
            auto A=sheet.ids[k],B=sheet.ids[l];
            if(j<0){sheet.ids[l].push_back(sheet.ids[k][i]);sheet.ids[k].erase(sheet.ids[k].begin()+i);}
            else swap(sheet.ids[k][i],sheet.ids[l][j]);
            int K=load[k],L=load[l];
            load[k]=height_sum(a,sheet.ids[k],w[k]);load[l]=height_sum(a,sheet.ids[l],w[l]);
            int now=score();
            if(now<cost){cost=now;ok=true;break;}
            swap(A,sheet.ids[k]);swap(B,sheet.ids[l]);load[k]=K;load[l]=L;
        }
        if(!ok)break;
    }
    return cost;
}
V fit(const V&a,const V&id,int w,int H,const V &prev,const V&next,int degree,bool full){
    const V act=values(a,id);
    if(act.size()==1)return {};
    const V r=rewards(H,w,prev,next);
    if(full){++stats.dp;return exact(act,w,H,r,degree).second;}
    V rr;set_union(prev.begin(),prev.end(),next.begin(),next.end(),back_inserter(rr));
    if(height_sum(a,id,w)<=H){++stats.DPshort;return anchored(act,w,H,r,rr,degree);}
    return cheap_cut(act,w,H);
}
bool edit_day(const Solver&s,const V&w,vector<Sheet>& all,int d,int steps,int style,Rng& rng,Clock::time_point stop,bool flexible){
    const int H=s.H(),G=w.size(),D=s.d,deg=(d>0)+(d+1<D);const auto&a=s.area[d];
    auto & cur=all[d];V zero,base(G);
    const auto&pr=d?all[d-1]:all[d];const auto&ne=d+1<D?all[d+1]:all[d];
    auto prev=[&](int j)->const V&{return d?pr.cuts[j]:zero;};
    auto next=[&](int j)->const V&{return d+1<D?ne.cuts[j]:zero;};
    vector<V> r;
    for(int j=0;j<G;++j){
        r.push_back(rewards(H,w[j],prev(j),next(j)));
        const auto seq=values(a,cur.ids[j]);
        base[j]=unary(seq,cur.cuts[j],w[j],H,r[j],deg);
    }
    bool change=false;
    for(int j=0;j<G&&Clock::now()<stop;++j){
        auto q=fit(a,cur.ids[j],w[j],H,prev(j),next(j),deg,true);
        int v=unary(values(a,cur.ids[j]),q,w[j],H,r[j],deg);
        if(v<base[j]){change=true;base[j]=v;cur.cuts[j]=std::move(q);}
    }
    if(!flexible)return change;
    for(int t=0;t<steps&&Clock::now()<stop;++t){
        int i=rng.next(G),j=rng.next(G-1);if(j>=i)++j;
        // A one-request transfer changes the legal cut count in BOTH strips.
        auto X=cur.ids[i],Y=cur.ids[j];
        int x=rng.next(X.size()),y=rng.next(Y.size()),mode=rng.next(4);
        if(mode<=1&&X.size()>1){Y.push_back(X[x]);X.erase(X.begin()+x);}
        else if(mode==2&&Y.size()>1){X.push_back(Y[y]);Y.erase(Y.begin()+y);}
        else swap(X[x],Y[y]);
        auto eval=[&](int k,V id){
            auto u=fit(a,id,w[k],H,prev(k),next(k),deg,false);
            return pair(unary(values(a,id),u,w[k],H,r[k],deg),std::move(u));
        };
        const int boundI=floorloss(H,a,X,w[i])+(deg?-deg*w[i]*int(X.size()-1):0);
        const int boundJ=floorloss(H,a,Y,w[j])+(deg?-deg*w[j]*int(Y.size()-1):0);
        if(boundI+boundJ>=base[i]+base[j])continue;
        X=ordered(std::move(X),i%2,style);Y=ordered(std::move(Y),j%2,style);
        auto z=eval(i,X),q=eval(j,Y);
        ++stats.proposals;
        if(z.first+q.first<base[i]+base[j]){
            cur.ids[i]=std::move(X);cur.ids[j]=std::move(Y);
            base[i]=z.first;base[j]=q.first;cur.cuts[i]=std::move(z.second);cur.cuts[j]=std::move(q.second);
            change=true;++stats.edit;
        }
    }
    return change;
}
vector<vector<Box>> build(const Solver&s,const V&w,const vector<Sheet>& all,bool transpose) {
    vector<vector<Box>> out(s.d,vector<Box>(s.n));
    for(int d=0;d<s.d;++d)for(int j=0,x=0;j<int(w.size());x+=w[j++]){
        for(int k=0,y=0;k<int(all[d].ids[j].size());++k){
            int e=k<int(all[d].cuts[j].size())?all[d].cuts[j][k]:s.H();
            out[d][all[d].ids[j][k]]=transpose?Box{x,y,x+w[j],e}:Box{y,x,e,x+w[j]};y=e;
        }
    }
    return out;
}
V widths(int n,int W,int setting,Rng&rng,const V&origin){
    int G=min(n,2+setting%6);
    V w(G,W/G);w.back()+=W%G;
    if(setting==0&&!origin.empty()&&origin.size()>=2)return origin;
    if(setting>0&&setting%9==0&&!origin.empty()&&origin.size()>=2)w=origin;
    G=w.size();
    if(setting>=4)for(int j=0;j<2*G;++j){
        int a=rng.next(G),b=rng.next(G-1);if(b>=a)++b;
        int v=min(w[a]-W/(4*G),1+int(rng.next(W/(G*2)+1)));
        if(v>0)w[a]-=v,w[b]+=v;
    }
    return w;
}
void search(const Solver& s,const Layout& l,const regimes::Plan&p,vector<vector<Box>>& output,Score& incumbent,Clock::time_point end){
    if(s.n<2)return;
    Rng rng;
    const Score before=incumbent;
    static const int need_ms=9;
    for(int trial=0;Clock::now()+chrono::milliseconds(need_ms)<end&&incumbent>1;++trial){
        const V w=widths(s.n,s.w,trial,rng,l.width);
        const int G=w.size(),H=s.H();
        auto cut=end-chrono::milliseconds(2);
        auto slot=min(cut,Clock::now()+chrono::milliseconds(trial%3==0?25:15));
        vector<Sheet> all(s.d);bool abandon=false;Score insuff=0;
        V load,quotas;
        for(int d=0;d<s.d;++d){
            if(Clock::now()>=slot){abandon=true;break;}
            const auto&a=s.area[d];
            int best=INT_MAX;
            for(int m=0;m<(trial%3==0?4:2);++m){
                Sheet tmp;int c=fill(a,w,H,load,tmp,(trial+m+trial/2)%8,rng,(AHC031_RAILS==14&&d)?&quotas:nullptr);
                if(c<best){best=c;all[d]=std::move(tmp);}
                if(!best)break;
            }
            if constexpr(AHC031_RAILS==14)if(!d)for(const auto&id:all[d].ids)quotas.push_back(id.size());
            insuff+=100LL*best;
            if(insuff+1>=incumbent){++stats.rejects;abandon=true;break;}
            for(int j=0;j<G;++j){
                all[d].ids[j]=ordered(std::move(all[d].ids[j]),j%2,(trial/4)%3);
                V empty;
                all[d].cuts[j]=fit(a,all[d].ids[j],w[j],H,d?all[d-1].cuts[j]:empty,empty,d>0,false);
            }
        }
        if(abandon)continue;
        ++stats.layouts;
        auto test=[&](){
            const auto v=sum_layout(s,w,all);
            if(v<incumbent){++stats.kept;incumbent=v;output=build(s,w,all,trial%2);}
        };
        test();
        for(int pass=0;pass<3&&Clock::now()<slot;++pass){
            for(int i=0;i<s.d&&Clock::now()<slot;++i){
                int d=pass%2?i:s.d-1-i;
                edit_day(s,w,all,d,trial%3==0?24:11,(trial/4)%3,rng,slot,(AHC031_RAILS==2||AHC031_RAILS==5));
            }
            test();
        }
    }
    stats.gain+=before-incumbent;
#ifdef AHC031_RAIL_STATS
    cerr<<"RAIL "<<stats.layouts<<' '<<stats.rejects<<' '<<stats.kept<<' '<<stats.proposals<<' '<<stats.edit<<' '<<stats.dp<<' '<<stats.DPshort<<' '<<stats.gain<<' '<<incumbent<<'\n';
#endif
}
}

#ifndef AHC031_PATCH
#define AHC031_PATCH 1
#endif
namespace railspatch31{
using Clock=regimes::Clock;
using V=vector<int>;
using templates31::Walls;
struct Rail{
    int x,r,y,h;
    V ids,cuts,reward,anchors;
    int initial;
    int w()const{return r-x;}
};
struct Stat{int trials=0,kept=0,full=0,changed_days=0,counts=0,relabels=0;Score gain=0,resort_gain=0;};
Stat stats;
int score_day(const Solver&s,int d,const vector<Box>& b){
    int c=0;for(int i=0;i<s.n;++i)c+=100*max(0,s.area[d][i]-templates31::capacity(b[i]));
    return c;
}
Score relabel(const Solver&s,int d,vector<Box>&b){
    int old=score_day(s,d,b);
    stable_sort(b.begin(),b.end(),[](Box a,Box b){return templates31::capacity(a)<templates31::capacity(b);});
    int now=score_day(s,d,b);assert(now<=old);return old-now;
}
vector<Rail> scan(const Solver&s,int d,const vector<Box>&b,const Walls*previous,const Walls*next){
    V ids(s.n);iota(ids.begin(),ids.end(),0);
    sort(ids.begin(),ids.end(),[&](int i,int j){Box q=b[i],z=b[j];return tie(q.b,q.d,q.a,q.c)<tie(z.b,z.d,z.a,z.c);});
    vector<Rail> rails;
    for(int i=0;i<s.n;){
        const int l=i;auto x=b[ids[i++]];
        int tail=x.c,r=x.d;
        while(i<s.n&&b[ids[i]].b==x.b&&b[ids[i]].d==r&&b[ids[i]].a==tail)tail=b[ids[i++]].c;
        Rail rail{x.b,r,x.a,tail-x.a,V(ids.begin()+l,ids.begin()+i),{},V(tail-x.a+1),{},0};
        for(int j=l;j+1<i;++j)rail.cuts.push_back(b[ids[j]].c-x.a);
        for(auto ws:{previous,next})if(ws)for(auto [y,u,v]:(*ws)[0])if(y>x.a&&y<tail)
            rail.reward[y-x.a]+=2*max(0,min(r,v)-max(x.b,u));
        for(int j=1;j<rail.h;++j)if(rail.reward[j])rail.anchors.push_back(j);
        rail.initial=rails31::unary(rails31::values(s.area[d],rail.ids),rail.cuts,rail.w(),rail.h,rail.reward,(previous!=nullptr)+(next!=nullptr));
        rails.push_back(std::move(rail));
    }
    return rails;
}
bool feasible(const Rail& r,const V& labels){return !labels.empty()&&int(labels.size())<=r.h;}
pair<int,V> place(const V& a,const V& ids,const Rail& r,int degree,bool exact){
    V v=rails31::values(a,ids);
    if(exact||rails31::height_sum(a,ids,r.w())>r.h){
        ++stats.full;
        return rails31::exact(v,r.w(),r.h,r.reward,degree);
    }
    auto cuts=rails31::anchored(v,r.w(),r.h,r.reward,r.anchors,degree);
    int c=rails31::unary(v,cuts,r.w(),r.h,r.reward,degree);
    return {c,std::move(cuts)};
}
void put(vector<Box>& b,const Rail& r,const V& ids,const V& cuts){
    for(int j=0,y=0;j<int(ids.size());++j){
        int e=j<int(cuts.size())?cuts[j]:r.h;
        b[ids[j]]={r.y+y,r.x,r.y+e,r.r};y=e;
    }
}
int lower(const V& a,const V& ids,const Rail& r,int degree){
    // This lower bound remains valid for partial-width overlaps: max reward
    // for one cut is 2 * width * degree.
    return rails31::floorloss(r.h,a,ids,r.w())-degree*r.w()*int(ids.size()-1);
}
bool patch_day(const Solver& s,int d,vector<vector<Box>>&b,vector<Walls>& walls,int tries,Clock::time_point end,rails31::Rng& rng,bool flexible=true){
    auto ptr=[&](int t)->const Walls*{return 0<=t&&t<s.d?&walls[t]:nullptr;};
    const auto *previous=ptr(d-1),*next=ptr(d+1);const int degree=(previous!=nullptr)+(next!=nullptr);
    const auto&a=s.area[d];
    auto R=scan(s,d,b[d],previous,next);
    int rn=R.size();bool took=false;
    struct Move{int i,j,delta;V x,y,c,k;};
    for(int pass=0;pass<2&&Clock::now()<end;++pass){
        Move best{-1,-1,0,{},{},{},{}};
        auto trial=[&](int i,int j,V x,V y,bool force_full){
            Rail &A=R[i],&B=R[j>=0?j:i];
            if(!feasible(A,x)||(j>=0&&!feasible(B,y)))return;
            int lower0=lower(a,x,A,degree),lower1=j>=0?lower(a,y,B,degree):0;
            int before=A.initial+(j>=0?B.initial:0);
            if(lower0+lower1>=before+best.delta)return;
            auto c=place(a,x,A,degree,force_full);
            if(c.first+lower1>=before+best.delta)return;
            pair<int,V> v;
            if(j>=0)v=place(a,y,B,degree,force_full);
            const int delta=c.first+v.first-before;
            if(delta<best.delta)best=Move{i,j,delta,std::move(x),std::move(y),std::move(c.second),std::move(v.second)};
            ++stats.trials;
        };
        for(int i=0;i<rn&&Clock::now()<end;++i)if(R[i].ids.size()>1){
            trial(i,-1,R[i].ids,{},true);
            if(pass==0){auto rev=R[i].ids;reverse(rev.begin(),rev.end());trial(i,-1,std::move(rev),{},false);}
        }
        if(flexible&&rn>1)for(int t=0;t<tries&&Clock::now()<end;++t){
            int i=rng.next(rn),j=rng.next(rn-1);if(j>=i)++j;
            V x=R[i].ids,y=R[j].ids;
            int u=rng.next(x.size()),v=rng.next(y.size());
            int mode=rng.next(5);
            if(mode<2&&x.size()>1){
                y.insert(y.begin()+v+(mode==0),x[u]);x.erase(x.begin()+u);
            }else if(mode==2&&y.size()>1){
                x.insert(x.begin()+u+1,y[v]);y.erase(y.begin()+v);
            }else swap(x[u],y[v]);
            if(t%6==0){stable_sort(x.begin(),x.end());stable_sort(y.begin(),y.end());}
            trial(i,j,std::move(x),std::move(y),t%6==2);
        }
        if(best.i<0)break;
        // Verify every selected change including cut union at fixed neighbor boundaries.
        const int i=best.i,j=best.j;
        auto w0=walls[d];
        int before=score_day(s,d,b[d]);
        auto transition=[&](const Walls&e){int q=0;for(auto t:{previous,next})if(t)q+=templates31::length(*t)+templates31::length(e)-2*templates31::overlap(*t,e);return q;};
        before+=transition(w0);
        put(b[d],R[i],best.x,best.c);
        if(j>=0){
            if(best.x.size()!=R[i].ids.size())++stats.counts;
            put(b[d],R[j],best.y,best.k);
        }
        const int nowarea=score_day(s,d,b[d]);
        auto w1=templates31::walls(b[d],s.H(),s.w);
        int delta=nowarea+transition(w1)-before;
        assert(delta==best.delta&&delta<0);
        walls[d]=std::move(w1);
        stats.gain-=delta;++stats.kept;took=true;
        auto bonus=relabel(s,d,b[d]);stats.gain+=bonus;stats.resort_gain+=bonus;stats.relabels+=bonus>0;
        R=scan(s,d,b[d],previous,next);rn=R.size();
    }
    stats.changed_days+=took;return took;
}
void transpose(vector<vector<Box>>& b){for(auto& q:b)for(auto&x:q){swap(x.a,x.b);swap(x.c,x.d);}}
void search(const Solver&s,vector<vector<Box>>&b,Score&value,Clock::time_point end,bool flex=true){
    stats=Stat{};
    for(int t=0;t<s.d;++t){auto g=relabel(s,t,b[t]);stats.resort_gain+=g;stats.gain+=g;stats.relabels+=g>0;}
    rails31::Rng rng;
    for(int pass=0;pass<8&&Clock::now()+chrono::milliseconds(4)<end;++pass){
        if(pass&1)transpose(b);
        vector<Walls> w;for(const auto &q:b)w.push_back(templates31::walls(q,s.H(),s.w));
        int good=0;
        for(int j=0;j<s.d&&Clock::now()+chrono::milliseconds(2)<end;++j){
            int d=(pass&2)?j:s.d-1-j;
            good+=patch_day(s,d,b,w,pass<2?42:26,end-chrono::milliseconds(1),rng,flex);
        }
        if(pass&1)transpose(b);
        if(pass>=1&&good==0)break;
    }
    value-=stats.gain;
#ifdef AHC031_RAIL_STATS
    cerr<<"PATCH "<<stats.trials<<' '<<stats.kept<<' '<<stats.counts<<' '<<stats.changed_days<<' '<<stats.full<<' '<<stats.gain<<' '<<stats.resort_gain<<' '<<value<<'\n';
#endif
}
}

namespace railpath31{
using Clock=regimes::Clock;
using railspatch31::Rail;
using V=vector<int>;
using templates31::Walls;
using Key=array<int,4>;
Key key(const Rail&a){return {a.x,a.r,a.y,a.h};}
struct Variant{array<V,2> id,cut;int area,external;};
struct Stats{int layouts=0,windows=0,kept=0,counts=0,days=0,reused=0,states=0;Score gain=0;};
Stats stats;
int dist(const Variant&a,const Variant&b,const array<const Rail*,2>& r){
    int v=0;for(int j=0;j<2;++j)v+=rails31::wall_cost(r[j]->w(),a.cut[j],b.cut[j]);return v;
}
int outside(const Rail&r, const V&c, const Walls* edge){
    if(!edge)return 0;
    int z=int(c.size())*r.w();
    for(int y:c){
        y+=r.y;
        auto a=lower_bound((*edge)[0].begin(),(*edge)[0].end(),templates31::Edge{y,-1,-1});
        for(;a!=(*edge)[0].end()&&a->c==y;++a)z-=2*max(0,min(r.r,a->r)-max(r.x,a->l));
    }
    return z;
}
int score(const Solver&s,const vector<vector<Box>>& b){
    int z=1;Walls p;
    for(int t=0;t<s.d;++t){
        const auto w=templates31::walls(b[t],s.H(),s.w);
        if(t)z+=templates31::length(w)+templates31::length(p)-2*templates31::overlap(w,p);
        z+=railspatch31::score_day(s,t,b[t]);p=w;
    }
    return z;
}
bool offer(const Solver&s,vector<vector<Box>>&b,const vector<Walls>&walls,
           const vector<map<Key,Rail>>& traces,int l,int h,Key one,Key two,rails31::Rng&rng,
           Clock::time_point stop,bool allow_reuse,bool allow_transfer){
    const int D=h-l;
    assert(D>=2);
    const array<const Rail*,2> initial={&traces[l].at(one),&traces[l].at(two)};
    vector<vector<Variant>> v(D);
    const auto *before=l?&walls[l-1]:nullptr,*after=h<s.d?&walls[h]:nullptr;
    for(int i=0;i<D;++i){
        if(Clock::now()>=stop)return false;
        const int d=l+i;
        const array<const Rail*,2> rails={&traces[d].at(one),&traces[d].at(two)};
        const V& demand=s.area[d];int degree=(d>0)+(d+1<s.d);
        auto add=[&](array<V,2> labels,array<V,2> cuts,bool optimal_label){
            assert(!labels[0].empty()&&!labels[1].empty());
            if(optimal_label){
                V id=labels[0];id.insert(id.end(),labels[1].begin(),labels[1].end());sort(id.begin(),id.end());
                vector<tuple<int,int,int>> loc;
                for(int j=0;j<2;++j){
                    labels[j].resize(cuts[j].size()+1);
                    for(int k=0,y=0;k<int(labels[j].size());++k){
                        int e=k<int(cuts[j].size())?cuts[j][k]:rails[j]->h;
                        loc.emplace_back((e-y)*rails[j]->w(),j,k);y=e;
                    }
                }
                assert(loc.size()==id.size());
                sort(loc.begin(),loc.end());
                for(int p=0;p<int(id.size());++p){auto [_,j,k]=loc[p];labels[j][k]=id[p];}
            }
            if(!railspatch31::feasible(*rails[0],labels[0])||!railspatch31::feasible(*rails[1],labels[1]))return;
            int area=rails31::penalty(rails31::values(demand,labels[0]),cuts[0],rails[0]->w(),rails[0]->h)
                    +rails31::penalty(rails31::values(demand,labels[1]),cuts[1],rails[1]->w(),rails[1]->h);
            int a=0;
            for(int j=0;j<2;++j){
                if(i==0)a+=outside(*rails[j],cuts[j],before);
                if(i==D-1)a+=outside(*rails[j],cuts[j],after);
            }
            for(int j=0;j<int(v[i].size());++j)if(v[i][j].cut==cuts){
                if(v[i][j].area<=area)return;
                if(j!=0){v[i][j]={std::move(labels),std::move(cuts),area,a};return;}
                for(int k=1;k<int(v[i].size());++k)if(v[i][k].cut==cuts){v[i][k]={std::move(labels),std::move(cuts),area,a};return;}
                // Entry zero retains original label IDs so the current
                // complete path has its own exact reference cost.
                break;
            }
            v[i].push_back({std::move(labels),std::move(cuts),area,a});
        };
        array<V,2> old={rails[0]->ids,rails[1]->ids},c0={rails[0]->cuts,rails[1]->cuts};
        add(old,c0,false);
        if(allow_reuse){
            add(old,c0,true);
            for(int j=l;j<h;++j)if(j!=d){
                const auto&a=traces[j].at(one);const auto&b=traces[j].at(two);
                if(a.ids.size()+b.ids.size()!=old[0].size()+old[1].size())continue;
                add(old,{a.cuts,b.cuts},true);
            }
        }
        if(allow_transfer)for(int t=0;t<18&&Clock::now()<stop;++t){
            auto a=old;int p=rng.next(2),q=1-p;
            int x=rng.next(a[p].size()),y=rng.next(a[q].size());
            if(t%4!=0&&a[p].size()>=2){
                a[q].insert(a[q].begin()+y+int(rng.next(2)),a[p][x]);
                a[p].erase(a[p].begin()+x);
            }else swap(a[p][x],a[q][y]);
            if(t%5==1){sort(a[0].begin(),a[0].end());sort(a[1].begin(),a[1].end());}
            if(!railspatch31::feasible(*rails[0],a[0])||!railspatch31::feasible(*rails[1],a[1]))continue;
            if(v[i].size()>=12)break;
            int low=rails31::floorloss(rails[0]->h,demand,a[0],rails[0]->w())
                +rails31::floorloss(rails[1]->h,demand,a[1],rails[1]->w());
            auto maxdiff=[&](){int val=0;for(int j=0;j<2;++j)val+=degree*rails[j]->w()*int(a[j].size()+old[j].size()-2);return val;};
            if(low>v[i][0].area+maxdiff())continue;
            array<V,2> cuts;
            for(int j=0;j<2;++j)cuts[j]=railspatch31::place(demand,a[j],*rails[j],degree,false).second;
            add(std::move(a),std::move(cuts),true);
        }
    }
    int old=0;
    V prev;
    vector<V> parent(D);
    for(int i=0;i<D;++i){
        int M=v[i].size();stats.states+=M;
        V q(M);parent[i].resize(M);
        old+=v[i][0].area+v[i][0].external;
        if(i)old+=dist(v[i][0],v[i-1][0],initial);
        for(int j=0;j<M;++j){
            int cost=0,k=0;
            if(i){
                cost=INT_MAX;
                for(int t=0;t<int(prev.size());++t){
                    int a=prev[t]+dist(v[i-1][t],v[i][j],initial);
                    if(a<cost)cost=a,k=t;
                }
            }
            q[j]=cost+v[i][j].area+v[i][j].external;
            parent[i][j]=k;
        }
        prev.swap(q);
    }
    ++stats.windows;
    int j=min_element(prev.begin(),prev.end())-prev.begin(),gain=old-prev[j];
    if(!gain)return false;
    assert(gain>0);
    const int whole=score(s,b);
    for(int i=D-1;i>=0;--i){
        const auto&a=v[i][j];
        if(j){
            ++stats.days;
            stats.counts+=a.cut[0].size()!=v[i][0].cut[0].size();
            if(i&&a.cut==v[i-1][parent[i][j]].cut)++stats.reused;
            for(int k=0;k<2;++k)railspatch31::put(b[l+i],*initial[k],a.id[k],a.cut[k]);
        }
        j=parent[i][j];
    }
    assert(whole-score(s,b)==gain);
    for(int i=l;i<h;++i)gain+=railspatch31::relabel(s,i,b[i]);
    stats.gain+=gain;++stats.kept;return true;
}
void search(const Solver&s,vector<vector<Box>>& b,Score& incumbent,Clock::time_point stop,bool reuse,bool transfer){
    rails31::Rng rng;
    for(int axis=0;axis<2&&Clock::now()+chrono::milliseconds(6)<stop;++axis){
        if(axis)railspatch31::transpose(b);
        vector<Walls> walls;
        vector<map<Key,Rail>> lanes(s.d);
        auto all=[&](){
           walls.clear();for(const auto &q:b)walls.push_back(templates31::walls(q,s.H(),s.w));
           for(int i=0;i<s.d;++i){
               lanes[i].clear();
               auto r=railspatch31::scan(s,i,b[i],i?&walls[i-1]:nullptr,i+1<s.d?&walls[i+1]:nullptr);
               for(auto &q:r)lanes[i].emplace(key(q),std::move(q));
           }
        };
        all();
        for(int t=0;t<max(12,min(60,s.d*3))&&Clock::now()+chrono::milliseconds(3)<stop;++t){
            int d=(t*7+axis*3)%max(1,s.d-1);
            vector<Key> m;
            for(auto&[k,r]:lanes[d])if(lanes[d+1].contains(k))m.push_back(k);
            if(m.size()<2)continue;
            int i=rng.next(m.size()),j=rng.next(m.size()-1);if(j>=i)++j;
            const Key a=m[i],q=m[j];
            auto test=[&](int c){return lanes[c].contains(a)&&lanes[c].contains(q);};
            int lo=d,hi=d+2;
            int count=2+t%7;
            while(lo>0&&hi-lo<count&&test(lo-1))--lo;
            while(hi<s.d&&hi-lo<count&&test(hi))++hi;
            if(offer(s,b,walls,lanes,lo,hi,a,q,rng,stop-chrono::milliseconds(2),reuse,transfer))all();
        }
        if(axis)railspatch31::transpose(b);
    }
    incumbent-=stats.gain;
#ifdef AHC031_RAIL_STATS
    cerr<<"PATH "<<stats.windows<<' '<<stats.kept<<' '<<stats.counts<<' '<<stats.days<<' '<<stats.reused<<' '<<stats.states<<' '<<stats.gain<<' '<<incumbent<<'\n';
#endif
}
}

#include <algorithm>
#include <cassert>
#include <functional>
#include <numeric>
#include <utility>
#include <vector>

// Internal cut rewards have already been clipped to the fixed strip, and
// combine only the actual fixed adjacent days. Cost comparisons are strict.
namespace fixed_rail_envelope {
class CreditLimit {
    std::vector<long long> pref_;
public:
    explicit CreditLimit(const std::vector<int>& reward) {
        assert(reward.size() >= 2);
        std::vector<int> val(reward.begin()+1,reward.end()-1);
        for(int x:val)assert(x>=0);
        std::sort(val.begin(),val.end(),std::greater<>());
        pref_.assign(val.size()+1,0);
        for(std::size_t i=0;i<val.size();++i)pref_[i+1]=pref_[i]+val[i];
    }
    long long maximum(int distinct_cuts) const {
        assert(distinct_cuts>=0 && distinct_cuts<int(pref_.size()));
        return pref_[distinct_cuts];
    }
};

struct Range {
    long long lower,upper;
    bool excludes_strict_win(long long incumbent) const {return lower>=incumbent;}
    bool certifies_strict_win(long long incumbent) const {return upper<incumbent;}
};

// Coordinates between the two rails and outer walls are invariant. Neighbor
// wall length cancels. penalty is the exact achievable minimum area penalty.
inline Range cost(long long penalty,int degree,
                  int w0,int k0,const CreditLimit& c0,
                  int w1,int k1,const CreditLimit& c1) {
    assert(penalty>=0 && degree>=0 && degree<=2 && w0>0 && w1>0);
    const auto upper=penalty+1LL*degree*(1LL*w0*k0+1LL*w1*k1);
    return {upper-c0.maximum(k0)-c1.maximum(k1),upper};
}

// Cheap witness for the positive-height area lower bound, before wall reward
// selection. Repeated reductions past the first eligible unit all cost width.
inline std::vector<int> minimum_shortfall_lengths(const std::vector<int>& area,int width,int height) {
    assert(width>0 && !area.empty() && int(area.size())<=height);
    std::vector<int> len;
    std::vector<std::pair<int,int>> first;
    int sum=0;
    for(int a:area){
        assert(a>0);
        const int v=(a-1)/width+1,i=int(len.size());
        if(v>1)first.emplace_back(a-(v-1)*width,i);
        sum+=v;
        len.push_back(v);
    }
    if(sum<=height){len.back()+=height-sum;return len;}
    std::sort(first.begin(),first.end());
    int left=sum-height;
    for(auto [r,i]:first)if(left){
        --len[i];--left;
    }
    for(int& n:len)if(left){
        const int x=std::min(left,n-1);
        n-=x;left-=x;
    }
    assert(!left);
    return len;
}
}

// Minimum positive-height shortage in one fixed-width rail, for many subsets
// of room labels. The returned quantity is area, before the contest's ×100.
#include <algorithm>
#include <bit>
#include <cassert>
#include <limits>
#include <vector>
namespace rail_subset {
class Strip {
    int width_,size_;
    std::vector<int> sum_;
    std::vector<std::pair<int,int>> first_;
public:
    Strip(const std::vector<int>& a,int w):width_(w),size_(a.size()){
        assert(w>0&&0<size_&&size_<=16);
        sum_.resize(1u<<size_);
        std::vector<int> ceil(size_);
        for(int i=0;i<size_;++i){
            assert(a[i]>0);
            ceil[i]=(a[i]+w-1)/w;
            const int r=a[i]-(ceil[i]-1)*w;
            if(ceil[i]>1)first_.emplace_back(r,i);
        }
        for(unsigned mask=1;mask<sum_.size();++mask){
            const int i=std::countr_zero(mask);
            sum_[mask]=sum_[mask&(mask-1)]+ceil[i];
        }
        std::sort(first_.begin(),first_.end());
    }
    int occupied(unsigned mask)const{return sum_[mask];}
    int loss(unsigned mask,int H)const{
        assert(mask<sum_.size()&&H>0);
        if(std::popcount(mask)>H)return std::numeric_limits<int>::max()/8;
        int remove=std::max(0,sum_[mask]-H),lost=0;
        if(remove==0)return 0;
        for(auto [w,i]:first_)if(remove&&(mask>>i&1)){
            --remove;lost+=w;
        }
        return lost+remove*width_;
    }
};
}

namespace live_rail_cert {
namespace fe=fixed_rail_envelope;
using Clock=regimes::Clock;
using Rail=railspatch31::Rail;
using Sol=vector<vector<Box>>;
using R=templates31::Walls;
using V=vector<int>;
struct View{Sol boxes;vector<R> walls;};
struct Job{int dir,day;Rail a,b;int debt;};
struct Replace{long long gain=0;vector<pair<int,Box>> output;};
struct Stat{
    long long masks=0, cert=0, pairs=0, full_jobs=0, changed=0, gain=0, us=0, before=0;
    uint64_t fingerprint=0;
};
Stat book;
int patch_debt(const Solver& s,int d,const View&v,const Rail&a,const Rail&b){
    int z=0;
    for(const auto* r:{&a,&b})for(int id:r->ids)
        z+=100*max(0,s.area[d][id]-templates31::capacity(v.boxes[d][id]));
    return z;
}
Replace offer(const Solver& s,const View&v,const Job&j,Clock::time_point limit){
    const auto&a=j.a;const auto&b=j.b;
    const int d=j.day,H=a.h,degree=(d>0)+(d+1<s.d),L=a.w(),R=b.w();
    V ids=a.ids;ids.insert(ids.end(),b.ids.begin(),b.ids.end());
    sort(ids.begin(),ids.end(),[&](int x,int y){
        const auto l=v.boxes[d][x],r=v.boxes[d][y];
        return pair{l.a+l.c,x}<pair{r.a+r.c,y};
    });
    const auto val=rails31::values(s.area[d],ids);
    V aw[2];
    long long before=j.debt;
    int side=0;
    for(auto r:{&a,&b}){
        auto &w=aw[side++];
        w.assign(H+1,0);
        before+=1LL*degree*r->w()*int(r->cuts.size());
        for(int h:{d-1,d+1})if(0<=h&&h<s.d)for(auto e:v.walls[h][0])
            if(r->y<e.c&&e.c<r->y+H)
                w[e.c-r->y]+=2*max(0,min(r->r,e.r)-max(r->x,e.l));
        for(int y:r->cuts)before-=w[y];
    }
    // For constructing a zero-overlap certificate the lower envelope is
    // not needed. Keep all exact mask counts and only compute the upper.
    rail_subset::Strip two[]={rail_subset::Strip(val,L),rail_subset::Strip(val,R)};
    const unsigned all=(1u<<ids.size())-1;
    pair<long long,unsigned> best{before,0};
    bool exhausted=true;
    for(unsigned mask=1;mask<all;++mask){
        if((mask&63u)==1u&&Clock::now()>=limit){exhausted=false;break;}
        int k0=popcount(mask),k1=popcount(all^mask);
        if(k0>H||k1>H)continue;
        ++book.masks;
        int q=100*(two[0].loss(mask,H)+two[1].loss(all^mask,H));
        if(q>=j.debt)continue;
        long long upper=q+1LL*degree*(L*(k0-1)+R*(k1-1));
        if(upper>=before)continue;
        ++book.cert;best=min(best,pair{upper,mask});
    }
    book.full_jobs+=exhausted;
    Replace ans;
    if(!best.second)return ans;
    long long cost=0;
    int area=0;
    for(int p=0;p<2;++p){
        const auto&rail=p?b:a;
        V ix;
        for(int i=0;i<int(ids.size());++i)if(p==!(best.second>>i&1u))ix.push_back(ids[i]);
        auto demand=rails31::values(s.area[d],ix);
        auto len=fe::minimum_shortfall_lengths(demand,rail.w(),H);
        int y=0;
        for(int i=0;i<int(ix.size());++i){
            area+=100*max(0,demand[i]-rail.w()*len[i]);
            Box q{rail.y+y,rail.x,rail.y+y+len[i],rail.r};
            y+=len[i];
            if(y<H)cost+=degree*rail.w()-aw[p][y];
            if(j.dir){swap(q.a,q.b);swap(q.c,q.d);}
            ans.output.emplace_back(ix[i],q);
        }
        assert(y==H);
    }
    cost+=area;
    assert(cost<=best.first&&best.first<before&&area<j.debt);
    ans.gain=before-cost;
    return ans;
}
uint64_t hash_boxes(const Sol&b){
    uint64_t h=0xc8d55bce222f2e67ULL;
    for(auto&v:b)for(auto [a,b,c,d]:v)for(unsigned z:{unsigned(a),unsigned(b),unsigned(c),unsigned(d)})
        h=(h^z)*0x100000001b3ULL;
    return h;
}
void search(const Solver&s,Sol& current,Score&actual,Clock::time_point outer,bool commit,bool diag){
    book={};
    const auto start=Clock::now(),limit=outer-chrono::milliseconds(4);
    if(diag){
        book.before=railpath31::score(s,current);
        book.fingerprint=hash_boxes(current);
    }
    if(start+chrono::milliseconds(2)>=limit)return;
    vector<int> debt(s.d);
    bool shortage=false;
    for(int d=0;d<s.d;++d){debt[d]=railspatch31::score_day(s,d,current[d]);shortage|=debt[d]>0;}
    if(!shortage)return;
    array<View,2> views{View{current,{}},View{current,{}}};
    railspatch31::transpose(views[1].boxes);
    vector<Job> list;
    for(int a=0;a<2;++a){
        auto&v=views[a];
        if(Clock::now()>=limit)break;
        for(auto& b:v.boxes)v.walls.push_back(templates31::walls(b,s.w,s.w));
        for(int d=0;d<s.d&&Clock::now()<limit;++d)if(debt[d]){
            auto x=railspatch31::scan(s,d,v.boxes[d],nullptr,nullptr);
            for(const auto&u:x)for(const auto&w:x)if(u.r==w.x&&u.h==w.h&&u.y==w.y&&u.ids.size()+w.ids.size()<=12){
                int debt=patch_debt(s,d,v,u,w);
                if(debt>0)list.push_back({a,d,u,w,debt});
            }
        }
    }
    stable_sort(list.begin(),list.end(),[](const auto&a,const auto&b){return a.debt>b.debt;});
    if(list.size()>32)list.resize(32);
    vector<Replace> best(s.d);
    for(const auto&j:list)if(Clock::now()<limit){
        ++book.pairs;
        auto q=offer(s,views[j.dir],j,limit);
        if(q.gain>best[j.day].gain)best[j.day]=std::move(q);
    } else break;
    long long total[2]={};
    for(int d=0;d<s.d;++d)total[d%2]+=best[d].gain;
    int use=total[1]>total[0];
    book.gain=total[use];
    if(!book.gain){
        book.us=chrono::duration_cast<chrono::microseconds>(Clock::now()-start).count();
        return;
    }
    Sol next=current;
    for(int d=use;d<s.d;d+=2)if(best[d].gain){
        for(auto [i,b]:best[d].output)next[d][i]=b;
        assert(railspatch31::score_day(s,d,next[d])<debt[d]);
        ++book.changed;
    }
    if(diag)assert(railpath31::score(s,next)+book.gain==book.before);
    if(commit){current=std::move(next);actual-=book.gain;}
    book.us=chrono::duration_cast<chrono::microseconds>(Clock::now()-start).count();
}
}

#ifndef AHC031_TEST
int main(int argc,char** argv){
    const auto start=regimes::Clock::now();
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Solver s;
    if(!(cin>>s.w>>s.d>>s.n))return 1;
    s.area.assign(s.d,vector<int>(s.n));
    for(auto& row:s.area)for(int& a:row)cin>>a;
    auto best=regimes::old_result(s);
    const auto root=best.c;
    regimes::Counters stats;
    const int arm=argc==2?atoi(argv[1]):2;
    assert(0<=arm&&arm<=3);
    const auto outerEnd=start+chrono::milliseconds(AHC031_TOTAL_MS+(arm==1?45:0));
    const int railTime=rails31::reserve(s);
    const int spare=rails31::spare(s);
    const bool eligible=spare>31*s.n&&spare<=20000;
    const bool replaceLate=eligible&&arm>=2;
    const auto oldTailEnd=outerEnd-chrono::milliseconds(replaceLate?45:0);
    auto capOld=[&](auto t){return min(t,oldTailEnd);};
    const auto end=outerEnd-chrono::milliseconds(railTime);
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
    if(railTime>0&&actual>1){
        if constexpr(AHC031_RAILS<=2)rails31::search(s,best.origin,best.p,output,actual,oldTailEnd);
        else {
            if constexpr(AHC031_RAILS==5)rails31::search(s,best.origin,best.p,output,actual,capOld(outerEnd-chrono::milliseconds(railTime*2/3)));
            if constexpr(AHC031_RAILS>=11){
                if constexpr(AHC031_RAILS==12||AHC031_RAILS==14)rails31::search(s,best.origin,best.p,output,actual,oldTailEnd);
                else {
                    rails31::search(s,best.origin,best.p,output,actual,capOld(outerEnd-chrono::milliseconds(railTime*3/5)));
                    if(AHC031_RAILS==11||(AHC031_RAILS==15&&rails31::spare(s)>=s.w*20))railpath31::search(s,output,actual,capOld(outerEnd-chrono::milliseconds(railTime/4)),true,true);
                    railspatch31::search(s,output,actual,oldTailEnd,true);
                }
            }else if constexpr(AHC031_RAILS>=6){
                if constexpr(AHC031_RAILS!=7)
                    railpath31::search(s,output,actual,capOld(outerEnd-chrono::milliseconds(railTime/3)),true,AHC031_RAILS!=8);
                if constexpr(AHC031_RAILS!=9)
                    railspatch31::search(s,output,actual,oldTailEnd,true);
            }else railspatch31::search(s,output,actual,oldTailEnd,AHC031_RAILS!=4);
        }
    }

    const bool diag=argc==2;
    if(replaceLate)live_rail_cert::search(s,output,actual,outerEnd,arm==2,diag);
    if(diag){
        const auto q=live_rail_cert::book;
        cerr<<"CERT "<<arm<<' '<<spare<<' '<<railTime<<' '<<int(eligible)<<' '<<int(replaceLate)
            <<' '<<q.before<<' '<<q.fingerprint<<' '<<q.masks<<' '<<q.cert<<' '<<q.pairs
            <<' '<<q.full_jobs<<' '<<q.changed<<' '<<q.gain<<' '<<q.us<<char(10);
    }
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
