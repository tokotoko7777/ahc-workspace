from pathlib import Path
s=Path('rival-share.cpp').read_text()
s='''#ifndef CACHE_BOUNDARY
#define CACHE_BOUNDARY 1
#endif
#ifndef CACHE_TOP
#define CACHE_TOP 1
#endif
#ifndef DEEP_HORIZON
#define DEEP_HORIZON 0
#endif
#ifndef DEEP_START
#define DEEP_START 66
#endif
'''+s
def sub(a,b):
    global s
    assert s.count(a)==1,(a,s.count(a))
    s=s.replace(a,b)
sub('    std::array<Mask,100> same_value{};', '    std::array<Mask,100> same_value{},strictly_higher{};')
sub('        for(int i=0;i<100;){\n            int j=i;Mask equal=0;',
    '        Mask prefix=0;\n        for(int i=0;i<100;){\n            int j=i;Mask equal=0;')
sub('            for(;i<j;++i)same_value[ids[i]]=equal;',
    '            for(;i<j;++i){same_value[ids[i]]=equal;strictly_higher[ids[i]]=prefix;}\n            prefix|=equal;')
sub('''                         const std::array<Mask,5>& cats)const{''',
    '''                         const std::array<Mask,5>& cats,const std::array<int8_t,4>* hint=nullptr,
                         std::array<int8_t,4>* ret=nullptr,long long* top_hit=nullptr)const{''')
sub('''            if(i<4){
                int winner=-1,vmax=-1;
                for(Mask group:value_groups)if(Mask here=group&cats[i]){''',
    '''            if(i<4){
                int winner=-1,vmax=-1;
                if constexpr(CACHE_TOP)if(hint){
                    const int z=(*hint)[i];
                    if(z>=0&&(same_value[z]&cats[i])&&!(strictly_higher[z]&cats[i])){
                        winner=z;vmax=V[z];++*top_hit;
                    }
                }
                if(winner<0)for(Mask group:value_groups)if(Mask here=group&cats[i]){''')
sub('''                wv=vmax*w[i];ties&=same_value[winner];''',
    '''                assert(winner>=0);
                if constexpr(CACHE_TOP)if(ret)(*ret)[i]=winner;
                wv=vmax*w[i];ties&=same_value[winner];''')
sub('''        Mask conn=0;
        RivalGeometry key{};
        Greedy response{};
        int epoch=0;''',
    '''        Mask conn=0,contour=0;
        RivalGeometry key{};
        Greedy response{};
        std::array<int8_t,4> top{{-1,-1,-1,-1}};
        int epoch=0;''')
sub('''    long long rival_asks=0,rival_avoided_trace=0,rival_avoided_bfs=0,rival_populated=0;''',
    '''    long long rival_asks=0,rival_avoided_trace=0,rival_avoided_bfs=0,rival_populated=0,top_hits=0;
    long long short_work=0,deep_work=0,deep_paths=0;''')
sub('''        Mask cc;
        if(match&&conn_saved(b,p,saved.conn)){cc=saved.conn;++rival_avoided_bfs;}
        else cc=connected(b,p);
        Mask valid=(cc|grow(cc))&all&(~b.occupied|bit(b.piece[p]));
        const auto key=see_rival(b,p,valid);
        if(match&&saved.key==key){++rival_avoided_trace;return saved.response;}
        Greedy fresh=opponent_for(p,model,r1,r2,noise,valid,key.categories());
        if(!match){
            saved={cc,key,fresh,epoch};
            ++rival_populated;
        }''',
    '''        Mask cc,contour;
        if constexpr(CACHE_BOUNDARY){
            const Mask own=b.mine[p];
            if(match&&(saved.conn&bit(b.piece[p]))&&!(saved.conn&~own)&&!(saved.contour&own)){
                cc=saved.conn;contour=saved.contour;++rival_avoided_bfs;
            }else{
                cc=connected(b,p);contour=grow(cc)&all&~cc;
            }
        }else{
            if(match&&conn_saved(b,p,saved.conn)){cc=saved.conn;++rival_avoided_bfs;}
            else cc=connected(b,p);
            contour=grow(cc)&all&~cc;
        }
        const Mask valid=(cc|contour)&(~b.occupied|bit(b.piece[p]));
        const auto key=see_rival(b,p,valid);
        if(match&&saved.key==key){++rival_avoided_trace;return saved.response;}
        std::array<int8_t,4> values{{-1,-1,-1,-1}};
        Greedy fresh=opponent_for(p,model,r1,r2,noise,valid,key.categories(),
                                 match?&saved.top:nullptr,!match?&values:nullptr,&top_hits);
        if(!match){
            saved={cc,contour,key,fresh,values,epoch};
            ++rival_populated;
        }''')
sub('''        std::array<Frame,12> frame;''','''        std::array<Frame,20> frame;''')
sub('''        [[maybe_unused]] std::array<std::array<RivalFrame,8>,12> frames;''',
    '''        [[maybe_unused]] std::array<std::array<RivalFrame,8>,20> frames;''')
sub('''        const int end_work=std::min(work+EXTRA_FINAL+(M>2?APPEND_WINDOW:0),256);''',
    '''        // Retain short-run candidate elimination exactly. If enabled, use
        // the same budgeted visit count for deeper paired comparisons once
        // only the finalist lane remains. Short and deep contributions are
        // compared pairwise at the same depth before their means are mixed.
        const int plain_end=std::min(work+EXTRA_FINAL+(M>2?APPEND_WINDOW:0),256);
        const int pivot=std::max(work*3/4,DEEP_START);
        const int h2=(DEEP_HORIZON&&M>2&&mode>1&&pivot<plain_end)?
                       std::max(horizon,std::min(T-t,DEEP_HORIZON)):horizon;
        const int end_work=h2>horizon?pivot+std::max(1,(plain_end-pivot)*horizon/h2):plain_end;''')
sub('''            auto c=scenario(rng,horizon);''','''            const int h=sample>=pivot?h2:horizon;
            if(h>horizon)++deep_paths;
            auto c=scenario(rng,h);''')
sub('''                evolve(b,actions);++visited;
                const double noise''',
    '''                evolve(b,actions);++visited;
                (h>horizon?deep_work:short_work)+=h;
                const double noise''')
sub('''                for(int d=1;d<horizon;++d){''','''                for(int d=1;d<h;++d){''')
sub('''                            if(BELIEF_MODE>=2&&d+1<horizon)''','''                            if(BELIEF_MODE>=2&&d+1<h)''')
sub('''                    if(d==horizon/2)integral=compact_value(b,scale);''','''                    if(d==h/2)integral=compact_value(b,scale);''')
sub('''                double tail=ACCESS_LEAF?frontier_value(b,scale,t+horizon):compact_value(b,scale);''',
    '''                double tail=ACCESS_LEAF?frontier_value(b,scale,t+h):compact_value(b,scale);''')
sub('''                double r=horizon>2?.82*tail+.18*integral:tail;''','''                double r=h>2?.82*tail+.18*integral:tail;''')
sub("    if(trace)std::cerr<<\"Bridge \"<<p.rival_asks<<' '<<p.rival_avoided_trace<<' '<<p.rival_avoided_bfs<<' '<<p.rival_populated<<'\\n';",
    "    if(trace)std::cerr<<\"Bridge \"<<p.rival_asks<<' '<<p.rival_avoided_trace<<' '<<p.rival_avoided_bfs<<' '<<p.rival_populated<<' '<<p.top_hits<<' '<<p.short_work<<' '<<p.deep_work<<' '<<p.deep_paths<<'\\n';")
Path('rival-cache-v2.cpp').write_text(s)
