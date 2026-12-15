from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'frozen.cpp').read_text()
s=s.replace('#ifndef AHC017_NO_MAIN\nint main()', (p/'screen.inc').read_text()+'\n'+(p/'eligibility.inc').read_text()+'\n'+(p/'floor.inc').read_text()+'\n#ifndef AHC017_NO_MAIN\nint main()')
s=s.replace('const auto end=begin+std::chrono::milliseconds(AHC017_TOTAL_MS);',
            'const auto end=begin+std::chrono::milliseconds(AHC017_FIXED_PROPOSALS?12000:AHC017_TOTAL_MS);')
s=s.replace('SearchStats stats;bundle17::Stats bundles;sparse17::Profile ped;',
            'SearchStats stats;bundle17::Stats bundles;sparse17::Profile ped;cut_screen17::Profile screen;eligibility17::More eligibility;')
s=s.replace('auto candidate=sparse17::search(r,g,sources,start,cutoff,stats,ped);',
            'auto candidate=AHC017_USE_FLOOR?floor17::search(r,g,sources,start,cutoff,stats,ped,screen,eligibility):AHC017_ELIGIBILITY_PLAN?eligibility17::search(r,g,sources,start,cutoff,stats,ped,screen,eligibility):cut_screen17::search(r,g,sources,start,cutoff,stats,ped,screen);')
s=s.replace('<<" gate="<<ped.gate<<\'\\n\';',
            '''<<" gate="<<ped.gate<<" early="<<screen.early<<" prefix="<<screen.exact_prefix<<" checked_bounds="<<screen.bound_parts
             <<" hits="<<screen.hits<<" misses="<<screen.misses<<" bridge="<<screen.bridge<<" replayed="<<screen.verified
             <<" components="<<screen.plain_parts<<" skips0="<<screen.used_shortcut<<" complete="<<screen.complete<<'\\n';''')
s=s.replace('<<" complete="<<screen.complete', '''<<" complete="<<screen.complete
             <<" build_ns="<<screen.build_ns<<" cheap_ns="<<screen.cheap_ns<<" bound_ns="<<screen.bound_ns
             <<" refit_ns="<<screen.refit_ns<<" ehit="<<eligibility.hit<<" emiss="<<eligibility.miss
             <<" joint="<<eligibility.props''')
(p/'candidate.cpp').write_text(s)
