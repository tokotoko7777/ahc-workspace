from datetime import datetime,timezone
from pathlib import Path
import hashlib,json,sys
root=Path(__file__).resolve().parent.parent
dest=Path(sys.argv[1]);dest.mkdir(parents=True,exist_ok=False)
def record(names):
    return {x:hashlib.sha256((root/x).read_bytes()).hexdigest() for x in names}
r={
 'case_study':'AHC054 v2, never load historical system seeds/cases/scores in this run',
 'frozen_utc':datetime.now(timezone.utc).isoformat(),
 'samples':{'A':44,'B':44,'E':24},
 'cohorts':{'A':'selector-freeze-natural-A-20261217','B':'selector-freeze-natural-B-20261217','E':'selector-freeze-large-20261217'},
 'arms':{'old':'incumbent','prior_more':'prior-more','shadow':'more-none','candidate':'selector-final'},
 'rule_notes':{'ordinary':'relative raw total better by 8% vs old, at least 3% vs both strong comparators', 
               'catastrophic':'no loss > max(300 turns, 52% of that control) across all cases versus every control',
               'stress_strong':'aggregate nonnegative vs both strong comparators; each stress cell-count layer noninferior within 3% vs old',
               'wall':'all official-test-inclusive maximum <1.85s, elapsed measured on CPU8 with shared exclusive booking and case rotation',
               'coverage':'no losing cases pruned, fixed no repeat, same hashed inputs and official plus independent judge'},
 'gate':list('ordinary_old8 ordinary_strong3 ordinary_both drop_one median_and_wins stress_robust stress_strong_nonnegative single_large_loss_zero clock'.split()),
 'sources':record(('more/solver.cpp','more/selector.inc','more/assemble.py','more/gate-final.py','more/prior_splice.cpp','local/incumbent.cpp','basis/route.inc','lattice/replay.inc','local/cohort.py','local/replay-trace.cpp','basis/actual_measure.py')),
 'binaries':record(('build/selector-final','build/incumbent','build/prior-more','build/more-none','build/replay','official/target/release/gen','official/target/release/tester')),
 'compile':{
     'candidate':'g++ -std=gnu++23 more/solver.cpp -o build/selector-final',
     'old':'g++ -std=gnu++23 local/incumbent.cpp -o build/incumbent',
     'prior_more':'g++ -std=gnu++23 -DAHC054_SPLICE_STATS=1 -DAHC054_SPLICE=0 -DAHC054_MATURE=0 -DAHC054_GUARD=0 -DAHC054_EPOCHS=45 -DAHC054_WORK=52 -DAHC054_PLAN_MS=1260 more/prior_splice.cpp -o build/prior-more',
     'shadow':'g++ -std=gnu++23 -DAHC054_BASIS_TRACE -DAHC054_ADD45=0 more/solver.cpp -o build/more-none'},
 'full_source_default_no_extra_flags':True,
 'initial_official_best':879929320642,
 'historical_leader_saharan':2409003089874,
 'historical_matches_opened':False,
}
(dest/'FREEZE.json').write_text(json.dumps(r,indent=2,sort_keys=True)+'\n')
print(hashlib.sha256((dest/'FREEZE.json').read_bytes()).hexdigest())
