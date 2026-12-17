#!/usr/bin/env python3
"""Fixed q16 C++ port verification only. Reads existing toy or frozen q16-pilot cases."""
import argparse,csv,hashlib,itertools,json,re,resource,subprocess,sys
from pathlib import Path

OLD='61f3368e1ee59d170eea1693bfd847ca36890091c2483b4dc41cce6b43e20490'
MANIFEST='4feade25c1ebfc5d97cf143c486e106c4010a7a48e77cca04ab6fee31d312ee1'
REPLAY_BFS='da25a67c84c62bda7ee7a588f757b444f2a16fd96201b7735026128a509a1906'
REPLAY_BITS='b9c87c7cf32b2d0ad7bd878658cada6324e5021afa277b7a5de2e567ae7b157e'
LOCKED_P=18
ACTIVE_FIXED=('K0-T0-D0','K2-T0-D1')
K45_KNOWN=('K4-old-on','K5-old-on')
def sha(x):return hashlib.sha256(x).hexdigest()
def h(p):return sha(p.read_bytes())
def j(p):return json.loads(p.read_bytes())
def setj(p,u):p.write_text(json.dumps(u,ensure_ascii=False,indent=2)+'\n')
def call(cmd,cwd,label,raw=None,ok=True):
    r=subprocess.run([str(x) for x in cmd],cwd=cwd,input=raw,capture_output=True,check=False,timeout=12)
    (cwd/(label+'.stdout')).write_bytes(r.stdout)
    (cwd/(label+'.stderr')).write_bytes(r.stderr)
    if ok:assert r.returncode==0,(label,r.returncode)
    if not ok:assert r.returncode!=0,(label,r.returncode)
    return r.stdout,r.stderr
def judge(a,d,inp,output,tag,invalid=False):
    r,err=call((a.vis,inp,output),d,tag+'-vis')
    if invalid:
        # Official visualizer writes the rejection and Score = 0, not a successful output.
        assert b'Cannot deliver' in r+err and re.search(rb'Score = 0\b',r+err)
        v=0
    else:
        q=re.fullmatch(rb'Score = (\d+)\s*',r)
        assert q and int(q[1])>0
        v=int(q[1])
    (d/'vis.html').unlink(missing_ok=True)
    return v
def exact(a,d,inp,tape,out,tag,valid=True):
    ob,eb=call((a.exact,inp,tape,out),d,tag+'-exact',ok=valid)
    if valid:return json.loads(ob)
    assert b'noninteger' in eb or b'exact tape delivery' in eb
def verify_render(a,d,inp,tape,out,tag):
    v=judge(a,d,inp,out,tag)
    z=exact(a,d,inp,tape,out,tag)
    assert v==z['score_math_estimate']
    return v,z
def pure_minimum_board():
    # solve_tape uses B_need=0 on this fixture. The collector is still connected.
    # No rail interior is opened; (0,3) receives and serves tube 0 in place.
    rows=[' '.join('1' for j in range(19)) for i in range(20)]
    rows+=[' '.join('0' if j==3 else '1' for j in range(20)) for i in range(19)]
    return ('\n'.join(rows+['1 0 3 0','2 0 3'])+'\n').encode()

