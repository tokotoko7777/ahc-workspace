from pathlib import Path
s=Path('gibbs.cpp').read_text()
a='''    long long gibbs_moves=0,gibbs_cut_count=0,gibbs_aliases=0;'''
b=a+'''
    double gibbs_shadow_checksum=0.;'''
assert s.count(a)==1
s=s.replace(a,b,1)
a='''            if constexpr(GIBBS!=0)if(M>2&&!fresh){
                const int axis=int(uniform()*4);'''
b='''            if constexpr(GIBBS!=0)if(M>2&&!fresh){
                const auto seed_before=seed;
                const int axis=int(uniform()*4);'''
assert s.count(a)==1
s=s.replace(a,b,1)
a='''                relocated[i]=y;
                continue;
            }
            for(int k=0;k<5;++k){'''
b='''                if constexpr(GIBBS==2){
                    gibbs_shadow_checksum+=y[axis]+logs[i];
                    // In shadow we compute the update, keep its diagnostic
                    // checksum, but use exactly the old RNG/model thereafter.
                    seed=seed_before;
                    y=x;
                }else{
                    relocated[i]=y;
                    continue;
                }
            }
            for(int k=0;k<5;++k){'''
assert s.count(a)==1
s=s.replace(a,b,1)
a="<<p.gibbs_aliases<<' '<<p.adapt_rounds<<'\\n';"
b="<<p.gibbs_aliases<<' '<<p.adapt_rounds<<' '<<p.gibbs_shadow_checksum<<'\\n';"
assert s.count(a)==1
s=s.replace(a,b,1)
Path('gibbs-shadow.cpp').write_text(s)
