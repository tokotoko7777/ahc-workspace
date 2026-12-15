from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'incumbent.cpp').read_text()
s=s.replace('#ifndef AHC017_NO_MAIN\nint main()', (p/'bundle.inc').read_text()+'\n#ifndef AHC017_NO_MAIN\nint main()')
s=s.replace('SearchStats stats;','SearchStats stats;bundle17::Stats bundles;')
s=s.replace('auto candidate=run_exact(r,g,sources,start,cutoff,stats);','auto candidate=bundle17::search(r,g,sources,start,cutoff,stats,bundles);')
s=s.replace('#define AHC017_TOTAL_MS 2650','#define AHC017_TOTAL_MS 3700')
s=s.replace('<<" add_only="<<stats.update.add_only<<" invalid="<<stats.update.invalid<<" pops="<<stats.update.pops<<\'\\n\';',
 '''<<" add_only="<<stats.update.add_only<<" invalid="<<stats.update.invalid<<" pops="<<stats.update.pops
             <<" bundle_tests="<<bundles.multiple<<" bundle_accept="<<bundles.compensated<<" priced="<<bundles.priced
             <<" bundle_gain="<<bundles.gain<<'\\n';''')
(p/'candidate.cpp').write_text(s)
