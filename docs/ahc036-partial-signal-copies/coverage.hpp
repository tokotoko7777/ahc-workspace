#pragma once
#include <algorithm>
#include <utility>
#include <vector>
// AHC036 fixed-walk exact full-copy evaluator.
// Approximates free routing only by freezing the literal walk, not score on that walk.
namespace coverage {
struct Delta {
    const std::vector<int>& walk;
    int lb;
    std::vector<std::vector<int>> occurrence;
    std::vector<int> unaffected, changed, member, stamp;
    int mark=0, wave=0;
    Delta(int n,const std::vector<int>& w,int k):
      walk(w),lb(k),occurrence(n),unaffected(w.size()),changed(w.size()),
      member(n,-1),stamp(w.size(),-1){
        for(int i=0;i<(int)w.size();++i)occurrence[w[i]].push_back(i);
    }
    // Full windows: add maximum end for each start in a maximal covered run.
    template<bool B> void window(const std::vector<int>& A,int p){
        ++mark;
        for(int j=0;j<lb;++j)member[A[p+j]]=mark;
        auto& end=B?unaffected:changed;
        for(int j=0;j<lb;++j){
            int u=A[p+j];
            if(member[u]!=mark)continue;
            // Avoid processing repeated values while preserving membership of u.
            member[u]=~mark;
            for(int t:occurrence[u]) {
                if(t&&(member[walk[t-1]]==mark||member[walk[t-1]]==~mark))continue;
                int q=t+1;
                while(q<(int)walk.size()&&(member[walk[q]]==mark||member[walk[q]]==~mark))++q;
                for(int k=t;k<q;++k){
                    if constexpr(!B){
                        if(stamp[k]!=wave){stamp[k]=wave;end[k]=q;continue;}
                    }
                    if(end[k]<q)end[k]=q;
                }
            }
        }
    }
    std::pair<int,int> affected(int first,int len,int la)const{
        return {std::max(0,first-lb+1),std::min(la-lb+1,first+len)};
    }
    void prepare(const std::vector<int>& A,int first,int len){
        std::fill(unaffected.begin(),unaffected.end(),0);
        const auto [l,r]=affected(first,len,A.size());
        for(int p=0;p<l;++p)window<true>(A,p);
        for(int p=r;p+lb<=(int)A.size();++p)window<true>(A,p);
    }
    void set(const std::vector<int>& A,int first,int len){
        ++wave;
        const auto [l,r]=affected(first,len,A.size());
        for(int p=l;p<r;++p)window<false>(A,p);
    }
    int end(int t)const{return stamp[t]==wave?std::max(unaffected[t],changed[t]):unaffected[t];}
    int total()const{
        int score=0;
        for(int t=0;t<(int)walk.size();++score){
            const int u=end(t);
            if(u<=t)return 1000000;
            t=u;
        }
        return score;
    }
};
}
