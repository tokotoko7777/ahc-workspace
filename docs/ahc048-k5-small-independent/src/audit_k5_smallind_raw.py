#!/usr/bin/env python3
"""Raw log readback of the completed K5 small stage; no solver or official data opened."""
import collections,csv,hashlib,json,math,random,re,statistics,struct,sys
from pathlib import Path

def sha(b):return hashlib.sha256(b).hexdigest()
def rows(path):return list(csv.DictReader(path.open()))
def zload(path):return json.loads(path.read_text())
def score(raw):
    return int(re.fullmatch(rb'Score = (\d+)\s*',raw)[1])
def samebytes(f,a,b):
    return (f/(a+'.out')).read_bytes()==(f/(b+'.out')).read_bytes()
def main():
    raw,plan=map(Path,sys.argv[1:]);p=rows(plan);D={r['file']:r for r in p}
    assert len(D)==20
    original=zload(raw/'summary.json')
    refs=rows(raw/'fixed_recipes.csv')
    pos=rows(raw/'positive.csv')
    offlive=zload(raw/'off_live.json');offfixed=zload(raw/'off_fixed.json');offclock=zload(raw/'off_clock.json')
    assert (len(refs),len(pos),len(offlive),len(offfixed),len(offclock))==(24,36,32,16,12)
    fixed={}
    for r in refs:
        assert r['input_sha']==D[r['file']]['sha256']
        key=r['file']+'-q'+r['q'];f=raw/'fixed_recipes'
        out=(f/(key+'.out')).read_bytes();j=(f/(key+'.judge')).read_bytes()
        assert sha(out)==r['out_sha'] and sha(j)==r['judge_sha'] and score(j)==int(r['official'])
        fixed[r['file'],int(r['q'])]=out
    by=collections.defaultdict(dict)
    for r in pos:
        assert r['input_sha']==D[r['file']]['sha256'] and r['status']=='ok'
        key=r['file']+'-'+r['arm'];f=raw/'applicable'
        a,b,c=[(f/(key+'.'+x)).read_bytes() for x in ('out','err','judge')]
        assert (sha(a),sha(b),sha(c))==tuple(r[k+'_sha'] for k in ('out','err','judge'))
        assert score(c)==int(r['cost'])>0
        if int(r['chosen']):assert a==fixed[r['file'],int(r['chosen'])]
        by[r['file']][r['arm']]=r
    assert len(by)==12
    result={}
    for c in ['all','natural-long','boundary','high-d']:
        bag=[pair for f,pair in by.items() if c=='all' or D[f]['cohort']==c]
        result[c]={}
        for arm in 'AB':
            v=[int(a[arm]['cost'])-int(a['D']['cost']) for a in bag]
            assert min(v)>=0
            expect=original['positive']['eligible'][c][arm]
            assert sum(v)==expect['gain'] and sum(v)-max(v)==expect['max_excluded']>0
            result[c][arm]=dict(wins=sum(x>0 for x in v), gain=sum(v), max_excluded=sum(v)-max(v))
    f=raw/'off';hist=collections.defaultdict(dict)
    for x in offlive+offfixed+offclock:
        key=x['file']+'-'+x['tag']
        assert x['status']=='ok' and x['k5_seen']==0 and x['input_sha']==D[x['file']]['sha256']
        a,b,c=[(f/(key+'.'+z)).read_bytes() for z in ('out','err','judge')]
        assert (sha(a),sha(b),sha(c))==tuple(x[t] for t in ('output_sha','err_sha','judge_sha'))
        assert score(c)==x['score']>0
        hist[x['file']][x['tag']]=x
    groups=collections.defaultdict(list)
    tapes={}
    proof={r['file']:r for r in zload(raw/'off_proof.json')}
    for s,r in hist.items():
        assert samebytes(f,s+'-FA',s+'-FD') and r['FA']['trace']==r['FD']['trace']
        if r.get('CA-write'):
            tape=(f/(s+'.tape')).read_bytes()
            counts=[i[0] for i in struct.iter_unpack('@q',tape)]
            assert counts==sorted(counts) and counts
            a,b,c=[r[t] for t in ('CA-write','A-replay','D-replay')]
            assert samebytes(f,s+'-CA-write',s+'-A-replay') and samebytes(f,s+'-CA-write',s+'-D-replay')
            assert a['trace']==b['trace']==c['trace']
            assert all(z['clocktrace']['extra']=='0' and int(z['clocktrace']['reads'])==int(z['clocktrace']['positions'])==len(counts) for z in (a,b,c))
            assert sha(tape)==proof[s]['tape_sha']
            tapes[s]=len(counts)
        a,b,c,d=[r[t]['score'] for t in ('A1','A2','D1','D2')]
        delta=(math.log(c)+math.log(d)-math.log(a)-math.log(b))/2
        wid=abs(math.log(c)-math.log(d))-abs(math.log(a)-math.log(b))
        tail=math.log(max(c,d)/min(a,b))-math.log(max(a,b)/min(a,b))
        groups[r['A1']['cohort']].append((delta,wid,tail))
    assert len(tapes)==4 and len(hist)==8 and len(groups)==4
    diffs=[groups[k] for k in sorted(groups)]
    bootstrap=[]
    for col in (0,1):
        r=random.Random(660482019);sim=[]
        for i in range(20000):
            sim.append(sum((r.choice(g)[col]+r.choice(g)[col])/2 for g in diffs)/4)
        sim.sort();bootstrap.append(sim[18999])
    tail=max(it[2] for g in diffs for it in g)
    assert abs(bootstrap[0]-original['negative']['logmean']['upper95'])<1e-12
    assert abs(bootstrap[1]-original['negative']['logwidth']['upper95'])<1e-12
    assert abs(tail-original['negative']['logtail'])<1e-12
    z=dict(raw_outputs=120,live=68,clock_captures=tapes,fixed_calcs=16,bootstrap_upper95_log=bootstrap,
           tail_log=tail,eligible=result,report_matches=True)
    print(json.dumps(z,indent=2))
if __name__=='__main__':main()
