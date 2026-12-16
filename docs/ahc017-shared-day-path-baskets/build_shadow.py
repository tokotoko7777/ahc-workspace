#!/usr/bin/env python3
"""Compare three structural partner generators on frozen trial windows, never commit."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-share-bounds.cpp').read_text()
a='namespace floor17 {\nstruct Floor'
assert s.count(a)==1
s=s.replace(a,(p/'share_shadow.inc').read_text()+'\n'+a)
a='    share17::Live shared(sites.count);'
assert s.count(a)==1
s=s.replace(a,a+'\n    sharetrace17::Run shadow;')
a='''        ++stats.checked;price.guided+=guided;
        if constexpr(AHC017_SHARE)'''
assert s.count(a)==1
s=s.replace(a,'''        ++stats.checked;price.guided+=guided;
        if constexpr(AHC017_SHARE_SHADOW)if(stats.proposals%AHC017_SHARE_SHADOW_RATE==0){
            shadow.observe(r,g,sites,cache,sys,guide,x,load,index,p,stop);
        }
        if constexpr(AHC017_SHARE)''')
a='    const auto& sh=share17::profile;'
assert s.count(a)==1
s=s.replace(a,'''    for(int gen=0;gen<3;++gen){
        const auto& t=sharetrace17::stat.method[gen];std::string key=" trace"+std::to_string(gen);
        std::cerr<<key<<"_sets="<<t.sets<<key<<"_windows="<<t.windows
            <<key<<"_valid="<<t.valid<<key<<"_cut="<<t.cut<<key<<"_one="<<t.one<<key<<"_two="<<t.two
            <<key<<"_joint="<<t.compound<<key<<"_needMulti="<<t.need_multi<<key<<"_beyond2="<<t.more_than_two
            <<key<<"_oneBlocked="<<t.none_to_joint<<key<<"_twoBlocked="<<t.barrier<<key<<"_sameDay="<<t.collocated
            <<key<<"_neg="<<t.negative<<key<<"_pos="<<t.positive<<key<<"_zero="<<t.zero
            <<key<<"_joinProof="<<t.join_helps<<key<<"_synergy="<<t.synergy<<key<<"_conflict="<<t.conflict
            <<key<<"_gain1="<<t.one_sum<<key<<"_gain2="<<t.two_sum<<key<<"_gain4="<<t.joint_sum<<key<<"_gainExtra="<<t.tail_gain;
    }
    std::cerr<<' ';
'''+a)
(p/'engine-share-shadow.cpp').write_text(s)
