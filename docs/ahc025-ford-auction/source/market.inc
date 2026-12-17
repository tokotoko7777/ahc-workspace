// The old schedule finishes first. A move P replacing A within A|B improves
// the sum of squares iff (A-P)*(P-B)>0, *without knowing whether A>B*.
// Use remaining comparisons in a small auction over several pairs.
namespace pivot25 {
using cert::Set;
using cert::unknown;
void auction(Balancer& b,Scale& sc,cert::Book& book,mt19937& rng,cert::Clock::time_point stop,int style) {
    auto& model=*sc.model;
    using Gain=forest025::JointGain;
    struct Slot { shared25::Pool p; int misses=0; };
    vector<Slot> pools(b.d*b.d);
    int limit=3*sc.queries+8,bonus=-1;
    const auto sync=[&]{
        fill(b.load.begin(),b.load.end(),0.);
        for(int i=0;i<b.n;++i) {
            b.w[i]=max(.0001,model.mean[i]);
            b.load[b.where[i]]+=b.w[i];
        }
    };
    auto cmp=[&](pair<Set,Set> x){return book.infer(x.first,x.second);};
    auto call=[&](pair<Set,Set> x){
        assert(sc.queries>0);
        ++audit.probes;
        return sc.cmp(x.first.items(),x.second.items());
    };
    for(int it=0;it<limit&&sc.queries&&cert::Clock::now()<stop;++it){
        sync();
        vector<pair<double,int>> bid;
        for(int i=0;i<b.d;++i)for(int j=i+1;j<b.d;++j){
            int id=i*b.d+j;auto& s=pools[id];
            if(s.p.i!=b.version[i]||s.p.j!=b.version[j]){
                s.p=shared25::Pool{};s.misses=0;
                Set x=Set::from(b.group[i]),y=Set::from(b.group[j]);
                if(b.load[i]<b.load[j])swap(x,y);
                s.p.update(b.version[i],b.version[j],x,y);
            }
            if(s.misses>=9)continue;
            const double g=b.load[i]-b.load[j];
            const double risk=forest025::contrastVar(s.p.H,s.p.L,model);
            const double key=(g*g+.52*risk)/(1+.41*s.misses);
            bid.emplace_back(id==bonus?key*3+.0000005:key,id);
        }
        bonus=-1;
        const int k=min<int>(7,bid.size());
        if(!k)break;
        partial_sort(bid.begin(),bid.begin()+k,bid.end(),greater<>());
        int id=-1,j=-1,side=-1;
        double score=-1.;
        for(int t=0;t<k;++t){
            if(cert::Clock::now()>=stop)break;
            const int idx=bid[t].second,x=idx/b.d,y=idx%b.d;
            auto& s=pools[idx];auto& p=s.p;int h=x,l=y;
            if(Set::from(b.group[h])!=p.H)swap(h,l);
            if(p.node.empty())shared25::create(p,b,h,l,rng,true,false,&model);
            const double vg=forest025::contrastVar(p.H,p.L,model);
            bool ready=false;
            for(int z=0;z<p.size();++z){
                auto a=shared25::expression(p,z,0),c=shared25::expression(p,z,1);
                const int u=cmp(a),v=cmp(c);
                if(!u||!v||(u!=unknown&&v!=unknown&&u!=v))continue;
                int need=(u==unknown)+(v==unknown);
                if(style==6&&need>1)continue; // one-sided proofs only
                ready=true;
                const double mt=shared25::total(a.first,b)-shared25::total(a.second,b);
                const double mf=shared25::total(c.first,b)-shared25::total(c.second,b);
                const double vt=forest025::contrastVar(a.first,a.second,model);
                const double vf=forest025::contrastVar(c.first,c.second,model);
                const double st=sqrt(vt),sf=sqrt(vf);
                const double corr=clamp((vg-vt-vf)/2/st/sf,-.998,.998);
                const double zt=mt/st,zf=mf/sf;
                // G = T+F. A positive or a negative joint quadrant works.
                double expected=0;
                for(int dir:{-1,1}){
                    if((u!=unknown&&u!=dir)||(v!=unknown&&v!=dir))continue;
                    const double norm=(u==unknown?1.:Gain::Phi(zt*dir))*(v==unknown?1.:Gain::Phi(zf*dir));
                    expected+=st*sf*Gain::quadrant(dir*zt,dir*zf,corr)/max(.025,norm);
                }
                const double val=need==0?1.e6+expected:expected/(need==2?2.15:1.);
                if(val>score){
                    score=val;id=idx;j=z;
                    side=u!=unknown?1:v!=unknown?0:(abs(zt)<abs(zf)?0:1);
                }
            }
            if(!ready)s.misses=12;
        }
        if(id<0)continue;
        if(cert::Clock::now()>=stop)break;
        auto& s=pools[id];auto& p=s.p;
        auto a=shared25::expression(p,j,0),c=shared25::expression(p,j,1);
        int u=cmp(a),v=cmp(c);
        if(u==unknown||v==unknown){
            int& answer=side==0?u:v;
            assert(answer==unknown);answer=call(side==0?a:c);
            if(u==unknown||v==unknown){if(answer!=0)bonus=id;else ++s.misses;continue;}
        }
        if(u==0||u!=v){++s.misses;continue;}
        int h=id/b.d,l=id%b.d;
        if(Set::from(b.group[h])!=p.H)swap(h,l);
        const auto P=p.node[j].p,Q=p.all.cut(P);
        if(u==1)shared25::signedInstall(b,h,l,p.H,p.L,P,Q);
        else shared25::signedInstall(b,l,h,p.L,p.H,Q,P);
        ++audit.success;
    }
    sync();
}
}
