#!/usr/bin/env python3
"""Approved seven-case scoring gate: two frozen artificial, then five fixed tapes only."""
from pathlib import Path
import csv,hashlib,json,re,os,subprocess,sys
from exact_score import parse_input,score
from fixed_adapter import parse_tape,full_calendar,adapt
from replay_int import replay
from dual import solve
BASE=Path(__file__).resolve().parents[1]
A=BASE/'data/artificial'
K=BASE/'data/known'
ASSETS=BASE/'data'
V=BASE/'bin/official-vis'
VH='8be0b5885eb0a13bf7114f5d2e0b0f84e62632b312a7fe16a06b2a5c5b02a102'
INDEX={'20-1':(104681,51),'20-2':(83527,27),'21-0':(90511,26),'21-1':(64395,57),'21-2':(65429,30)}
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def js(p,x):
    with p.open('x') as f:json.dump(x,f,indent=2,sort_keys=True);f.write('\n')
def rows(p):
    with p.open() as f:return {r['case']:r for r in csv.DictReader(f)}
def judge(f,o,work,n,expected):
    v=subprocess.run([V,str(f),str(o)],cwd=work,capture_output=True,timeout=15)
    (work/'vis.stdout').write_bytes(v.stdout);(work/'vis.stderr').write_bytes(v.stderr)
    z=re.fullmatch(rb'Score = ([0-9]+)\s*',v.stdout)
    actual=int(z[1]) if z else None
    js(work/'official.json',dict(returncode=v.returncode,score=actual,expected=expected,
       input_sha=sha(f),output_sha=sha(o),judge_sha=sha(V),judge_stdout_sha=sha(work/'vis.stdout'),
       html_sha=sha(work/'vis.html') if (work/'vis.html').is_file() else None))
    assert v.returncode==0 and actual==expected and actual>0,(n,v.returncode,actual,expected)
    print(n,'official=',actual,flush=True)
    return actual
def art_rows(m,k,c):
    H=1000
    z=[list(row)+[0]*(k-len(row)) for row in m]
    assert sum(r[c] for r in z)%19==0
    l=[0]*k;l[c]=19
    z.extend(l[:] for _ in range(H-len(z)))
    return z
def artificial(work):
    originals=json.loads((A/'frozen-synthetic-results.json').read_bytes())
    out=[]
    specs=(('padded_lowD_single','single_spill_and_terminal_same_lot',5,4),
          ('padded_highD_20lanes','all_20_physical_rows',20,0))
    for n,key,k,c in specs:
        d=work/n;d.mkdir()
        x,y=A/(n+'.in'),A/(n+'.out');meta,colors,goals=parse_input(x.read_bytes())
        assert meta[1]==k
        w=art_rows(originals['synthetic_tests'][key]['weights'],k,c)
        r=replay(y.read_text(),w);r.pop('material_events')
        assert r==originals['official_format_for_later'][n]['exact_replay']
        e=score(colors,goals,w,r['pours'],meta[4],19)
        a=judge(x,y,d,n,e['absolute'])
        point=dict(name=n,K=k,H=1000,T=meta[3],D=meta[4],ops=r['ops'],V=r['pours'],match=True,
                   input_sha=sha(x),output_sha=sha(y),score=a,exact_colour=e)
        js(d/'result.json',point);out.append(point)
    js(work/'artificial-gate.json',out)
    return out
def verify_dropped(meta,events,cert):
    live={};n=r=0;discarded=set()
    expected={(tuple(g['lot']),g['u']):g['v'] for g,k in zip(cert['gaps'],cert['kept_bits'],strict=True) if not k}
    for x in meta['events']:
        key=tuple(x['key']);c=key[0];v=x['remaining'];j=x['discard_at']
        assert j not in discarded;discarded.add(j)
        if x['kind']=='gap':
            assert key not in live and events[j]==('discard',c,v)
            assert (key,x['t']) in expected
            live[key]=(x['t'],v);n+=1
        elif x['kind']=='restore':
            u,worth=live.pop(key)
            assert worth==v and expected.pop((key,u))==x['t'] and events[x['pour_at']]==('pour',c,19) and events[j]==('discard',c,19-v)
        else:
            assert x['kind']=='terminal' and key not in live and events[j]==('discard',c,v);r+=1
    assert not expected and not live and n==meta['spills']==meta['reloads'] and r==meta['R']
