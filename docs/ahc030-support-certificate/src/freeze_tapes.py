import csv,hashlib,json,sys
from pathlib import Path
src=Path(sys.argv[1]);p=Path(sys.argv[2]);p.mkdir(exist_ok=False)
grid=[0,2,4,6,9,13,18,24,31]
record=[]
for group in ('small2','small3'):
    root=src/f'tape-shape-{group}'
    rows={z['case']:z for z in csv.DictReader((root/'scores.tsv').open(),delimiter='\t') if z['mode']=='0'}
    assert set(rows)=={f'{i:04d}' for i in range(4)}
    for key,r in sorted(rows.items()):
        pub=(root/f'{key}.0.pub').read_bytes();z=(root/f'{key}.0.out').read_bytes()
        assert hashlib.sha256(pub).hexdigest()==r['public_sha256']
        assert hashlib.sha256(z).hexdigest()==r['stdout_sha256']
        # Archived final guesses or survey details never become candidate input.
        # For provenance inspect only action kind and k. Stop at first non-mining turn.
        kinds=[]
        for ln in z.splitlines():
            if not ln or ln.startswith(b'#'):continue
            typ,k,*_=ln.split(maxsplit=2)
            if typ!=b'q' or k!=b'1':break
            kinds.append('dig')
        n=len(kinds)
        head=pub.splitlines(keepends=True);nr,m,e=head[0].split();m=int(m)
        assert n<=int(head[m+1])
        pr=b''.join(head[:m+1])+f'{n}\n'.encode()+b''.join(head[m+2:m+2+n])
        label=f'{group}-{key}'
        (p/(label+'.pub')).write_bytes(pr)
        record.append(dict(tape=label,source_pub_sha256=r['public_sha256'],source_output_sha256=r['stdout_sha256'],
            hard_sha256=hashlib.sha256(pr).hexdigest(),N=int(nr),M=m,noise=float(e),hard_digs=n,depths=[k for k in grid if k<=n]))
with (p/'manifest.json').open('w') as f:json.dump(record,f,indent=2,sort_keys=True)
print(len(record),'archived hard-only public tapes;',sum(len(r['depths']) for r in record),'predefined prefixes')
