from pathlib import Path
from fractions import Fraction
from hashlib import sha256
from collections import Counter
import csv,json,math,statistics,re,sys

assert len(sys.argv)==2, 'usage: python3 -B audit_fixed_results.py SAVED_RUN'
root=Path(sys.argv[1]).resolve()
def H(x): return sha256(x).hexdigest()
def J(p): return json.loads(p.read_bytes())
def C(p): return list(csv.DictReader(p.read_text().splitlines()))
def fn(p): return H(p.read_bytes())
def hb(s):
    a=[int(x) for x in s.splitlines()[0].split()]
    assert a[0]==20 and a[2]==1000
    return a
def req(K,T,D):
    if K>=15 and T>=14000:
        i=0 if K<=16 else 1 if K<=18 else 2
        j=0 if T<24000 else 1
        a=0 if D<100 else 1 if D<1000 else 2
        return f'K{i}-T{j}-D{a}'
    if K>=15 and T<=6000:return 'off-short'
    if K>=15 and 10038<=T<=13999:return 'off-above-guarantee'
    if 7<=K<=14 and T>=14000:return 'off-mid-K'
    if K==6 and T>=16006:return 'off-K6-active'
def quant(x):
    a,b=x.split('.') if '.' in x else (x,'')
    return int(a)*100000+int((b+'00000')[:5])
    
def action_counts(out,T):
    io=out.decode().splitlines()
    assert len(io)>=39
    g=[tuple(map(int,z.split())) for z in io[:39]]
    assert all(len(q)==(19 if i<20 else 20) and all(x in (0,1) for x in q) for i,q in enumerate(g))
    p=Counter()
    for r in io[39:]:
        k,i,j,*a=map(int,r.split())
        assert (0<=i<20 and 0<=j<20)
        if k==4:
            y,x=a
            assert 0<=y<20 and 0<=x<20 and abs(i-y)+abs(j-x)==1
        elif k==1: assert len(a)==1
        else: assert k in (2,3) and not a
        p[k]+=1
    assert sum(p.values())<=T and p[2]==1000
    return p

def independent_tape(raw,p,K,T,D,out):
    x=p.read_text().splitlines()
    assert list(map(int,x[0].split()))==[16,K,1000,T,D] and len(x)==1001
    c=[tuple(map(quant,z.split())) for z in raw.decode().splitlines()[1:]]
    assert len(c)==K+1000
    tubes,tar=c[:K],c[K:]
    stock=[0]*K;peak=V=F=X=S=pure=0
    scale=10**12;lo=hi=0
    for goal,line in zip(tar,x[1:],strict=True):
        g,*w=line.split()
        y=list(map(int,w))
        peak=max(peak,sum(v>0 for v in stock))
        if g=='P':
            assert len(y)==1 and 0<=y[0]<K
            v=[(y[0],16)]
            pure+=1;V+=1
        else:
            assert g=='M' and len(y)==K and all(b>=0 for b in y) and sum(y)==16
            v=[(i,b) for i,b in enumerate(y) if b]
            assert 2<=len(v)<=3
            fills=sum(b>stock[i] for i,b in v)
            peak=max(peak,sum(z>0 for z in stock)+fills)
            V+=fills;S+=len(v)
            for i,b in v:
                F+=int(0<stock[i]<=b)
                X+=int(0<stock[i]<b)
                stock[i]=(stock[i]-b)%16
        ss=sum((sum(tubes[i][j]*b for i,b in v)-16*goal[j])**2 for j in range(3))
        exact=ss*scale*scale
        sq=math.isqrt(exact);lo+=sq;hi+=sq+(sq*sq!=exact)
    assert sum(stock)==16*(V-1000)
    op_count=action_counts(out,T)
    C0=S+X; R=max(0,V-pure-peak)
    O=1000+V+R+2*C0-F
    assert O<=10038 and peak<=min(K+3,23) and O==sum(op_count.values())
    assert op_count[1]==V and op_count[3]==0 and op_count[4]==R+2*C0-F
    er=(2*lo+160*scale)//(320*scale)
    assert er==(2*hi+160*scale)//(320*scale)
    return dict(P=peak,B_need=peak,pours=V,ops=O,material=D*(V-1000),
                error=er,cost=1+D*(V-1000)+er,direct=pure,ending_q_units=sum(stock),
                opens=C0,cuts=C0-F,reuse_detaches=R)

