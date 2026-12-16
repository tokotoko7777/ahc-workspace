// This module is included inside namespace shared25 after Price and Pool.
#ifndef H25_LOOK
#define H25_LOOK 0
#endif
struct LookState{uint64_t t,f,nt,nf;};
struct LookQuestion{int j,side;double p;pair<Set,Set> proof;};
LookState hypothetical(const Pool& p,LookState x,const LookQuestion& q,bool yes) {
    const auto b=q.side==0?p.below[q.j]:p.above[q.j];
    const auto a=q.side==0?p.above[q.j]:p.below[q.j];
    if(q.side==0){if(yes)x.t|=b;else x.nt|=a;}
    else {if(yes)x.f|=b;else x.nf|=a;}
    return x;
}
double cross(const LookQuestion& a,const LookQuestion& b,const Moments& m){
    const auto [x,y]=a.proof;const auto[r,s]=b.proof;
    double v=0.;
    x.each([&](int i){r.each([&](int j){v+=m.C[i][j];});s.each([&](int j){v-=m.C[i][j];});});
    y.each([&](int i){r.each([&](int j){v-=m.C[i][j];});s.each([&](int j){v+=m.C[i][j];});});
    return v/sqrt(var(x,y,m)*var(r,s,m));
}
pair<int,int> aheadAsk(const Pool& p,const Price& pr,const Moments& m,const Balancer& solver){
    const int n=p.size();const uint64_t keep=(1ull<<n)-1;
    const LookState initial{p.T,p.F,p.noT,p.noF};
    vector<LookQuestion> req;
    for(auto v=keep&~(p.noT|p.noF);v;v&=v-1){
        int j=countr_zero(v);
        for(int side=0;side<2;++side)if(!((side==0?p.T:p.F)>>j&1)){
            req.push_back({j,side,side==0?pr.probT[j]:pr.probF[j],expression(p,j,side)});
        }
    }
    if(req.empty())return {-1,-1};
    auto value=[&](LookState s,int type){
        double best=0.;
        for(auto v=keep&~(s.nt|s.nf);v;v&=v-1){
            int j=countr_zero(v),miss=2-int(s.t>>j&1)-int(s.f>>j&1);
            double w=pr.merit[j];
            if(type==0&&miss)w=0.;
            else if(type==1)w*=miss==0?1.:miss==1?.45:.1;
            best=max(best,w);
        }
        return best;
    };
    auto grade=[&](const LookQuestion& q){
        const auto y=hypothetical(p,initial,q,true),n=hypothetical(p,initial,q,false);
        const double raw=q.p*value(y,1)+(1-q.p)*value(n,1);
        return raw*(.76+.24*q.p)+.06*pr.merit[q.j];
    };
    const int limit=min<int>(10,req.size());
    partial_sort(req.begin(),req.begin()+limit,req.end(),[&](auto a,auto b){return grade(a)>grade(b);});
    auto condition=[&](const LookQuestion& a,const LookQuestion& b,bool yes){
        if(H25_LOOK<2)return b.p;
        const auto[x,y]=a.proof;const auto[r,s]=b.proof;
        const double va=var(x,y,m),vb=var(r,s,m);
        const double u=(total(x,solver)-total(y,solver))/sqrt(va);
        const double v=(total(r,solver)-total(s,solver))/sqrt(vb);
        const double rho=clamp(cross(a,b,m),-.96,.96);
        const double px=forest025::JointGain::Phi(u),py=forest025::JointGain::Phi(v);
        const double P=forest025::JointGain::bivariate(u,v,rho);
        const double c=yes?P/max(.01,px):(py-P)/max(.01,1-px);
        return clamp(c,0.,1.);
    };
    double best=-1.;
    pair<int,int> use{-1,-1};
    for(int j=0;j<limit;++j){
        const auto q=req[j];
        double score=0.;
        for(bool positive:{false,true}){
            const double prob=positive?q.p:1-q.p;
            auto cur=hypothetical(p,initial,q,positive);
            const double exact=value(cur,0);
            if(exact>0.){score+=prob*exact;continue;}
            double future=.14*value(cur,1);
            for(int k=0;k<limit;++k)if(k!=j){
                const auto next=req[k];const uint64_t b=1ull<<next.j;
                if((cur.nt|cur.nf)&b)continue;
                if((next.side==0?cur.t:cur.f)&b)continue;
                const auto y=hypothetical(p,cur,next,true),n=hypothetical(p,cur,next,false);
                const double expected=condition(q,next,positive);
                const double s1=value(y,0),s0=value(n,0);
                future=max(future,.56*(expected*s1+(1-expected)*s0)+.08*value(y,1));
            }
            score+=prob*future;
        }
        score+=.035*pr.merit[q.j];
        if(score>best){best=score;use={q.j,q.side};}
    }
    return use;
}
