#ifndef AHC030_ANNEAL
#define AHC030_ANNEAL 0
#endif
#ifndef AHC030_ANNEAL_STEPS
#define AHC030_ANNEAL_STEPS 72000
#endif
namespace assignment30{
struct Fit{Mask support;double score=1e100;int visits=0;};
struct Counts{int tries=0,legal=0,guesses=0,wrong=0,proposals=0,same=0,exact=0;};
Counts stats;
template<class M>
Fit refine(const Solver& s,M& mod,Clock::time_point stop,unordered_set<Mask>* ignored=nullptr,int cap=AHC030_ANNEAL_STEPS) {
    ++stats.tries;
    const auto& tab=mod.factors;
    const int m=s.m,n=tab.size();
    if(n<7||m<=1)return {};
    // Shape/placement major keeps the complete contribution vector contiguous.
    vector<vector<uint16_t>> data(m);
    vector<vector<int>> domain(m);
    vector<vector<double>> prop(m);
    vector<int> weight(n);vector<vector<double>> cost(n);
    for(int j=0;j<n;++j){
        const auto& a=tab[j];weight[j]=a.dig;cost[j].resize(s.total+1);
        if(!a.dig){
            double ma=*max_element(a.likelihood.begin(),a.likelihood.end());
            for(int t=0;t<=s.total;++t)cost[j][t]=log(ma)-log(a.likelihood[t]);
        }
    }
    for(int i=0;i<m;++i){
        const int z=s.shapes[i].pos.size();
        data[i].resize(z*n);
        double f=0;
        for(int j=0;j<z;++j)if(s.shapes[i].pos[j].active){
            domain[i].push_back(j);
            f+=mod.prob[i][j];
            prop[i].push_back(f);
            for(int k=0;k<n;++k)data[i][j*n+k]=tab[k].statistic[i][j];
        }
        assert(!domain[i].empty());
    }
    auto weighted=[&](int i,double u){
        int q=lower_bound(prop[i].begin(),prop[i].end(),u)-prop[i].begin();
        return domain[i][min(q,int(domain[i].size())-1)];
    };
    posterior30::Xor rnd;
    rnd.x^=9676312310711ULL*(1+s.operations);
    vector<Fit> top;
    vector<int> saved;
    double best=1e100;
    int total_steps=cap,restarts=min(7,max(3,total_steps/15000));
    const int seg=total_steps/restarts;
    int lim=seg;
    for(int rt=0;rt<restarts&&Clock::now()<stop;++rt){
        vector<int> base(n),next(n),pos(m);
        for(int i=0;i<m;++i){
            int j=rt>0&&!saved.empty()&&rnd()%5!=0?saved[i]:weighted(i,rnd.uniform());
            if(rt%4==3)j=domain[i][rnd()%domain[i].size()];
            pos[i]=j;
            for(int k=0;k<n;++k)base[k]+=data[i][j*n+k];
        }
        auto full_cost=[&](){
            double sum=0;int fail=0;
            for(int k=0;k<n;++k){
                if(weight[k])fail+=abs(base[k]-tab[k].o.y);
                else sum+=cost[k][base[k]];
            }
            return pair{sum,fail};
        };
        auto [val,viol]=full_cost();
        auto save=[&](){
            if(viol!=0)return;
            if(val>best+9.)return;
            Mask w;
            for(int i=0;i<m;++i)w|=s.shapes[i].pos[pos[i]].mask;
            if(ignored&&ignored->contains(w))return;
            auto f=find_if(top.begin(),top.end(),[&](const Fit&q){return q.support==w;});
            if(f==top.end()){if(top.size()<96)top.push_back({w,val,1});}
            else{f->score=min(f->score,val);++f->visits;}
            if(val<best){best=val;saved=pos;}
        };
        save();
        int q=0;
        for(int it=0;it<lim;++it){
            ++q;
            if((it&255)==0&&Clock::now()>=stop)break;
            const int a=rnd()%m;
            if(domain[a].size()<2)continue;
            const int b=(rt>=2&&rnd()%9==0)?int(rnd()%m):-1;
            const int t=rnd()%3?weighted(a,rnd.uniform()):domain[a][rnd()%domain[a].size()];
            int u=-1;
            if(b>=0&&b!=a)u=rnd()%3?weighted(b,rnd.uniform()):domain[b][rnd()%domain[b].size()];
            if(t==pos[a]&&(u<0||u==pos[b]))continue;
            const uint16_t *inc=data[a].data()+t*n,*dec=data[a].data()+pos[a]*n;
            int bad=0;double sum=0.;
            if(u<0)for(int k=0;k<n;++k){
                int x=base[k]+inc[k]-dec[k];next[k]=x;
                if(weight[k])bad+=abs(x-tab[k].o.y);
                else sum+=cost[k][x];
            }else{
                const uint16_t *q0=data[b].data()+u*n,*q1=data[b].data()+pos[b]*n;
                for(int k=0;k<n;++k){
                    int x=base[k]+inc[k]-dec[k]+q0[k]-q1[k];next[k]=x;
                    if(weight[k])bad+=abs(x-tab[k].o.y);
                    else sum+=cost[k][x];
                }
            }
            double f=double(it)/lim,tau=(rt<2?3.2:2.1)*(1.-f)+.18;
            double jump=sum-val+(1.8+8.*f)*(bad-viol);
            if(jump<=0.||(jump<tau*15.&&rnd.uniform()<exp(-jump/tau))){
                base.swap(next);pos[a]=t;if(u>=0)pos[b]=u;
                val=sum;viol=bad;
                if(viol==0&&(val<=best+1e-11||(it&127)==0))save();
            }
        }
        stats.proposals+=q;
        if(best<1e100)++stats.legal;
    }
    if(top.empty())return {};
    sort(top.begin(),top.end(),[](const Fit&a,const Fit&b){return a.score<b.score;});
    Fit b=top.front();
    double alternative=top.size()>1?top[1].score-b.score:30.;
    // Repeated convergence and a separated runner-up are *screening*
    // heuristics; neither is used as proof or to eliminate other placements.
    if(b.visits>=5&&alternative>=1.5){++stats.exact;return b;}
    if(b.visits>=2&&alternative>=6.)return b;
    return {};
}
}
