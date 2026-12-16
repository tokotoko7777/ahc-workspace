#ifndef R30_MODE
#define R30_MODE 0
#endif
#ifndef R30_BOUNDARY
#define R30_BOUNDARY 0
#endif
#ifndef R30_LOG_TRACE
#define R30_LOG_TRACE 0
#endif
namespace revisit30 {
using project30::PairDist;
using project30::P;
using signatures30::Exact;
using signatures30::Weight;
struct Count {
    int attempts=0,old_ready=0,old_miss=0,scored=0,timeout=0,changedReady=0,changedMiss=0;
    int selectReady=0,selectOpen=0,selectUpper=0,missWouldOpen=0,missWouldUpper=0;
    long long micros=0;
} ct;
struct Evidence30{
    const Exact* ex=nullptr;
#if R30_BOUNDARY
    shared_ptr<const frontier30::Graph> g;
#endif
    Mask variable,possible;
    PairDist distribution(const Solver& s,int a,int b)const{
        if(ex)return project30::pairedDist(s,*ex,a,b);
#if R30_BOUNDARY
        if(g)return frontier30::paired(s,*g,a,b);
#endif
        assert(false);
        return {};
    }
};
static std::pair<double,int> raw_cost(const Exact* z){
    if(!z||!z->complete)return {1.e100,1000000000};
    int rows=0,sites=0;
    for(const auto& [a,b]:z->couples)rows+=a->r.size()+b->r.size();
    for(const auto& own:z->atoms)for(const auto& sig:own)sites+=sig.sites.size();
    return {rows,sites};
}
int choose(const Solver& s,const vector<shared_ptr<const Exact>>& zs,const vector<terminal::Component>& comps,
           const Weight& weight,const Mask& must,const Mask& may,int old,Clock::time_point stop){
    const auto begin=Clock::now();++ct.attempts;
    assert(zs.size()==comps.size());
    auto ret=[&](int x){ct.micros+=chrono::duration_cast<chrono::microseconds>(Clock::now()-begin).count();return x;};
    std::vector<Evidence30> good;
    Mask missing;
    std::array<double,Limit> score{},zero;zero.fill(1.);
    for(int k=0;k<int(zs.size());++k){
        const Exact* z=zs[k].get();
        const auto [rows,sites]=raw_cost(z);
        Evidence30 info;
        const bool avail=z&&z->complete&&rows<=300&&sites<=1750;
        for(int f:comps[k].var){
            const auto& field=s.shapes[f];
            std::array<double,Limit> p{};
            for(int j=0;j<int(field.pos.size());++j)if(field.pos[j].active){
                const double v=weight[f].empty()?1./field.active_count:weight[f][j];
                for(int c:field.pos[j].cells)p[c]+=v;
            }
            for(int c=0;c<s.L;++c){
                info.variable[c]=info.variable[c]||(field.cover[c]&&field.cover[c]<field.active_count);
                info.possible[c]=info.possible[c]||field.cover[c]>0;
                const double a=clamp(p[c],0.,1.);
                score[c]+=a*(1.-a);zero[c]*=1.-a;
            }
        }
        if(avail){info.ex=z;info.possible=z->possible;good.push_back(std::move(info));}
#if R30_BOUNDARY
        else if(s.m>=8&&comps[k].var.size()>1&&Clock::now()<stop){
            info.g=frontier30::acquire(s,comps[k],min(stop,Clock::now()+chrono::milliseconds(3)));
            if(info.g)good.push_back(std::move(info));else missing|=info.variable;
        }
#endif
        else missing|=info.variable;
    }
    if(good.empty())return ret(old);
    const bool ready=!missing[old];ct.old_ready+=ready;ct.old_miss+=!ready;
    vector<pair<double,int>> qs,ts;
    for(int c=0;c<s.L;++c)if(!missing[c]&&s.observed[c]<0){
        if(c!=old&&s.lower[c]<s.upper[c])qs.emplace_back(-score[c]*(must[c]?.85:(may[c]?1.25:.70)),c);
        if(may[c]&&!must[c])ts.emplace_back(-zero[c]*(1.-zero[c]),c);
    }
    if(ts.size()<2||qs.empty())return ret(old);
    sort(qs.begin(),qs.end());sort(ts.begin(),ts.end());
    // All selection arms do exactly the same local projection work.
    // For an unmodelable old probe, project its known signal while
    // omitting only independent nuisance response from incomplete components.
    vector<int> probes{old},targets;
    for(int i=0;i<min(4,int(qs.size()));++i)probes.push_back(qs[i].second);
    for(int c:probes)if(!missing[c]&&!must[c]&&may[c])targets.push_back(c);
    for(auto [v,t]:ts){
        if(targets.size()>=9)break;
        if(find(targets.begin(),targets.end(),t)==targets.end())targets.push_back(t);
    }
    int answer=old;double best=-1.,vold=0.;
    for(int c:probes){
        double v=0.;
        for(int t:targets){
            if(Clock::now()>=stop){++ct.timeout;return ret(old);}
            P all{},none{};all[0]=none[0]=1.;int len=0;
            for(const auto& u:good){
                if(!u.possible[c]&&!u.possible[t])continue;
                const int qb=u.variable[c]?c:-1;
                const int target=u.possible[t]?t:-1;
                if(qb<0&&target<0)continue;
                const auto a=u.distribution(s,qb,target);
                assert(len+a.len<=s.m);
                all=project30::times(all,len,a.all,a.len);none=project30::times(none,len,a.none,a.len);len+=a.len;
            }
            v+=project30::gain(all,none,len,1);
        }
        if(c==old){vold=v;continue;}
        if(v>best*1.025&&v>1.e-10){best=v;answer=c;}
    }
    ++ct.scored;
    // The 2.5% margin and .34 unsupported fallback are the frozen previous
    // controls. The novel upper-bound rule uses no case-derived threshold.
    const bool clear=answer!=old&&best>vold*1.025;
    const bool chooseReady=ready&&clear;
    const bool chooseOpen=answer!=old&&!ready&&best>.34;
    const bool chooseUpper=chooseOpen&&clear;
    ct.selectReady+=chooseReady;ct.selectOpen+=chooseOpen;ct.selectUpper+=chooseUpper;
    ct.missWouldOpen+=!ready&&chooseOpen;ct.missWouldUpper+=!ready&&chooseUpper;
    int result=old;
    if constexpr(R30_MODE!=0){
        if(chooseReady)result=answer;
        else if constexpr(R30_MODE==2){if(chooseOpen)result=answer;}
        else if constexpr(R30_MODE==3){if(chooseUpper)result=answer;}
    }
    if(result!=old){ct.changedReady+=ready;ct.changedMiss+=!ready;}
#if R30_LOG_TRACE
    if(result!=old)cout<<"#R30TRACE "<<s.operations<<' '<<ready<<' '<<old<<' '<<result<<' '<<vold<<' '<<best<<'\n';
#endif
    return ret(result);
}

void report(){
    cout<<"#R30 "<<ct.attempts<<' '<<ct.old_ready<<' '<<ct.old_miss<<' '<<ct.scored<<' '<<ct.timeout<<' '
        <<ct.changedReady<<' '<<ct.changedMiss<<' '<<ct.selectReady<<' '<<ct.selectOpen<<' '<<ct.selectUpper<<' '<<ct.micros<<'\n';
#if R30_BOUNDARY
    frontier30::report();
#endif
}
}