f=root/'frozen'
manifest=J(f/'manifest.json')
ms=fn(f/'manifest.json')
assert ms=='4feade25c1ebfc5d97cf143c486e106c4010a7a48e77cca04ab6fee31d312ee1' and (f/'manifest.sha256').read_text()==f'{ms}  manifest.json\n'
assert manifest['status']=='frozen' and not manifest['missing'] and not manifest['collisions']
old_root=root/'incumbent';new_root=root/'paired'
assert manifest['excluded_seeds_sha']==fn(f/'excluded-seeds.txt')
assert manifest['excluded_hashes_sha']==fn(f/'excluded-input-hashes.txt')
assert manifest['exclusion_proof_sha']==fn(f/'exclusion-proof.json')
ban={int(x) for x in (f/'excluded-seeds.txt').read_text().split()}
banh=set((f/'excluded-input-hashes.txt').read_text().split())
ex=J(f/'exclusion-proof.json')
assert len(ex['w16_cases'])==5 and all(x['seed'] in ban and x['input_sha'] in banh for x in ex['w16_cases'])
def gen_seed(i):
    a=(int(manifest['seed_origin'],16)+(i+1)*0x9e3779b97f4a7c15)%2**64
    for s,m in ((30,0xbf58476d1ce4e5b9),(27,0x94d049bb133111eb)):
        a=((a^(a>>s))*m)%2**64
    return a^(a>>31)
pick={}
for issue in manifest['issued']:
    b=issue['block'];lp=f/f'seeds{b}.txt';cp=f/f'meta{b}.csv'
    assert fn(lp)==issue['seeds_sha'] and fn(cp)==issue['metadata_sha']
    seeds=[(i,gen_seed(i)) for i in range(512*b,512*(b+1)) if gen_seed(i) not in ban]
    assert len(seeds)==issue['generated'] and [s for _,s in seeds]==[int(y) for y in lp.read_text().split()]
    for i,((j,s),z) in enumerate(zip(seeds,C(cp),strict=True)):
        K,T,D=(int(z[k]) for k in ('K','T','D'))
        fam=req(K,T,D)
        assert int(z['seed'])==s and z['file']==f'{i:04}'
        if fam is not None and fam not in pick:pick[fam]=(j,s,K,T,D,f'gen{b}/{i:04}.txt')
assert len(pick)==22
capture=old_root/'frozen-capture.json';ch=fn(capture)
assert (old_root/'frozen-capture.sha256').read_text()==f'{ch}  frozen-capture.json\n'
lock=J(capture)
assert lock['manifest_sha']==ms
rows_c={r['id']:r for r in C(new_root/'cases.csv')}
summary=J(new_root/'summary.json')
assert summary['manifest_sha']==ms and summary['capture_sha']==ch
assert len(manifest['rows'])==len(lock['results'])==len(rows_c)==22
shs=set();off=[];main=[];valid_parts=Counter()
for r,lockrow in zip(manifest['rows'],lock['results'],strict=True):
    k=r['id'];K,T,D=(r[z] for z in ('K','T','D'))
    j,se,u,v,z,w=pick[k]
    assert (j,se,u,v,z,w)==(r['stream_index'],r['seed'],K,T,D,r['origin_file'])
    raw=(f/r['input_file']).read_bytes()
    assert hb(raw)==[20,K,1000,T,D] and H(raw)==r['input_sha']
    assert H(raw) not in shs and H(raw) not in banh and r['seed'] not in ban
    shs.add(H(raw));new=new_root/k;old=old_root/k;l=rows_c[k]
    assert k==lockrow['id'] and fn(old/'result.json')==lockrow['row_sha']
    pair=J(new/'result.json')
    a=J(old/'result.json');b=pair['q16']
    assert pair['incumbent']==a and all(pair[x]==y for x,y in r.items())
    if a['status']=='official+bfs+bits':
        ob=(old/'output.txt').read_bytes()
        c=action_counts(ob,T)
        assert c[1]==a['pours'] and sum(c.values())==a['ops'] and H(ob)==a['out_sha']
        assert (old/'judge.stdout').read_text().split()==['Score','=',str(a['cost'])]
        assert int((old/'solver.stderr').read_bytes().count(b'TRACE048 '))==1
        assert D*(c[1]-1000)==a['material'] and 1+a['material']+a['error']==a['cost']
        assert math.floor(a['raw_E']*10000+.5)==a['error']
        valid_parts['old']+=1
    if b['status']=='official+exact':
        ob2=(new/'output.txt').read_bytes()
        t=independent_tape(raw,new/'tape.txt',K,T,D,ob2)
        assert all(b[x]==y for x,y in t.items()) and H(ob2)==b['out_sha']
        assert (new/'judge.stdout').read_text().split()==['Score','=',str(b['cost'])]
        native=J(new/'exact.stdout')
        assert (native['V'],native['H'],native['O'],native['ending_q_units'],native['score_math_estimate'])==(
            b['pours'],1000,b['ops'],b['ending_q_units'],b['cost'])
        valid_parts['q16']+=1
    if r['scope']=='off':
        ok=a['status']=='official+bfs+bits' and b['status']=='pass-through' and (
            old/'output.txt').read_bytes()==(new/'output.txt').read_bytes()
        assert not (new/'builder.stdout').exists()
        off.append((k,ok))
    else:
        main.append((r,a,b))
    for nm,tt in [('old',a),('q16',b)]:
        for nm2 in ('status','out_sha','cost','pours','ops','material','error','raw_E'):
            assert l[f'{nm}_{nm2}']==('' if tt.get(nm2) is None else str(tt[nm2]))
