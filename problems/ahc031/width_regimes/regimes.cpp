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
    int w,d,n;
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
                if(fixed_sum<=w) {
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
                    while(sum>w) {
                        int jbest=-1,loss=wide+1;
                        for(int j=0;j<count;++j) if(heights[j]>1) {
                            int value=std::clamp(area[t][first+j]-(heights[j]-1)*wide,0,wide);
                            if(value<loss) loss=value,jbest=j;
                        }
                        if(loss==wide) {
                            int take=std::min(heights[jbest]-1,sum-w);
                            heights[jbest]-=take;sum-=take;
                        } else {
                            --heights[jbest];--sum;
                        }
                    }
                }
                heights[count-1]+=w-sum;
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
                    if(min_sum==w) continue;
                    std::vector<int> reward(w+1);
                    if(day>0) for(int j=first;j<end-1;++j) ++reward[boxes[day-1][j].c];
                    if(day+1<d) for(int j=first;j<end-1;++j) ++reward[boxes[day+1][j].c];
                    int old=0;
                    for(int j=first;j<end-1;++j) old+=reward[boxes[day][j].c];
                    auto placement=maximize_ordered_cut_reward(w,gaps,reward);
                    if(placement.reward<=old) continue;
                    improved=true;
                    cost-=2LL*width*(placement.reward-old);
                    int top=0;
                    for(int j=first;j<end;++j) {
                        auto& b=boxes[day][j];
                        int bottom=(j==end-1)?w:placement.cuts[j-first];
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
        z+=2LL*s.w*(g-1-equal_count(a.x.data()+1,a.x.data()+g,b.x.data()+1,b.x.data()+g));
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
int minimum_width(const vector<int>& a,int l,int r,int W){
    int area=accumulate(a.begin()+l,a.begin()+r,0);
    // ceil heights can add less than the number of units. The upper end
    // also handles an individually infeasible column (the sentinel W+1).
    int low=max(1,(area+W-1)/W);
    int high=min(W+1,max(low,(area+W-(r-l))/(W-(r-l)+1)));
    auto feasible=[&](int x){
        int h=0;
        for(int j=l;j<r;++j)h+=(a[j]+x-1)/x;
        return h<=W;
    };
    if(high<=W&&!feasible(high))high=W+1;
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
            a[d][g]=minimum_width(s.area[d],l,ends[g],s.w);
    return a;
}

vector<int> cost_recovery(const Solver& s,const vector<int>& ends,int d,vector<int> widths){
    int total=accumulate(widths.begin(),widths.end(),0);
    vector<int> old(ends.size()),delta(ends.size());
    auto loss=[&](int i,int width){
        return deficiency(s.area[d],i?ends[i-1]:0,ends[i],width,s.w);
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
            if(shared<=s.w)peak[end-1]+=s.w-shared;
            for(int d=v.l;d<v.r;++d){
                auto& row=p.rows[d];
                array<int,MAX> buf;
                const int* h;
                if(shared<=s.w)h=peak.data()+start;
                else{
                    deficiency(s.area[d],start,end,width,s.w,buf.data());
                    h=buf.data();
                }
                int z=0;
                for(int j=start;j<end;++j)row.y[j]=z+=h[j-start];
                assert(z==s.w);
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
    vector<int> gaps,reward(s.w+1);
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
                if(minsum==s.w)continue;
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
                auto place=maximize_ordered_cut_reward(s.w,gaps,reward);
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
    if(best.c.value()==1)return;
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
    if constexpr(AHC031_MODE)
        regimes::run(s,best,AHC031_MODE,start+chrono::milliseconds(regimes::FINAL_MS),stats);
#ifdef AHC031_STATS
    cerr<<"REGIMES "<<root.value()<<' '<<root.area<<' '<<root.h<<' '<<root.v
        <<' '<<best.c.value()<<' '<<best.c.area<<' '<<best.c.h<<' '<<best.c.v
        <<' '<<best.source<<' '<<best.p.blocks<<' '<<best.p.forced<<' '<<stats.fixed_trials<<' '<<stats.block_trials
        <<' '<<stats.pruned<<' '<<stats.aligned<<' '<<stats.updates<<' '<<stats.tries<<' '<<stats.seen<<' '
        <<stats.phase_cut<<' '<<stats.cached<<'\n';
#endif
    for(const auto& day:regimes::boxes(s,best.p))for(auto [a,b,c,d]:day)
        cout<<a<<' '<<b<<' '<<c<<' '<<d<<'\n';
}
#endif
