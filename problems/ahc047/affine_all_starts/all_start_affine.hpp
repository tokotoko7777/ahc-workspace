#pragma once

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

namespace affine_hits {
// All emissions start with labels[start]. The transient move matrix Q omits
// matches. h is the probability of matching on the next move. Squaring the
// affine operator is (Q,h)^2 = (Q*Q, h+Q*h), evaluated against a zero column.
// Only the union reachable from the initialized starts is materialized.
inline std::vector<double> all_starts(std::string_view labels,
    const std::vector<double>& transition,uint64_t emissions,
    std::string_view pattern,int* union_size=nullptr) {
    const int n=labels.size(),k=pattern.size();
    assert(n>0&&int(transition.size())==n*n);
    if(union_size) *union_size=0;
    if(k==0)return std::vector<double>(n,1);
    if(emissions<uint64_t(k))return std::vector<double>(n,0);
    std::vector<int> failure(k);
    for(int i=1;i<k;++i) {
        int z=failure[i-1];
        while(z&&pattern[z]!=pattern[i]) z=failure[z-1];
        failure[i]=z+(pattern[z]==pattern[i]);
    }
    auto advance=[&](int a,char b) {
        while(a&&pattern[a]!=b)a=failure[a-1];
        return a+(pattern[a]==b);
    };
    std::vector<int> jump(n*k);
    for(int i=0;i<k;++i)for(int v=0;v<n;++v)jump[i*n+v]=advance(i,labels[v]);
    std::vector<int> idx(n*k,-1),states,starts(n);
    states.reserve(n*k);
    auto insert=[&](int a,int z) {
        int id=a*k+z;
        if(idx[id]<0) {
            idx[id]=states.size();
            states.push_back(id);
        }
        return idx[id];
    };
    for(int s=0;s<n;++s) {
        const int a=jump[s];
        starts[s]=(a==k?-1:insert(s,a));
    }
    struct Edge {int from,to;double weight;};
    std::vector<Edge> edge;
    std::vector<double> h;
    for(int i=0;i<int(states.size());++i) {
        const int s=states[i]/k,z=states[i]%k;
        double hit=0.;
        for(int v=0;v<n;++v) {
            const double p=transition[s*n+v];
            if(p<=0.)continue;
            const int b=jump[z*n+v];
            if(b==k) hit+=p;
            else edge.push_back({i,insert(v,b),p});
        }
        h.push_back(hit);
    }
    const int m=states.size();
    if(union_size)*union_size=m;
    std::vector<double> a(m*m),b(m*m),u(m),v(m),w(m);
    for(auto [i,j,p]:edge) a[i*m+j]+=p;
    for(uint64_t t=emissions-1;t;) {
        if(t&1) {
            for(int i=0;i<m;++i) {
                double x=h[i];
                const auto* p=a.data()+i*m;
                for(int j=0;j<m;++j) x+=p[j]*v[j];
                w[i]=x;
            }
            v.swap(w);
        }
        t>>=1;
        if(!t)break;
        std::fill(b.begin(),b.end(),0.);
        for(int i=0;i<m;++i) {
            auto* row=b.data()+i*m;
            const double* first=a.data()+i*m;
            double x=h[i];
            for(int s=0;s<m;++s) {
                double mass=first[s];
                if(!mass) continue;
                x+=mass*h[s];
                const double* second=a.data()+s*m;
                for(int j=0;j<m;++j) row[j]+=mass*second[j];
            }
            u[i]=x;
        }
        h.swap(u);a.swap(b);
    }
    std::vector<double> answer(n);
    for(int i=0;i<n;++i)answer[i]=(starts[i]<0?1.:std::clamp(v[starts[i]],0.,1.));
    return answer;
}
}
