#!/usr/bin/env python3
"""Prepared, not run without the separately approved fixed-five scope."""
import argparse
import csv
import hashlib
import json
import math
import os
from pathlib import Path
import re
import resource
import signal
import subprocess
import sys

HOME=Path(__file__).resolve().parents[1]
PLAN=HOME/'locks'/'RUN_PLAN.json'
EXPECTED_PLAN='e535911636dfe773b36f4e94967f49eac94c65dbb9563c41c1c631375263f91d'

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def req(yes,what):
    if not yes:raise ValueError(what)

def json_read(path):
    return json.loads(path.read_text())

def save_json(path,d):
    tmp=path.with_suffix(path.suffix+'.partial')
    tmp.write_text(json.dumps(d,indent=2)+'\n')
    tmp.replace(path)

def csv_records(path):
    with path.open(newline='') as f:return {x['case']:x for x in csv.DictReader(f)}

def guard_cpu(n):
    def child():resource.setrlimit(resource.RLIMIT_CPU,(n,n))
    return child

def call(cmd,where,tag,limits,env=None):
    o=where/(tag+'.stdout');e=where/(tag+'.stderr')
    ret=dict(status='unknown',exit_code=None,cpu_cap=limits['cpu_limit_seconds'],wall_cap=limits['wall_kill_seconds'])
    with o.open('xb')as a,e.open('xb')as b:
        try:
            p=subprocess.run(cmd,cwd=where,env=env,stdout=a,stderr=b,check=False,
                             preexec_fn=guard_cpu(limits['cpu_limit_seconds']),timeout=limits['wall_kill_seconds'])
            ret['exit_code']=p.returncode
            ret['status']='ok' if p.returncode==0 else ('resource_cpu_or_signal' if
                p.returncode in (-signal.SIGXCPU,-signal.SIGKILL) else 'child_error')
        except subprocess.TimeoutExpired:ret['status']='child_wall_limit'
        except OSError as x:ret.update(status='launch_error',reason=repr(x))
    ret.update(stdout_sha256=sha(o),stderr_sha256=sha(e))
    save_json(where/(tag+'.status.json'),ret)
    return ret

def score_stdout(path):
    m=re.fullmatch(rb'Score = ([0-9]+)\s*',path.read_bytes())
    req(m is not None,'missing official numeric score')
    return int(m[1])

def fields_equal(a,b):
    labels=('mode','q','K','H','T','D','exclude','total_mask_count','total_recipe_universe_with_pure',
            'all_cost_rounding_certified','selection','masks','tape_groups','unique_complete_tapes')
    w=('queries','pure_answers','pure_shortcut_nodes','pure_exact_zero_bypasses','max_queries_per_target',
       'max_representatives_per_target','assigned_representative_groups_sum','mask_row_assignments')
    return all(a[k]==b[k]for k in labels) and all(a['work'][k]==b['work'][k] for k in w)