def run_toy(a,d):
    d.mkdir()
    c,_=call((a.probe,'--unit'),d,'unit')
    assert c.startswith(b'unit OK:')
    out=[]
    for name in ('capacity23','capacity23-direct-all20'):
        sub=d/name;sub.mkdir()
        i,t,ref=a.fixtures/(name+'.in'),a.fixtures/(name+'.tape'),a.fixtures/(name+'.out')
        ob,eb=call((a.probe,'--forced-tape',t),sub,'port',i.read_bytes())
        z=json.loads(eb);o=sub/'port.stdout';assert ob==ref.read_bytes()
        v,m=verify_render(a,sub,i,t,o,'port')
        assert v==445==z['score'] and (z['O'],z['V'],z['left'])==(m['O'],m['V'],m['ending_q_units'])
        out.append(dict(contract='port_byte_match',case=name,score=v,operations=m['O'],pours=m['V'],out_sha=h(o)))

    i=a.fixtures/'eager-detach.in';t=a.fixtures/'eager-detach-good.tape'
    good=a.fixtures/'eager-detach-good.out';bad=a.fixtures/'eager-detach-illegal.out'
    sub=d/'eager-detach-pure-min-body';sub.mkdir()
    ob,eb=call((a.probe,'--forced-tape',t),sub,'port',i.read_bytes())
    z=json.loads(eb)
    assert ob==pure_minimum_board()  # The normal renderer uses B_need=0.
    assert (z['P'],z['B_need'],z['V'],z['O'],z['score'])==(0,0,1,2,1)
    o=sub/'port.stdout';v,m=verify_render(a,sub,i,t,o,'port')
    assert v==1 and (m['O'],m['V'],m['ending_q_units'])==(2,1,0)
    out.append(dict(contract='port_byte_match',case=sub.name,score=v,operations=2,pours=1,out_sha=h(o)))

    # The archived witness deliberately keeps all 23 rail interiors for BOTH
    # the legal and illegal action sequence. It is not the minimum-body port.
    a0,b0=(p.read_bytes().splitlines() for p in (good,bad))
    assert a0[:39]==b0[:39] and a0[39:]==ob.splitlines()[39:]
    assert b0[39:]==[b'1 0 2 0',b'4 0 3 0 2',b'4 0 3 0 2',b'2 0 3']
    x=ob.splitlines()
    assert sum(u!=v for s,t0 in zip(x[:39],a0[:39],strict=True)
               for u,v in zip(s.split(),t0.split(),strict=True))==23*15
    sub=d/'eager-detach-archived-same-body';sub.mkdir()
    v,m=verify_render(a,sub,i,t,good,'previous_good')
    assert v==1 and (m['O'],m['V'],m['ending_q_units'])==(2,1,0)
    assert judge(a,sub,i,bad,'previous_bad',invalid=True)==0
    exact(a,sub,i,t,bad,'previous_bad',valid=False)
    out.append(dict(contract='archived_same_body_legal_control',case=sub.name,score=v,
                    operations=2,pours=1,out_sha=h(good),illegal_out_sha=h(bad)))
    setj(d/'summary.json',dict(valid=out,expected_invalid=1,byte_match=3,archived_shape_same_39_wall_rows=True,
             minimum_body_rail_diff=345,new_gen=False,timed=False))
    return out
def cases(a):
    f=a.old_run/'frozen'
    assert h(f/'manifest.json')==MANIFEST
    z=j(f/'manifest.json')['rows']
    root=a.old_run/'paired'
    assert sum(s['scope']=='main' for s in z)==LOCKED_P
    e={}
    for s in z:
        i=f/s['input_file'];assert h(i)==s['input_sha']
        w=root/s['id'];r=j(w/'result.json')
        assert dict((k,r[k]) for k in s)==s
        e[s['id']]=(i,s,r,w)
    return e
def full_fixed(a,d,cl):
    d.mkdir();rows=[]
    for k,(i,s,e,ref) in cl.items():
        if s['scope']!='main':continue
        sub=d/k;sub.mkdir()
        tape=sub/'made.tape'
        o,x=call((a.probe,'--nearest-save',tape),sub,'port',i.read_bytes())
        v=json.loads(x)
        refm=e['q16']
        assert o==(ref/'output.txt').read_bytes() and tape.read_bytes()==(ref/'tape.txt').read_bytes()
        assert h(sub/'port.stdout')==refm['out_sha'] and h(tape)==refm['tape_sha']
        a0,a1=verify_render(a,sub,i,tape,sub/'port.stdout','port')
        assert a0==v['score']==refm['cost']
        assert (a1['O'],a1['V'],a1['ending_q_units'])==(refm['ops'],refm['pours'],refm['ending_q_units'])
        assert (v['P'],v['B_need'],v['O'],v['V'],v['left'],v['done'])==(
                refm['P'],refm['B_need'],refm['ops'],refm['pours'],refm['ending_q_units'],1000)
        rows.append(dict(id=k,input_sha=s['input_sha'],out_sha=refm['out_sha'],tape_sha=refm['tape_sha'],
                         score=a0,pours=a1['V'],ops=a1['O'],P=v['P']))
    assert len(rows)==18
    setj(d/'summary.json',rows)
    return rows
def parse(eb,kind):
    x=[r.split()[1:] for r in eb.decode().splitlines() if r.startswith(kind+' ')]
    assert len(x)==1,(kind,len(x))
    return dict(zip(x[0][::2],x[0][1::2],strict=True))
