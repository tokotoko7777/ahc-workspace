def add(s):
    at=s.index('template<bool SaveComparisons=false>\nvoid valueExchange')
    s=s[:at]+'''struct UnionStat {int opportunities=0,queries=0,reuse=0,certified=0,zero=0,shorter=0,chosen1=0,chosen2=0,chosenBoth=0;};
inline UnionStat unionStat;
'''+s[at:]
    b=s.index('        auto [a,c,s,t,cost,x,y,v,mt,mc,st,sc,cor,pdir]=best;',at)
    e=s.index('        // G=T+C.',b)
    old=s[b:e]
    assert 'const Set A' in old
    new=old.replace('const Set A=','Set A=')+'''
        if((s==1||s==-1)&&pdir==s&&t==cert::unknown&&scale.queries>=2){
            const double estimate=s*(m[a]-m[c]);
            const double first=s*mt;
            double expected=first*(estimate-first);
            Set xx,yy;bool found=false;
            if(first>0&&2*first<estimate){
                const auto& ga=b.group[a];const auto& gc=b.group[c];
                auto consider=[&](Set p,Set q){
                    if(p.cut(x)!=p||q.cut(y)!=q)return;
                    const Set u=group[a].cut(x|p),v=group[c].cut(y|q);
                    if((!u&&!(y|q))||(!v&&!(x|p)))return;
                    if((!p&&q)||(p&&!q)){
                        if(int(bool(p))-int(bool(q))!=s)return;
                    }else if(book.infer(p,q)!=s)return;
                    const double transfer=s*(sumMean(p,model)-sumMean(q,model));
                    const double both=first+transfer;
                    const double est=both*(estimate-both);
                    if(transfer>0&&both<estimate&&est>expected+1.e-12){
                        found=true;expected=est;xx=p;yy=q;
                    }
                };
                for(int i:ga){
                    auto p=Set::one(i);
                    if(x.contains(p))continue;
                    if(s>0)consider(p,{});
                    for(int j:gc)if(!y.contains(Set::one(j)))consider(p,Set::one(j));
                }
                if(s<0)for(int j:gc)if(!y.contains(Set::one(j)))consider({},Set::one(j));
            }
            if(found){
                ++unionStat.opportunities;
                const Set U=group[a].cut(x|xx),V=group[c].cut(y|yy);
                int r=book.infer(U,V);
                if(r==cert::unknown){r=ask(U,V);++unionStat.queries;}
                else ++unionStat.reuse;
                if(r==s){
                    ++unionStat.certified;
                    if constexpr(J25_BUNDLE>=2){
                        auto est=[&](Set l,Set r){
                            const double g=s*(sumMean(group[a],model)-sumMean(group[c],model));
                            const double v=s*(sumMean(l,model)-sumMean(r,model));
                            return v*(g-v);
                        };
                        const double f=est(x,y),g=est(xx,yy),u=est(x|xx,y|yy);
                        if(u>=f&&u>=g){x=x|xx;y=y|yy;++unionStat.chosenBoth;}
                        else if(g>f){x=xx;y=yy;++unionStat.chosen2;}
                        else ++unionStat.chosen1;
                    }else{x=x|xx;y=y|yy;++unionStat.chosenBoth;}
                    t=s;
                }else if(r==0){
                    // Both singles strictly improve; they have equal true gain.
                    ++unionStat.zero;t=s;
                }else if constexpr(J25_BUNDLE>=2){
                    const int compare=book.infer(x|yy,xx|y);
                    if(compare==s){x=xx;y=yy;++unionStat.shorter;}
                }
                A=group[a].cut(x);B=group[c].cut(y);
                if(t==cert::unknown)t=book.infer(A,B);
            }
        }
'''
    s=s[:b]+new+s[e:]
    x='    cert::stats.used=cert::stats.remaining-scale.queries;'
    assert s.count(x)==1
    s=s.replace(x,'''#if J25_TRACE
    if(low) {
        auto z=forest025::unionStat;
        std::cerr<<"J25UNION "<<z.opportunities<<' '<<z.queries<<' '<<z.reuse<<' '<<z.certified<<' '<<z.zero<<' '<<z.shorter<<' '<<z.chosen1<<' '<<z.chosen2<<' '<<z.chosenBoth<<'\\n';
    }
#endif
'''+x)
    return s
