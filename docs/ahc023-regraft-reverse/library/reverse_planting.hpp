#pragma once
// https://github.com/tokotoko7777/ahc-workspace
#include <array>
#include <cassert>
#include <span>
#include <vector>
namespace ahc_reverse_plant {
struct Job { int vertex,latest,harvest; };
struct Info { int reach_visits=0,sweeps=0,placed=0,empty_queue=0; };
struct Result { bool feasible=false; std::vector<int> planted; Info info; };
// Returns the componentwise latest planting dates with these IDs, locations
// and harvest dates, or infeasible. The graph must be undirected.
inline Result solve(const std::vector<std::vector<int>>& g,int root,int days,
                    std::span<const Job> jobs) {
    const int n=g.size();
    assert(n>=1&&n<=400&&root>=0&&root<n&&days>=1&&days<=100);
    Result r;r.planted.assign(jobs.size(),0);
    // Single linked lists, avoiding one allocation per populated harvest day.
    std::array<int,101> first;first.fill(-1);
    std::vector<int> next(jobs.size());
    for(int j=int(jobs.size())-1;j>=0;--j){
        const auto [v,s,d]=jobs[j];
        if(v<0||v>=n||s<1||d<=s||d>days)return r;
        next[j]=first[d];first[d]=j;
    }
    std::array<int,400> occ,seen,mark,queue;
    occ.fill(-1);seen.fill(0);mark.fill(0);
    std::array<int,101> countByDeadline{};
    int stamp=0,active=0,maxDeadline=0;
    auto flood=[&](int d,bool undoPlant){
        ++stamp;++r.info.sweeps;
        auto can=[&](int v){return occ[v]<0||(undoPlant&&jobs[occ[v]].latest>=d);};
        if(!can(root)){++r.info.empty_queue;return;}
        int l=0,h=1;queue[0]=root;seen[root]=stamp;
        while(l<h){
            int v=queue[l++];++r.info.reach_visits;
            if(undoPlant&&occ[v]>=0){
                auto& job=jobs[occ[v]];
                r.planted[occ[v]]=d;
                --active;--countByDeadline[job.latest];++r.info.placed;
                occ[v]=-1;
            }
            for(int u:g[v])if(seen[u]!=stamp&&can(u)){
                seen[u]=stamp;queue[h++]=u;
            }
        }
    };
    for(int d=days;d>=1;--d){
        if(first[d]>=0){
            flood(d,false);
            // Ready-to-restore harvest cells have to be simultaneously visible.
            for(int j=first[d];j>=0;j=next[j]){
                const auto [v,s,_]=jobs[j];
                if(occ[v]>=0||seen[v]!=stamp||mark[v]==d)return r;
                mark[v]=d;
            }
            for(int j=first[d];j>=0;j=next[j]){
                const auto [v,s,_]=jobs[j];
                occ[v]=j;++active;++countByDeadline[s];if(maxDeadline<s)maxDeadline=s;
            }
        }
        while(maxDeadline>0&&!countByDeadline[maxDeadline])--maxDeadline;
        if(active&&maxDeadline>=d)flood(d,true);
    }
    r.feasible=active==0;
    return r;
}
}
