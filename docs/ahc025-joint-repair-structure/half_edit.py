def add(s):
    at=s.index('template<bool SaveComparisons=false>\nvoid valueExchange')
    s=s[:at]+'''struct HalfStat {int asks=0,infer=0,ok=0,over=0,step=0,alternatives=0;};
inline HalfStat halfStat;
'''+s[at:]
    b=s.index('        auto [a,c,s,t,cost,x,y,v,mt,mc,st,sc,cor,pdir]=best;',at)
    e=s.index('        // G=T+C.',b)
    old=s[b:e]
    assert 'const Set A' in old
    new=old.replace('const Set A=','Set A=')+'''
        if((s==1||s==-1)&&t==cert::unknown&&pdir==s&&scale.queries>=2){
            // Known direction and known positive transfer. The comparison of
            // complete resulting bags tests (oldA-oldB)-2*transfer. If its
            // sign still agrees, the ordinary residual has that sign too.
            const Set L=A|y,R=B|x;
            const int knownPost=book.infer(L,R);
            const double meanPost=(m[a]-m[c])-2*mt;
            Set otherX,otherY;
            bool other=false;
            double score=INFINITY;
            if(knownPost==cert::unknown&&s*meanPost>=0.||knownPost==-s){
                auto alternatives=[&](Set xx,Set yy,int order){
                    if(order!=s)return; // old magnitude strictly larger.
                    const int st=(!xx||!yy)?int(bool(xx))-int(bool(yy)):book.infer(xx,yy);
                    if(st!=s)return;
                    const Set aa=group[a].cut(xx),bb=group[c].cut(yy);
                    if((!aa&&!yy)||(!bb&&!xx))return;
                    const double transfer=sumMean(xx,model)-sumMean(yy,model);
                    const double v=abs((m[a]-m[c])-2*transfer);
                    if(v<score){score=v;otherX=xx;otherY=yy;other=true;}
                    ++halfStat.alternatives;
                };
                if(x.size()==1){
                    const int i=x.items()[0];
                    for(int j:b.group[a])if(i!=j){
                        const Set xx=Set::one(j);
                        alternatives(xx,y,book.infer(x,xx));
                    }
                    if(y)alternatives({},y,1);
                }
                if(y.size()==1){
                    const int i=y.items()[0];
                    for(int j:b.group[c])if(i!=j){
                        const Set yy=Set::one(j);
                        alternatives(x,yy,book.infer(yy,y));
                    }
                    if(x)alternatives(x,{},-1);
                }
                if constexpr(J25_HALF>=3){
                    x.each([&](int i){
                        const Set oo=Set::one(i),base=x.cut(oo);
                        if(x.size()>=2)alternatives(base,y,1);
                        if(x.size()>=2)for(int j:b.group[a]){
                            const Set u=Set::one(j);
                            if(!x.contains(u))alternatives(base|u,y,book.infer(oo,u));
                        }
                    });
                    y.each([&](int i){
                        const Set oo=Set::one(i),base=y.cut(oo);
                        if(y.size()>=2)alternatives(x,base,-1);
                        if(y.size()>=2)for(int j:b.group[c]){
                            const Set u=Set::one(j);
                            if(!y.contains(u))alternatives(x,base|u,book.infer(u,oo));
                        }
                    });
                    if(s>0&&y.size()<2)for(int j:b.group[c]){
                        const Set u=Set::one(j);
                        if(!y.contains(u))alternatives(x,y|u,1);
                    }
                    if(s<0&&x.size()<2)for(int j:b.group[a]){
                        const Set u=Set::one(j);
                        if(!x.contains(u))alternatives(x|u,y,-1);
                    }
                }
            }
            if(knownPost==0||knownPost==s||knownPost==-s&&other&&J25_HALF>=2||
               knownPost==cert::unknown&&s*meanPost>=0.&&other){
                int p=knownPost;
                if(p==cert::unknown){p=ask(L,R);++halfStat.asks;}
                else ++halfStat.infer;
                if(p==0||p==s){t=s;++halfStat.ok;}
                else{
                    ++halfStat.over;
                    if constexpr(J25_HALF>=2)if(other){
                        x=otherX;y=otherY;
                        A=group[a].cut(x);B=group[c].cut(y);
                        t=book.infer(A,B);
                        ++halfStat.step;
                    }
                }
            }
        }
'''
    s=s[:b]+new+s[e:]
    x='    cert::stats.used=cert::stats.remaining-scale.queries;'
    assert s.count(x)==1
    s=s.replace(x,'''#if J25_TRACE
    if(low) {
        auto z=forest025::halfStat;
        std::cerr<<"J25HALF "<<z.asks<<' '<<z.infer<<' '<<z.ok<<' '<<z.over<<' '<<z.step<<' '<<z.alternatives<<'\\n';
    }
#endif
'''+x)
    return s
