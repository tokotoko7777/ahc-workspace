from pathlib import Path
def add(s,r,mode):
    x='template<bool SaveComparisons=false>\nvoid valueExchange('
    assert s.count(x)==1
    s=s.replace(x,(r/'orientation.inc').read_text()+'\n'+x)
    x='''        if(!shortl.empty()&&best.cost>0){
            best={};'''
    y='''        std::array<j25query::Arm,44> portfolio;
        int portfolioN=0;
        if(!shortl.empty()&&best.cost>0){
            best={};'''
    assert s.count(x)==1;s=s.replace(x,y)
    x='''                const double v=gain/p.cost;
                p.value=.75*v+.25*p.value;
                if(p.value>best.value)best=p;'''
    y='''                const double v=gain/p.cost;
                p.value=.75*v+.25*p.value;
                if(p.value>best.value)best=p;
                if(b.d<=7&&pendingA<0&&p.cost+1<=scale.queries&&orientation.a>=0){
                    const double ps=JointGain::Phi((m[p.a]-m[p.b])/
                        sqrt(max(1.e-7,p.st*p.st+p.sc*p.sc+2*p.corr*p.st*p.sc)));
                    // Occurring on both comparisons with the same sign implies
                    // that the full original bag sign has that same direction.
                    double plus=0.,minus=0.;
                    if(p.prior==cert::unknown){
                        plus=JointGain::value(p.mt,p.mc,p.st,p.sc,p.corr,p.knownX,p.knownY,1);
                        minus=max(0.,gain-plus);
                    }else if(p.prior>0)plus=gain;
                    else minus=gain;
                    portfolio[portfolioN++]={p.a,p.b,p.prior,p.cost,plus/p.cost,minus/p.cost,ps};
                }'''
    assert s.count(x)==1;s=s.replace(x,y)
    x='''        if(orientation.a>=0&&pendingA<0&&best.cost>0){
            const int a=orientation.a,c=orientation.b;'''
    y='''        if(orientation.a>=0&&pendingA<0&&best.cost>0){
            ++j25query::stat.rounds;
            if(portfolioN>=2){
                const int origA=orientation.a,origB=orientation.b;
                double before=0.;
                for(int j=0;j<portfolioN;++j)before=max(before,portfolio[j].total());
                j25query::Info selected;
                for(auto [a,c]:pairs){
                    if(orient.infer(a,c)!=cert::unknown)continue;
                    const j25query::Arm* action=nullptr;
                    for(int j=0;j<portfolioN;++j)
                        if(portfolio[j].a==a&&portfolio[j].c==c){action=&portfolio[j];break;}
                    if(!action)continue;
                    ++j25query::stat.proposed;
                    double branch[2]{};
                    int touched=0;
                    for(int t=0;t<2;++t){
                        const int sign=t?1:-1;
                        const double prob=t?action->probPositive:1.-action->probPositive;
                        GroupOrder after=orient;
                        if constexpr(J25_ORIENTATION>=2){
                            if((sign>0?after.known[c]>>a:after.known[a]>>c)&1u)continue;
                            after.learn(a,c,sign);
                        }
                        for(int j=0;j<portfolioN;++j){
                            auto const& p=portfolio[j];
                            double value=0.;
                            if(p.a==a&&p.c==c){value=t?p.positive:p.negative;}
                            else if(p.prior==cert::unknown&&J25_ORIENTATION>=2){
                                const int learned=after.infer(p.a,p.c);
                                if(learned==cert::unknown||learned==0)value=prob*p.total();
                                else{
                                    ++touched;
                                    const double s=learned>0?p.positive:p.negative;
                                    const double pp=learned>0?p.probPositive:1.-p.probPositive;
                                    // Mode 2 estimates a benefit for a correlated
                                    // restriction, not exact conditional moments.
                                    value=prob*s/max(.1,pp);
                                }
                            }else value=prob*p.total();
                            branch[t]=max(branch[t],value);
                        }
                    }
                    const double val=branch[0]+branch[1]-before;
                    if(val>selected.gain+1.e-12){
                        selected={a,c,val};j25query::stat.interp+=touched!=0;
                    }
                }
                j25query::stat.scored+=portfolioN;
                if(selected.a>=0){
                    ++j25query::stat.chosen;
                    j25query::stat.value+=selected.gain;
                    j25query::stat.changed+=selected.a!=origA||selected.c!=origB;
                    orientation.a=selected.a;orientation.b=selected.c;
                }
            }
            const int a=orientation.a,c=orientation.b;'''
    assert s.count(x)==1;s=s.replace(x,y)
    x='    cert::stats.used=cert::stats.remaining-scale.queries;'
    assert s.count(x)==1
    s=s.replace(x,'''#if J25_TRACE
    if(low) {
        auto z=forest025::j25query::stat;
        std::cerr<<"J25OR "<<z.rounds<<' '<<z.proposed<<' '<<z.chosen<<' '<<z.changed<<' '<<z.interp<<' '<<z.scored<<' '<<z.value<<'\\n';
    }
#endif
'''+x)
    if mode>=3:
        s=s.replace("J25_ORIENTATION>=2","(J25_ORIENTATION%2==0)")
        t=s.index("    static double value(double mt,double mc,double st,double sc,double rc,int s,int t,int prior){")
        w=s.index("\n};",t)
        z=s[t:w]
        z=z.replace("int t,int prior){","int t,int prior,double* pos=nullptr){",1)
        z=z.replace("        double v=0.;","        double v=0.;\n        if(pos)*pos=0.;",1)
        z=z.replace("            v+=z;","            v+=z;if(p>0&&pos)*pos=z*st*sc;",1)
        s=s[:t]+z+s[w:]
        x="struct Memo {int a=-1,b=-1;Set x,y;double v=0.;};"
        assert s.count(x)==1;s=s.replace(x,"struct Memo {int a=-1,b=-1;Set x,y;double v=0.,positive=0.;};")
        x="                auto calc=[&]{return JointGain::value(p.mt,p.mc,p.st,p.sc,p.corr,p.knownX,p.knownY,p.prior);};"
        y="                double positive=0.;auto calc=[&]{return JointGain::value(p.mt,p.mc,p.st,p.sc,p.corr,p.knownX,p.knownY,p.prior,&positive);};"
        assert s.count(x)==1;s=s.replace(x,y)
        x="if(z.a==p.a&&z.b==p.b&&z.x==p.x&&z.y==p.y)gain=z.v;\n                    else{gain=calc();z={p.a,p.b,p.x,p.y,gain};}"
        y="if(z.a==p.a&&z.b==p.b&&z.x==p.x&&z.y==p.y){gain=z.v;positive=z.positive;}\n                    else{gain=calc();z={p.a,p.b,p.x,p.y,gain,positive};}"
        assert s.count(x)==1;s=s.replace(x,y)
        x="plus=JointGain::value(p.mt,p.mc,p.st,p.sc,p.corr,p.knownX,p.knownY,1);"
        assert s.count(x)==1;s=s.replace(x,"plus=positive;")
    return s
