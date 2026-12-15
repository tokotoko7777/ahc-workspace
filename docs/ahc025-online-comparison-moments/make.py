#!/usr/bin/env python3
from pathlib import Path
here=Path(__file__).parent
s=(here/'incumbent.cpp').read_text()
def add(old,new):
    global s
    assert s.count(old)==1,old
    s=s.replace(old,new)
add('struct Scale {', '''
#ifndef AHC025_ONLINE
#define AHC025_ONLINE 1
#endif
#ifndef AHC025_DIRECT
#define AHC025_DIRECT 0
#endif
#ifndef AHC025_NOISE
#define AHC025_NOISE .018
#endif
#ifndef AHC025_SEARCH_MORE
#define AHC025_SEARCH_MORE 0
#endif
'''+(here/'moments.inc').read_text()+'''
struct Scale {
    Moments* model=nullptr;''')
add('        if(memory)memory->remember(cert::Set::from(a),cert::Set::from(b),result);','''
        if(memory){
            auto l=cert::Set::from(a),r=cert::Set::from(b);
            if(model){
                auto c=l<r?cert::Edge{l,r}:cert::Edge{r,l};
                if(!memory->exact.contains(c))model->observe(l,r,result);
            }
            memory->remember(l,r,result);
        }
''')
add('const int length=mode==1?3:5;', 'const int length=mode==1?3:5+AHC025_SEARCH_MORE;')
add('for(int k=0;k<9;++k){','for(int k=0;k<9+AHC025_SEARCH_MORE;++k){')
add('void run(Balancer& b,Scale& scale,Book& book,mt19937& rng,cert::Clock::time_point stop){',
    (here/'direct.inc').read_text()+'''
void run(Balancer& b,Scale& scale,Book& book,mt19937& rng,cert::Clock::time_point stop){
    int refreshed=-1;
    auto sync=[&](){
        if(!scale.model||refreshed==scale.model->updates)return;
        refreshed=scale.model->updates;
        for(int i=0;i<b.n;++i)b.w[i]=max(.0001,scale.model->mean[i]);
        fill(b.load.begin(),b.load.end(),0.);
        for(int i=0;i<b.n;++i)b.load[b.where[i]]+=b.w[i];
    };
''')
add('    const int maxit=scale.queries*4+20;','    const int maxit=scale.queries*(4+AHC025_SEARCH_MORE)+20;')
add('        int a=rng()%b.d,c=rng()%b.d;\n','        sync();\n        int a=rng()%b.d,c=rng()%b.d;\n')
add('        const double target=abs(b.load[a]-b.load[c])*.5+mag;',
    '''        sync();
        const double target=scale.model ?
            max(.0,b.load[a]-b.load[c])*.5+mag*max(.08,1./sqrt(1.+scale.model->updates/24.)):
            abs(b.load[a]-b.load[c])*.5+mag;''')
add('        const int k=exact_along(path,all,1,ask,allowance,preferred,metrics.midqueries,metrics.comparison);\n        if(!k){++m.fail;continue;}', '''
        Partition chosen{};
        if constexpr(AHC025_DIRECT>0){
            if(it%AHC025_DIRECT!=AHC025_DIRECT-1 || AHC025_DIRECT==1){
                auto extra=(it%3==1)?stairs(b,a,c,u,target,rng,3):compound(b,a,c,u,target,rng);
                const int try_queries=min(scale.queries,3);
                if(!propose_direct(b,a,c,path,extra,u,all,target,book,ask,try_queries,chosen)){
                    ++m.fail;continue;
                }
            }
        }
        if(!chosen.a){
            const int k=exact_along(path,all,1,ask,allowance,preferred,metrics.midqueries,metrics.comparison);
            if(!k){++m.fail;continue;}
            chosen=path[k];
        }''')
add('u.cut(path[k].a),y=path[k].a.cut(u)', 'u.cut(chosen.a),y=chosen.a.cut(u)')
add('const Set dest=path[k].a,other=all.cut(dest);\n        double dt=path[k].transfer;', 'const Set dest=chosen.a,other=all.cut(dest);\n        double dt=chosen.transfer;')
add('    Scale scale{q};','    Scale scale{nullptr,q};')
add('        if(q>=AHC025_CHAIN_MIN_RATIO*n)chain025::run(b,scale,book,rng,stop);',
    '''        if constexpr(AHC025_ONLINE){
          std::unique_ptr<Moments> model=std::make_unique<Moments>(b.w,ordered,d,AHC025_NOISE);
          scale.model=model.get();
          chain025::run(b,scale,book,rng,stop);
          scale.model=nullptr;
        }else chain025::run(b,scale,book,rng,stop);''')
(here/'candidate.cpp').write_text(s)
