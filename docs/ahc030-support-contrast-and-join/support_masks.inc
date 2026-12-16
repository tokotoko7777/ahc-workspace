#ifndef AHC030_ACTIVE_SUPPORT
#define AHC030_ACTIVE_SUPPORT 0
#endif
#ifndef AHC030_SURVEY_BOUND_OLD
#define AHC030_SURVEY_BOUND_OLD 0
#endif
struct ActiveStats {int turns=0,offers=0,added=0,chosen=0;long long micros=0;};
ActiveStats activestat;
vector<vector<int>> supportMasks(const Belief& b,const vector<Site>& worlds,const Solver& s,int arm,Clock::time_point stop){
    vector<vector<int>> out;
    vector<int> var;
    for(int c=0;c<s.L;++c)if(s.observed[c]<0)var.push_back(c);
    if(var.size()<2||worlds.size()<2)return out;
    if(arm==5||arm==6){
        auto same=supportMasks(b,worlds,s,1,stop);
        Xor r; r.x^=uint64_t(s.operations+41)*14029467366897019727ull;
        for(auto& v:same){
            const int k=v.size();
            std::vector<int> z=var;
            for(int i=0;i<k;++i)std::swap(z[i],z[i+r()%(z.size()-i)]);
            if(arm==6){
                const int u=worlds[r()%worlds.size()].first,h=worlds[r()%worlds.size()].first;
                std::stable_sort(z.begin(),z.end(),[&](int a,int c){
                    const auto& x=b.w[u].w.counts;const auto& y=b.w[h].w.counts;
                    return int(x[a])-y[a]>int(x[c])-y[c];});
            }
            z.resize(k);out.push_back(std::move(z));
        }
        return out;
    }
    if(arm==2){
        // Equally many extra proposals from the legacy spatially neutral family.
        Xor r; r.x^=uint64_t(s.operations+41)*14029467366897019727ull;
        for(int i=0;i<12;++i){
            vector<int> z=var;
            int k=min<int>(z.size(),2+(r()%max(1,int(z.size())-1)));
            for(int i=0;i<k;++i)swap(z[i],z[i+r()%(z.size()-i)]);
            z.resize(k);out.push_back(move(z));
        }
        return out;
    }
    vector<double> mean(s.L);
    for(auto [w,p]:worlds)for(int c:var)mean[c]+=p*b.w[w].w.support[c];
    vector<int> target;
    for(int i:var)if(mean[i]>1.e-6&&mean[i]<1.-1.e-6)target.push_back(i);
    sort(target.begin(),target.end(),[&](int a,int c){
        return pair{abs(mean[a]-.5),a}<pair{abs(mean[c]-.5),c};});
    vector<int> picked;
    for(int c:target){
        if(int(picked.size())==6)break;
        if(picked.size()<2||none_of(picked.begin(),picked.end(),[&](int a){return abs(a/s.n-c/s.n)+abs(a%s.n-c%s.n)<2;}))
            picked.push_back(c);
    }
    for(int c:target)if(picked.size()<6&&find(picked.begin(),picked.end(),c)==picked.end())picked.push_back(c);
    auto left=var;
    for(int t:picked){
        if(Clock::now()>=stop)break;
        vector<double> dir(s.L);
        for(auto [j,p]:worlds){
            const auto& w=b.w[j].w;
            const double z=p*(double(w.support[t])-mean[t]);
            for(int c:var)dir[c]+=z*w.counts[c];
        }
        for(double sg:{1.,-1.}){
            sort(left.begin(),left.end(),[&](int a,int c){return pair{-sg*dir[a],a}<pair{-sg*dir[c],c};});
            const int n=count_if(left.begin(),left.end(),[&](int c){return sg*dir[c]>1.e-10;});
            if(n<=0)continue;
            // The mask has positive weights only. Its covariance with the
            // support bit is the sum of the individual signed covariances.
            const int best=min<int>(max(2,n),left.size());
            double sum=0.;int k=best;double hi=0.;
            for(int i=0;i<best;++i){
                sum+=sg*dir[left[i]];
                const double proxy=sum/sqrt(2.+i)+1.e-13*i;
                if(i>=1&&proxy>hi){hi=proxy;k=i+1;}
            }
            if(k>=2)out.emplace_back(left.begin(),left.begin()+k);
        }
    }
    if(arm>=3){
        std::vector<int> stable;
        for(int c=0;c<s.L;++c)if(s.observed[c]>=0||s.lower[c]==s.upper[c])stable.push_back(c);
        const size_t prev=out.size();
        for(size_t i=0;i<prev&&out.size()<24;++i){
            std::vector<int> p=out[i];Mask used;
            for(int u:p)used[u]=true;
            const int k=p.size();
            if(arm==3){
                const int lim=min(s.L*3/5,k*4);
                for(int c:stable)if(!used[c]&&int(p.size())<lim)p.push_back(c);
                if(int(p.size())>k+1)out.push_back(move(p));
            }
            if(arm==4&&k<s.L-1){
                std::vector<int> opp;
                for(int c=0;c<s.L;++c)if(!used[c])opp.push_back(c);
                if(opp.size()>=2)out.push_back(move(opp));
            }
        }
    }
    return out;
}