def physical(path,k,h,T,D,banned=None):
    lines=path.read_text().splitlines()
    req(len(lines)==h+1 and tuple(map(int,lines[0].split()))==(19,k,h,T,D),'recipe header')
    for row in lines[1:]:
        w,*a=row.split(); b=list(map(int,a))
        if w=='P':
            req(len(b)==1 and 0<=b[0]<k,'bad pure row')
            # B bans mixing only, even an omitted colour may be used here.
        else:
            req(w=='M' and len(b)==k and min(b)>=0 and sum(b)==19 and 2<=sum(v>0 for v in b)<=3,
                'bad mixture')
            if banned is not None:req(not any(b[c] for c in banned),'mixture uses banned colour')

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--enable-known-five',action='store_true')
    for f in ('pool-root','a-official-run','binary','vis','out'):ap.add_argument('--'+f,type=Path,required=True)
    a=ap.parse_args()
    if not a.enable_known_five:ap.error('future explicit fixed-five permission needed; inputs not opened')
    req(sha(PLAN)==EXPECTED_PLAN,'timeouts or order drifted')
    p=json_read(PLAN)
    req(sorted(os.sched_getaffinity(0))==p['cpu_affinity'],'single fixed CPU required')
    pool=a.pool_root.resolve(strict=True)
    old=a.a_official_run.resolve(strict=True)
    binary=a.binary.resolve(strict=True);vis=a.vis.resolve(strict=True);out=a.out.resolve()
    req(not any(t==out or t in out.parents or out in t.parents for t in (pool,old)),
        'output must not replace or be within A or frozen inputs')
    req(sha(binary)==p['solver_binary_sha256'] and sha(vis)==p['official_vis_sha256'],'binary SHA mismatch')
    req(all(sha(pool/name)==d for name,d in p['renderer_artifacts'].items()),'frozen q19 tools')
    companion_source=HOME.parent/'ahc048-q19-palette-exact-implementation'/'src'/'static17_palette.cpp'
    req(sha(companion_source)==p['solver_source_sha256'],'companion C++ source SHA')
    cs=HOME/'locks'/'CASE_LOCK.csv'; ar=HOME/'locks'/'A_OFFICIAL_LOCK.csv'
    req(sha(cs)==p['prior_A_case_correspondence_sha256'] and
        sha(ar)==sha(old/'static17-replay.csv')==p['prior_A_official_csv_sha256'],'A record SHA')
    pins=csv_records(cs);base=csv_records(ar)
    names=[d['case']for d in p['cases']]
    req(list(pins)==list(base)==names,'fixed five case order')
    # Preserve all cases even if the outer process or an early stage must stop.
    out.mkdir(exist_ok=False)
    save_json(out/'plan.json',p)
    state={n:dict(case=n,status='not_run',A_expected=int(pins[n]['absolute_official_score'])) for n in names}
    save_json(out/'state.json',state)
    for item in p['cases']:
        n=item['case'];case=out/n;case.mkdir()
        m=state[n];m['status']='checking_input_and_A';save_json(out/'state.json',state)
        try:
            original=pool/'run-q19'/'measured'/n
            ip=original/'input.txt';rt=original/'tape.txt'
            req(sha(ip)==pins[n]['input_sha256'] and sha(rt)==pins[n]['original_tape_sha256'],'input or original tape differs')
            N,K,H,T,D=map(int,ip.read_text().splitlines()[0].split())
            req((N,K,H)==(20,item['K'],p['H']),'planned case metadata')
            # Already-complete A boards and judging remain immutable and are read back only.
            ref=old/n
            Aoff=score_stdout(ref/'official.stdout');AI=json_read(ref/'integer.stdout')
            req(sha(ref/'pool20.out')==pins[n]['exact_pool20_output_sha256']==base[n]['output_sha256'],'A board SHA')
            req(Aoff==AI['score_math_estimate']==int(pins[n]['absolute_official_score'])==
                 int(base[n]['absolute_official_score']),'A old official and integer mismatch')
            req(AI['H']==H and AI['O']==int(base[n]['O'])<=T and AI['V']==int(base[n]['V']),
                'A old physical attributes')
            m.update(stage='fixed_nearest_modes',input_sha256=sha(ip),A_official=Aoff,
                     A_V=AI['V'],A_O=AI['O'],A_material=int(base[n]['material']),A_colour_rounded=int(base[n]['colour_error_rounded']),
                     A_colour_float=float(base[n]['colour_error_points']),modes={})
            save_json(out/'state.json',state)
            files={}
            for mode in item['order']:
                loc=case/mode;loc.mkdir()
                j=loc/'report.json';at=loc/'A-reconstructed.tape';bt=loc/'B-nearest-material.tape'
                m['modes'][mode]=call([binary,ip,'--report',j,'--oracle',p['solver']['oracle'],'--tape-eval',mode,
                                      '--emit-a',at,'--emit-cost',bt,'--allow-known-development'],
                                     loc,'solver',p['solver'])
                files[mode]=(j,at,bt)
                save_json(out/'state.json',state)
            if not all(r['status']=='ok' for r in m['modes'].values()):
                m.update(status='solver_incomplete',stage='fixed_nearest_modes')
                save_json(case/'case-result.json',m)
                save_json(out/'state.json',state)
                continue
            jp,ap,bp=files[p['solver']['primary']]
            js,as_,bs=files[p['solver']['check']]
            EV=json_read(jp);ES=json_read(js)
            req(EV['tape_eval']==p['solver']['primary'] and ES['tape_eval']==p['solver']['check'],'solver mode echo')
            req(fields_equal(EV,ES),'fixed work mode values differ')
            req(EV['mode']=='masked-kd' and EV['all_cost_rounding_certified'] and
                (EV['q'],EV['K'],EV['H'],EV['T'],EV['D'],EV['exclude'])==(19,K,H,T,D,K-17),
                'comparison not certified under locked arithmetic')
            req(ap.is_file() and as_.is_file() and sha(ap)==sha(as_)==pins[n]['A_static17_tape_sha256'],
                'A reconstructed tape SHA differs; never replace the frozen A')
            req(bp.is_file() and bs.is_file() and sha(bp)==sha(bs),'selected B tapes differ or do not exist')
            A=EV['masks'][EV['selection']['A_fixed_frequency']]
            B=EV['masks'][EV['selection']['material_feasible']]
            req(EV['selection']['material_feasible']>=0 and A['model_feasible'] and B['model_feasible'] and
                A['abs_low']==A['abs_high']==Aoff and B['abs_low']==B['abs_high']<=Aoff,'mask math or feasibility')
            req((A['V'],A['O_at_20'],A['material'])==(AI['V'],AI['O'],int(base[n]['material'])),'A model drifted')
            physical(ap,K,H,T,D,A['banned']);physical(bp,K,H,T,D,B['banned'])
            m.update(stage='B_physical_only',fixed_work_fields_equal=True,mask_total=EV['total_mask_count'],
                exact_group_count=EV['unique_complete_tapes'],A_tape_sha256=sha(ap),B_tape_sha256=sha(bp),
                A_omitted=A['banned'],B_omitted=B['banned'],B_P=B['P'],B_V=B['V'],B_O=B['O_at_20'],
                B_material_model=B['material'],B_colour_rounded_model=B['colour_rounded_low'],B_math_abs=B['abs_low'])
            save_json(out/'state.json',state)
            q=case/'B-physical';q.mkdir();board=q/'pool20.out'
            env=dict(os.environ,AHC048_FIXED_PALETTE_RENDER_CHILD='approved-once',PYTHONDONTWRITEBYTECODE='1')
            rr=call([sys.executable,HOME/'src'/'render_once.py','--pool-root',pool,'--input',ip,
                     '--tape',bp,'--out',board],q,'render',p['renderer'],env=env)
            m['renderer']=rr
            req(rr['status']=='ok' and board.is_file(),'B not physically finished')
            planned=json_read(q/'render.stdout')
            req((planned['q'],planned['V'],planned['ending_q_units'],planned['O'],planned['peak'])==
                (19,B['V'],sum(B['terminal_r']),B['O_at_20'],B['P']),'B renderer differs from model')
            ii=call([pool/'replay_q19_exact',ip,bp,board],q,'integer',p['independent'])
            oo=call([vis,ip,board],q,'official',p['official_vis'])
            m.update(independent=ii,official=oo,board_sha256=sha(board))
            req(ii['status']==oo['status']=='ok','B judging incomplete')
            binjudge=json_read(q/'integer.stdout')
            Boff=score_stdout(q/'official.stdout');E=Boff-1-B['material']
            req((binjudge['H'],binjudge['V'],binjudge['O'],binjudge['ending_q_units'])==
                (H,B['V'],B['O_at_20'],sum(B['terminal_r'])) and
                Boff==binjudge['score_math_estimate']==B['abs_low'] and E==B['colour_rounded_low'],'B replay, material or score mismatch')
            req(sha(ip)==pins[n]['input_sha256'] and sha(ap)==pins[n]['A_static17_tape_sha256'],'fixed input/A mutated')
            req(math.isfinite(binjudge['error_sum']),'nonfinite independent colour error')
            m.update(status='verified_paired',B_official=Boff,official_gain=Aoff-Boff,B_colour_rounded=E,
                     B_colour_float=binjudge['error_sum']*10000,B_turn_margin=T-B['O_at_20'])
        except (OSError,ValueError,KeyError,IndexError,TypeError) as exc:
            m.update(status='incomplete_or_mismatch',failure=repr(exc))
        save_json(case/'case-result.json',m)
        save_json(out/'state.json',state)
    keys=('case','status','stage','failure','A_official','B_official','official_gain','mask_total',
          'A_omitted','B_omitted','A_V','B_V','A_O','B_O','A_material','B_material_model','A_colour_rounded',
          'B_colour_rounded','A_colour_float','B_colour_float','B_turn_margin','input_sha256','A_tape_sha256',
          'B_tape_sha256','board_sha256')
    with (out/'summary.csv').open('x',newline='') as f:
        w=csv.DictWriter(f,keys,extrasaction='ignore');w.writeheader()
        for m in state.values():w.writerow(m)
    return 0 if all(m['status']=='verified_paired' for m in state.values())else 2
if __name__=='__main__':sys.exit(main())