assert len(main)==18 and len(off)==4
def aud(probes):
    z=[(r,a,b,a['cost']-b['cost'],Fraction(a['cost']-b['cost'],a['cost'])) for r,a,b in probes
       if a['status']=='official+bfs+bits' and b['status']=='official+exact']
    rel=[x[4] for x in z];raw=[x[3] for x in z]
    ptr={f'{arm}_{key}':sum(x[i][key] for x in z)
         for arm,i in (('old',1),('q16',2)) for key in ('cost','material','error','pours','ops')}
    return dict(n=len(z),w=sum(u>0 for u in raw),ti=raw.count(0),l=sum(u<0 for u in raw),
        median=statistics.median(rel) if rel else None,worst=min(rel) if rel else None,
        absdiff=sum(raw) if raw else None,abs_ex=sum(raw)-max(raw) if raw else None,
        rel_ex=sum(rel)-max(rel) if rel else None,parts=ptr,
        worst_ids=[x[0]['id'] for x in z if x[4]==min(rel)],
        best_id=max((x[3],x[0]['id']) for x in z)[1] if z else None,
        P=Counter(x[2]['P'] for x in z),V_range=[min(x[2]['pours'] for x in z),max(x[2]['pours'] for x in z)] if z else None,
        O_range=[min(x[2]['ops'] for x in z),max(x[2]['ops'] for x in z)] if z else None,
        status=Counter((a['status'],b['status']) for _,a,b in probes))
u=aud(main);m=summary['main']
assert [u[k] for k in ('n','w','ti','l','absdiff','abs_ex')]==[
    m[k] for k in ('n_both','wins','ties','losses','delta_absolute','drop_largest_absolute_delta')]
if u['n']:
    assert float(u['median'])==m['median_relative'] and float(u['worst'])==m['worst_relative']
    assert u['parts']==m['parts'] and u['worst_ids']==m['worst_case_ids']
    assert u['best_id']==m['largest_gain_case'] and str(u['rel_ex'])==m['drop_largest_fraction_sum_exact']
g=(u['n']==18 and sum(ok for _,ok in off)==4 and u['w']>=10 and u['median']>=Fraction(3,100)
   and u['worst']>=-Fraction(5,100) and u['abs_ex']>0 and u['rel_ex']>0)
assert g==summary['structural_gate_open']
print('manifest',ms,'old frozen',ch,'summary',fn(new_root/'summary.json'),'table',fn(new_root/'cases.csv'))
print('stratified selected',len(pick),'issued',sum(x['generated'] for x in manifest['issued']),'excluded',len(ban),len(banh),'guard',off)
print('uniques',valid_parts,'main',u,'gate',g)
for key in ('K0','K1','K2','T0','T1','D0','D1','D2'):
    v=aud([x for x in main if key in x[0]['id'].split('-')])
    y=summary['by_axis'][key]
    assert [v[j] for j in ('n','w','ti','l','absdiff')]==[
        y[j] for j in ('n_both','wins','ties','losses','delta_absolute')]
    print(key,'wins/tie/loss',v['w'],v['ti'],v['l'],'med',float(v['median']) if v['median'] is not None else None,
          'worst',float(v['worst']) if v['worst'] is not None else None,'delta',v['absdiff'])
for r,a,b in main:
    if a['status']=='official+bfs+bits' and b['status']=='official+exact':
        print(r['id'],r['K'],r['T'],r['D'],'old,new',a['cost'],b['cost'],'signed-new parts E/M/O',
            b['error']-a['error'],b['material']-a['material'],b['ops']-a['ops'],'P',b['P'])
    else: print('failed',r['id'],a['status'],b['status'])

pa=[(r,a,b) for r,a,b in main if a['status']=='official+bfs+bits' and b['status']=='official+exact']
print('q16-support<=3 ideal zero-extra-material cannot strictly improve A',[
    r['id'] for r,a,b in pa if 1+b['error']>=a['cost']])
print('q16 gains sign',Counter(((-1 if b['error']<a['error'] else 1 if b['error']>a['error'] else 0),
    (-1 if b['material']<a['material'] else 1 if b['material']>a['material'] else 0)) for r,a,b in pa))
