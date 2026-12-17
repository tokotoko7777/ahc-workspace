#!/usr/bin/env python3
"""Freeze names and SHA only. Never executes a solver, does not access historical solver output."""
import hashlib,json,sys
from pathlib import Path
sources={
 'candidate_src':['run/k5_live_pilot.cpp','3d4b8fcac6c8722643e51f2bd155e3c1524edea9711ef5cd01fcd226dcffe589'],
 'candidate_bin':['bin/k5_live_pilot','deb17cb4dd902e1ba7965cdc24775c2c6796af1b972dc9baf1acc8064b362767'],
 'reference_src':['run/k4_dual.cpp','e39da82cea2b404ab79592d81e0d5c6ee0d35f91cc26f70e4f2a8ab27e628ef6'],
 'reference_bin':['bin/k4_dual','f1f25b9f59813bc78071fe48b629aceb07a8697a348fa5619225602161173c6f'],
 'reference_ledger':['run/k4-dual-formal-2000/audit-cases.csv','422ce2d9d8a188fb0edbf9d17185a417a426f9df1948c133e817da230272e816'],
 'reference_audit':['run/k4-dual-formal-2000/audit.json','323b7bd3b8e3f696f3cf581fca482a2394317b5101e1bb1aa9543f7f731da0d0'],
 'reference_readback':['run/k4-dual-formal-2000/readback.json','567e33759fe1e43bdbad152aff721e6ae227554a07f3ddec251bc72024ee04a9'],
 'reference_manifest':['run/render-formal/archive/inputs','c4064cc9e3d27cf176f1b3d14ab610a9c4834b51d0998b76858738c479c8447d'],
 'reference_seeds':['run/render-formal/archive/seeds','e93b5367e87f49c8fe325dbeb0f8daa331d23481c1eb533ff032c7978e39ae04'],
 'reference_history':['run/render-formal/archive/scores','94707ef0dc8cdf6d2fac510234b75854a6f5b1aff78687d4210d00d9a23ab715'],
 'reference_ranks':['run/render-formal/archive/ranks','f508689778e04cca6609c574c666ef7087a53449580666b782b72afe030a81ac'],
 'gen':['official/tools/target/release/gen','03927425e622bff5aec80ce24f05f2070c7e9b8a1d0477ac5ba63f3b80894c72'],
 'vis':['official/tools/target/release/vis','8be0b5885eb0a13bf7114f5d2e0b0f84e62632b312a7fe16a06b2a5c5b02a102'],
 'small_independent':['run/k5-smallind/summary.json','fca659c4f2b111a87cfdd61528bff5187cdf86422a4a4ed19f1a8f2003da5dce'],
 'small_independent_manifest':['stage/k5-smallind-frozen.sha256','d6037dd4eab5640a820e3a35d9fd0de2612bf22863778aae1fd642bf01624e8e'],
}
w={}
for k,(name,expected) in sources.items():
    p=Path(name)
    with p.open('rb') as f: actual=hashlib.file_digest(f,'sha256').hexdigest()
    assert actual==expected, (k,actual,expected)
    w[k]=dict(file=name,sha256=actual)
d=dict(assets=w,candidate_cli=['k5-portfolio','0'],comparator_ledger_column='new_abs_valid',comparator_src_rank_eq=111,
       reference_absolute=331257692,reference_relative=238689615455,public_original_leader=['montplusa',1129730769846],
       ordered_inputs_sha='3d91fa81c7754e84a9be15f1eadae75f1d60ee32d28bc4d9ac50bf1a3dc97408',expected_n=2000,
       historic_rows=1205,eligible_K=5,eligible_min_T=14005,eligible_formal_count_metadata_only=56,
       meta_only_no_new_official_output=True,final_independent_not_yet_passed=True,needs_parent_clearance=True,
       official_run_started=False,official_rank_updated=False)
print(json.dumps(d,indent=2,sort_keys=True))
