"""No rerun: splice two V13 tapes per previously measured dev3 case."""
from pathlib import Path
import csv,fcntl,hashlib,json,os,re,subprocess,time
from replay import replay
D=Path('run/dev3');S=Path('run/v13-phase-stock-equal-old8');R=Path('run/v15-separator-splice-old8')
P=Path('stage/ahc023-v15-separator-splice-protocol/SHA256SUMS');B=Path('run/profile-separator-tape-splices')
V=Path('run/native/exact-target/release/vis').resolve();L=Path('../ahc-research-recovery-20261217/benchmark.lock')
H=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
assert os.sched_getaffinity(0)=={8}
I=json.loads((D/'manifest.json').read_text())[:8]
assert [x['file'] for x in I]==[f'{i:04d}' for i in range(8)]
R.mkdir(exist_ok=True)
reused_frozen_payloads=[]
o=[]
with L.open('rb') as lock:
    st=os.fstat(lock.fileno());assert (st.st_dev,st.st_ino)==(65040,1222241)
    for x in I:
        name=x['file'];p=(D/(name+'.txt')).resolve();raw=p.read_bytes()
        bases=[];tapes=[]
        for rep in range(2):
            q=S/name/f'{rep}-1';tape=(q/'out.txt').resolve();b=json.loads((q/'RESULT.json').read_text())
            assert b['role']==1 and b['rep']==rep and b['input_sha']==x['input_sha']==H(p) and b['out_sha256']==H(tape)
            assert replay(raw,tape.read_bytes())[0]==b['score']
            bases.append(b);tapes.append(tape)
        final=(R/name).resolve()
        preexisting=final.exists()
        if preexisting:
            assert all((final/x).is_file() for x in ('stderr.txt','projection.txt','strict.txt','repair.txt','combined.txt'))
            reused_frozen_payloads.append(name)
        else:final.mkdir()
        fcntl.flock(lock,fcntl.LOCK_EX)
        try:
            if not preexisting:
                run=subprocess.run([B,*tapes,final],input=raw,capture_output=True,check=True,timeout=14)
                (final/'stderr.txt').write_bytes(run.stderr)
            saved=(final/'stderr.txt').read_bytes()
            profile={k.decode():int(d) for k,d in re.findall(rb'([a-z0-9_]+)=(-?\d+)',saved)}
            assert [profile['old0']*25,profile['old1']*25]==[b['score'] for b in bases]
            score={};sha={}
            for label in ('projection','strict','repair','combined'):
                answer=final/(label+'.txt');sc,*_=replay(raw,answer.read_bytes())
                judged=subprocess.run([V,p,answer],cwd=final,capture_output=True,check=True,timeout=8)
                assert judged.stdout==f'Score = {sc}\n'.encode()
                score[label]=sc;sha[label]=H(answer)
        finally:fcntl.flock(lock,fcntl.LOCK_UN)
        orig=max(x['score'] for x in bases)
        assert score['projection']==max(profile['projection0'],profile['projection1'])*25>=orig
        assert [score[k] for k in ('strict','repair','combined')]==[25*profile[k] for k in ('strict','repair','combined')]
        assert orig<=score['projection']<=score['strict']<=score['repair']<=score['combined']
        rec=dict(file=name,d=x['d'],input_sha=x['input_sha'],old_better_score=orig,old_tape0_sha=bases[0]['out_sha256'],old_tape1_sha=bases[1]['out_sha256'],
          **{f'official_score_{k}':v for k,v in score.items()},**{f'tape_sha_{k}':v for k,v in sha.items()},**profile)
        (final/'RESULT.json').write_text(json.dumps(rec,indent=2,sort_keys=True)+'\n');o.append(rec)
        print(name,x['d'],profile['regions'],[score[k]-orig for k in ('projection','strict','repair','combined')],flush=True);time.sleep(.05)
with Path('pub/v15-separator-splice-old8.csv').open('x',newline='') as h:
    writer=csv.DictWriter(h,list(o[0]),lineterminator='\n');writer.writeheader();writer.writerows(o)
orig=sum(x['old_better_score'] for x in o);report={}
for stage in ('projection','strict','repair','combined'):
    d=[x[f'official_score_{stage}']-x['old_better_score'] for x in o]
    report[stage]=dict(score=orig+sum(d),gain=sum(d),max=max(d),percent=100*sum(d)/orig,improved=sum(v>0 for v in d),deltas=d)
report.update(original_max=orig,unchanged_baselines=True,valid_official_independent=len(o)*4,unused_or_formal=False,
              opportunity_only_no_runtime_score=True,parser_fix_reused_existing_outputs=reused_frozen_payloads,case_regions=sum(x['regions'] for x in o),strict_trials=sum(x['strict_checks'] for x in o),
              repaired_trials=sum(x['repair_checks'] for x in o),successful_greedy_followups=sum(x['further_splices'] for x in o),
              source=H(Path('src/profile_separator_tape_splices.cpp')),binary=H(B),plan=H(P),official=H(V))
(R/'SUMMARY.json').write_text(json.dumps(report,indent=2,sort_keys=True)+'\n')
print(json.dumps(report,indent=2))
