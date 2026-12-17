def alter(base):
    def f(old,new):
        nonlocal base
        assert base.count(old)==1,old
        base=base.replace(old,new)
    f('std::vector<int> score,slot,alive;', 'std::vector<int> score,alive;\n    std::vector<int> touched(n*2,-1),overlap(n*2);')
    f('score.reserve(n*2);slot.reserve(n*2);alive.reserve(n*2);','score.reserve(n*2);alive.reserve(n*2);')
    f('score.push_back(val);slot.push_back(int(alive.size())-1);','score.push_back(val);')
    f('mode<(Policy<2?2:1)','mode<(Policy<2||Policy==4?2:1)')
    f('if constexpr(Policy<2){','if constexpr(Policy<2||Policy==4){')
    f('int pos=-1,best=-1;','int pos=-1,best=std::numeric_limits<int>::min();')
    f('for(int id:incident[x])score[id]+=delta;', '''for(int id:incident[x]){
                    score[id]+=delta;
                    // Charge only newly repeated *pairs*. Overlap k contributes
                    // k(k-1)/2; changing one covered city revises just its row.
                    if constexpr(Policy==4){
                        if(touched[id]!=stats.queried)touched[id]=stats.queried,overlap[id]=0;
                        score[id]-=96*overlap[id]++;
                    }
                }''')
    f('const bool use=!IR_SCOPE||2*near_queryable>=model.n;', '''const bool use=!IR_SCOPE||2*near_queryable>=model.n||
            (IQ_SCOPE==1&&model.m>=64&&model.limit>=7)||
            (IQ_SCOPE==2&&model.limit>=7);''')
    f('std::cerr<<"IRSCOPE "<<near_queryable<<\' \'<<use<<\'\\n\';', '''std::cerr<<"IRSCOPE "<<near_queryable<<' '<<(2*near_queryable>=model.n)<<'\\n';''')
    f('if constexpr(IQ_PRESSURE==3)return std::min(256,room*4/5);','''if constexpr(IQ_PRESSURE==3)return std::min(256,room*4/5);
    if constexpr(IQ_PRESSURE==4){
        // If almost all remaining work is in large groups, retain enough
        // late questions for their internal edges.
        int unresolved=0;
        for(int s:m.sizes)if(s>m.limit)unresolved+=s;
        const int reserve=(unresolved+m.limit-2)/(m.limit-1);
        return std::min(240,std::max(0,room-std::max(reserve,room/5)));
    }''')
    return base