def known(work):
    cmp=rows(ASSETS/'correspondence.csv');stat=rows(ASSETS/'static17-replay.csv')
    assert set(cmp)==set(stat)==set(INDEX)
    out=[]
    for n,(static,proj) in INDEX.items():
        s=K/n;f=s/'input.txt';t=s/'tape.txt';d=work/n;d.mkdir()
        report=json.loads((s/'verified.json').read_text())
        old=report['predicted']
        assert report['case']['case']==n and {x['status'] for x in report['replays'].values()}=={'capacity'}
        assert sha(f)==old['input_sha256']==cmp[n]['input_sha256']
        assert sha(t)==old['tape_sha256']==cmp[n]['original_tape_sha256']
        assert static==int(stat[n]['absolute_official_score'])==int(cmp[n]['absolute_official_score'])
        assert stat[n]['status']=='official+independent' and int(stat[n]['q'])==19
        m,pal,goal=parse_input(f.read_bytes());_,k,H,T,D=m
        assert (k,T,D)==(int(stat[n]['K']),int(stat[n]['T']),int(stat[n]['D']))
        w,mixed,when,P=parse_tape(t.read_bytes(),m)
        assert len(P)==old['direct'] and len(mixed)==old['mixed']
        p,must,gaps,keep,before,after=full_calendar(mixed,when,20,k,H)
        assert before==old['peak'] and after==20 and len(p.visits)==old['V_mix']
        cert=solve(20,must,gaps,keep)
        assert cert['min_reloads']==proj
        js(d/'retention-dual.json',dict(cert,mandatory=must,unbounded_keep_peak=before))
        raw,b=adapt(mixed,when,P,k,T); (d/'out.txt').write_text(raw)
        js(d/'render.json',b)
        assert b['spills']==proj==b['reloads'] and b['total_pours']==old['V']+proj and b['peak_slots']==after
        r=replay(raw,w);verify_dropped(b,r.pop('material_events'),cert)
        assert r['served']==H and r['pours']==b['total_pours'] and r['ops']==b['total_ops']<=T
        assert r['total_waste_units']==b['total_waste_units'] and r['discards']==2*b['spills']+b['R']
        assert b['C']==old['chunks'] and b['E']==old['full_lots'] and b['terminal_units']==old['rem_units']
        e=score(pal,goal,w,r['pours'],D,19)
        e0=score(pal,goal,w,old['V'],D,19)
        assert e0['colour_E']==e['colour_E'] and e['absolute']-e0['absolute']==proj*D
        js(d/'integer_replay.json',dict(replay=r,exact_score=e,zero_reload_paint_model=e0,
          restore_same_recipe=True))
        a=judge(f,d/'out.txt',d,n,e['absolute'])
        rec=dict(case=n,K=k,T=T,D=D,H=H,Q=19,original_peak=before,actual_peak=after,
          mandatory_peak=max(must),gaps=cert['gap_count'],minimum_reloads=proj,direct=len(P),
          V=r['pours'],static17_V=int(stat[n]['V']),V_without_reloads_model=old['V'],
          ops=r['ops'],margin=T-r['ops'],additional_D=proj*D,
          material=e['materials'],static17_material=int(stat[n]['material']),
          color_E=e['colour_E'],color_points=e['colour_points'],color_rounded=e['colour_rounded'],
          static17_colour_points=stat[n]['colour_error_points'],static17_colour_rounded=int(stat[n]['colour_error_rounded']),
          fixed_tape_model_without_reload=e0['absolute'],absolute=a,static17=static,difference_to_static17=a-static,
          static17_ops=int(stat[n]['O']),whole_recipe_unchanged=True,legal_official_and_integer_bfs=True,
          input_sha=sha(f),tape_sha=sha(t),output_sha=sha(d/'out.txt'))
        js(d/'result.json',rec);out.append(rec)
        print(n,'minimum_reloads',proj,'ops',r['ops'],'same_case_static17',static,'absolute_difference',a-static,flush=True)
    return out
def run():
    assert len(sys.argv)==2
    assert os.environ.get('Q19_FIXED_SCORING_AUTHORIZED')=='artificial2-then-known5' and os.sched_getaffinity(0)=={1}
    assert sha(V)==VH
    w=Path(sys.argv[1]).resolve();w.mkdir(exist_ok=False)
    try:
        art=artificial(w)
        real=known(w)
        js(w/'summary.json',dict(synthetic=art,known=real,official_scored=len(art)+len(real),
           comparison_static17_same_inputs=True,w16_authoring_not_adopted=True,
           new_gen=False,formal_run=False,submission=False,late_candidate_selection=False,
           performance_timing=False))
        with (w/'compare.csv').open('x',newline='') as f:
            writer=csv.DictWriter(f,list(real[0]),lineterminator='\n');writer.writeheader();writer.writerows(real)
    except Exception as e:
        js(w/'STOP_NO_RETRY.json',dict(reason=repr(e),action='preserve; no change or retry'))
        raise
if __name__=='__main__':run()