def mode_proof(a,d,cl):
    d.mkdir()
    assert h(a.old_src/'replay.py')==REPLAY_BFS and h(a.old_src/'replay_bits.py')==REPLAY_BITS
    sys.path.insert(0,str(a.old_src))
    from replay import replay
    from replay_bits import replay_bits
    eligible=[(k,cl[k][0],cl[k][3]) for k in ACTIVE_FIXED]
    off=[(k,i) for k,(i,s,_,__) in cl.items() if s['scope']=='off']
    add=[]
    for r in csv.DictReader(a.k45_metadata.read_text().splitlines()):
        if r['label'] not in K45_KNOWN:continue
        p=Path(r['input_path']).resolve()
        assert h(p)==r['input_sha'] and p.name=='0000.txt'
        add.append((r['label'],p))
    assert len(add)==2
    off.extend(add)
    rows=[]
    for k,i,ref in itertools.chain(eligible,((k,i,None) for k,i in off)):
        sub=d/k;sub.mkdir()
        z={};seen={}
        raw=i.read_bytes()
        for arm,binary,mode in (('A',a.old,'k6-portfolio'),('B',a.candidate,'q16-shadow'),
                               ('D',a.candidate,'q16-portfolio')):
            ob,eb=call((binary,mode,'1'),sub,arm,raw)
            assert parse(eb,'TRACE048')['fixed']=='1'
            cost=judge(a,sub,i,sub/(arm+'.stdout'),arm)
            q=sha(ob)
            if q not in seen:
                x=replay(raw,ob);y=replay_bits(raw,ob)
                assert x[:3]==y[:3] and x[0]==cost
                seen[q]=x[:3]
            assert seen[q][0]==cost
            z[arm]=dict(bytes=ob,log=eb,cost=cost,sha=q)
        assert z['A']['bytes']==z['B']['bytes'] and z['A']['cost']==z['B']['cost']
        if ref is None:
            assert z['D']['bytes']==z['A']['bytes']
            assert all(b'Q16MEDIUM ' not in z[arm]['log'] for arm in 'ABD')
            take=False;parts=None
        else:
            b,c=map(lambda m:parse(z[m]['log'],'Q16MEDIUM'),('B','D'))
            assert b['arm']=='1' and c['arm']=='2' and b['ready']==c['ready']=='1'
            assert b['done']==c['done']=='1000' and b['chosen']=='0'
            assert all(b[x]==c[x] for x in ('recipe','output','P','B','V','O','score','old','polls','charge'))
            assert int(c['old'])==z['A']['cost'] and int(b['actual'])==z['B']['cost']
            take=int(c['score'])<z['A']['cost']
            assert int(c['chosen'])==take and z['D']['cost']==int(c['actual'])
            if take:assert z['D']['bytes']==(ref/'output.txt').read_bytes()
            else:assert z['D']['bytes']==z['A']['bytes']
            parts={x:c[x] for x in ('P','B','V','O','score','recipe','output','charge')}
        rows.append(dict(case=k,input_sha=h(i),scope='off' if ref is None else 'active',
                         output_sha={m:z[m]['sha'] for m in 'ABD'},scores={m:z[m]['cost'] for m in 'ABD'},
                         select=take,q16=parts))
    setj(d/'summary.json',rows)
    return rows

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('part',choices=('toy','known','modes'))
    for flag in ('out','probe','fixtures','exact','vis','old-run','old','candidate','k45-metadata','old-src'):
        p.add_argument('--'+flag,type=Path)
    a=p.parse_args();resource.setrlimit(resource.RLIMIT_CORE,(0,0))
    for key,value in vars(a).items():
        if isinstance(value,Path):setattr(a,key,value.resolve())
    assert a.out and a.vis
    if a.part=='toy':
        assert a.probe and a.fixtures and a.exact
        r=run_toy(a,a.out)
    else:
        assert a.old_run
        cl=cases(a)
        if a.part=='known':
            assert a.probe and a.exact
            r=full_fixed(a,a.out,cl)
        else:
            assert a.old and h(a.old)==OLD and a.candidate and a.k45_metadata and a.old_src
            r=mode_proof(a,a.out,cl)
    print(json.dumps(dict(phase=a.part,records=len(r),file_sha=h(a.out/'summary.json'),timed=False)))
if __name__=='__main__':main()
