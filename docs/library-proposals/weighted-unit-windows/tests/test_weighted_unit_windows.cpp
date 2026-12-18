#include "../library/weighted_unit_windows.hpp"
#include <cassert>
#include <iostream>
#include <random>
#include <algorithm>
#include <functional>
#include <limits>

using ahc::WeightedUnitJob;
using ahc::WeightedUnitSchedule;
std::int64_t brute(const std::vector<int>& cap,const std::vector<WeightedUnitJob>& jobs,bool deadline){
    std::vector<int> slots;
    for(std::size_t j=0;j<cap.size();++j)for(int k=0;k<cap[j];++k)slots.push_back(int(j));
    assert(slots.size()<=13);
    std::vector<std::int64_t> d(1u<<slots.size(),-1);d[0]=0;
    for(const auto& job:jobs)for(int k=0;k<job.copies;++k){
        auto e=d;
        for(std::size_t m=0;m<d.size();++m)if(d[m]>=0){
            for(std::size_t i=0;i<slots.size();++i)if(!(m>>i&1u) && (deadline?slots[i]<=job.endpoint:slots[i]>=job.endpoint))
                e[m|(1u<<i)]=std::max(e[m|(1u<<i)],d[m]+job.value);
        }
        d=std::move(e);
    }
    return *std::max_element(d.begin(),d.end());
}
void check(const std::vector<int>& cap,const std::vector<WeightedUnitJob>& jobs,const WeightedUnitSchedule& r,bool deadline){
    auto left=cap;
    std::vector<int> q(jobs.size());std::int64_t weight=0;
    for(auto a:r.assignments){
        assert(a.job>=0&&a.job<int(jobs.size())&&a.slot>=0&&a.slot<int(cap.size())&&a.count>0);
        assert(deadline?a.slot<=jobs[a.job].endpoint:a.slot>=jobs[a.job].endpoint);
        left[a.slot]-=a.count;assert(left[a.slot]>=0);
        q[a.job]+=a.count;assert(q[a.job]<=jobs[a.job].copies);
        weight+=jobs[a.job].value*a.count;
    }
    assert(q==r.used&&weight==r.total&&r.total==brute(cap,jobs,deadline));
}
template<class Exception,class F>void fail(F f){try{f();assert(false);}catch(const Exception&){}}
int main(){
    using namespace ahc;
    const std::vector<int> cap{1,1,0,2};
    const std::vector<WeightedUnitJob> input{{3,3,9},{0,1,7},{1,2,5},{0,3,-1},{-999,0,100}};
    const auto a=schedule_unit_releases(cap,input);
    check(cap,input,a,false);assert(a.total==30);
    const auto b=schedule_unit_deadlines(cap,input);
    check(cap,input,b,true);assert(b.total==34);
    assert(schedule_unit_deadlines({},{}).total==0);
    const auto ids=schedule_unit_releases({1},{{0,1,1},{0,1,1}});
    assert(ids.used==std::vector<int>({1,0}));
    fail<std::invalid_argument>([]{schedule_unit_releases({-1},{}) ;});
    fail<std::invalid_argument>([]{schedule_unit_deadlines({1},{{0,-1,5}});});
    fail<std::out_of_range>([]{schedule_unit_deadlines({1},{{1,1,0}});});
    fail<std::out_of_range>([]{schedule_unit_releases({},{{0,1,0}});});
    fail<std::overflow_error>([]{schedule_unit_releases({2},{{0,2,std::numeric_limits<std::int64_t>::max()}});});
    std::mt19937 rng(10578023);
    for(int c=0;c<3500;++c){
        const int n=1+rng()%6;
        std::vector<int> cap(n);
        for(auto& x:cap)x=rng()%3;
        std::vector<WeightedUnitJob> work;
        for(int k=0,N=rng()%12;k<N;++k)work.push_back({int(rng()%n),int(rng()%4),std::int64_t(rng()%31)-9});
        check(cap,work,schedule_unit_releases(cap,work),false);
        check(cap,work,schedule_unit_deadlines(cap,work),true);
    }
    std::cout<<"7000 random exact capacitated schedules plus ties, zero, outside and overflow contracts\n";
}
