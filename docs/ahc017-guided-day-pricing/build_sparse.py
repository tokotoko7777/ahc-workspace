from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'candidate.cpp').read_text()
s=s.replace('#ifndef AHC017_NO_MAIN\nint main()', (p/'sparse_kernel.inc').read_text()+'\n#ifndef AHC017_NO_MAIN\nint main()')
s=s.replace('SearchStats stats;bundle17::Stats bundles;','SearchStats stats;bundle17::Stats bundles;sparse17::Profile ped;')
s=s.replace('const auto sources=choose_sources(xy);','const auto sources=sparse17::balanced(xy);')
s=s.replace('auto candidate=bundle17::search(r,g,sources,start,cutoff,stats,bundles);','auto candidate=sparse17::search(r,g,sources,start,cutoff,stats,ped);')
s=s.replace('<<" bundle_gain="<<bundles.gain<<\'\\n\';','<<" bundle_gain="<<bundles.gain<<" guided="<<ped.guided<<" guided_gain="<<ped.delta_guided<<" gate="<<ped.gate<<\'\\n\';')
(p/'sparse.cpp').write_text(s)
