#!/usr/bin/env python3
"""Emit a future command ledger. Never launches a command or reads any clock."""
import argparse
import json
from pathlib import Path
import re

MASKS = ((False,'forward'),(True,'reverse'),(True,'forward'),(False,'reverse'))
PAIR = (
    ('native-live','native','old-native-live','new-native-c64-live'),
    ('tape-live','all','old-tape-live','new-tape-c64-live'),
    ('tape-off','all','old-tape-off','new-tape-c64-off'),
    ('width-off','all','new-tape-c64-off','new-tape-wide-off'),
    ('flat-small','small','flat-owned','new-tape-c64-off'),
    ('flat-native','native','flat-owned','new-tape-c64-off'),
)
MEM_TAPE={
    'q16-k20-cloud.m3t','q16-k20-hot.m3t','q16-k20-same.m3t',
    'tiny-n8.m3t','tiny-hot33.m3t','tiny-n1024.m3t',
}

def read_verify(root,row):
    tape=row['tape']
    if root is None:
        return {key:'@'+tape+':'+key+'@' for key in ('first','forward','reverse')}
    path=root/(Path(tape).stem+'.stdout')
    data=path.read_bytes()
    assert data.count(b'\n')==1 and data.endswith(b'\n'), f'invalid verify: {tape}'
    s=data.decode('ascii').strip().split('\t')
    assert len(s)==7 and s[0]=='exact', f'unverified: {tape}'
    counts=tuple(int(x) for x in s[1:4])
    assert counts==(row['points'],row['queries'],9 if row['tubes'] else 6)
    assert all(re.fullmatch(r'[0-9a-f]{1,16}',x) for x in s[4:])
    return dict(zip(('first','forward','reverse'),s[4:]))

def make(meta,verified_dir):
    ledger,checks,memory=[],[],[]
    rows=meta['rows']
    fingerprints={r['tape']:read_verify(verified_dir,r) for r in rows}
    for r in rows:
        tape='tapes/'+r['tape']
        checks.append(dict(tape=r['tape'],tape_sha=r['sha256'],
                           command=['./bench_morton_3d','verify',tape]))
        if r['tape'] in MEM_TAPE:
            family=['old-tape-live','new-tape-c64-live','new-tape-wide-off','flat-owned']
            if r['tubes']:
                family+=['old-native-live','new-native-c64-live']
            memory.append(dict(tape=r['tape'],arm='baseline',state='input',
                               command=['./bench_morton_3d','input-only',tape]))
            for arm in family:
                for state in ('fresh','replace'):
                    memory.append(dict(tape=r['tape'],arm=arm,state=state,
                                   command=['./bench_morton_3d','memory',tape,arm,state,
                                            fingerprints[r['tape']]['first']]))
    for pair_name,domain,a,b in PAIR:
        good=[r for r in rows if domain=='all' or (domain=='native')==bool(r['tubes'])]
        for phase in ('build','query'):
            if phase=='build' and pair_name=='flat-native':
                # The owned-copy construction is already in the isolated memory table;
                # avoid calling sub-microsecond comparisons a useful baseline here.
                continue
            for block,(reverse_arms,direction) in enumerate(MASKS):
                for r in (reversed(good) if reverse_arms else good):
                    tape='tapes/'+r['tape']
                    f=fingerprints[r['tape']]
                    n=r['points']
                    if phase=='build':
                        repeats=16 if r['tubes'] else 48
                        tail=[str(repeats),f['first']]
                    else:
                        repeats=(1 if pair_name=='flat-native' else
                                 24 if r['tubes'] else
                                 16 if n>=8192 else
                                 48 if n>=1024 else
                                 192)
                        tail=[str(repeats),direction,f[direction]]
                    arms=[b,a] if reverse_arms else [a,b]
                    cmds=[['./bench_morton_3d',phase,tape,arm]+tail for arm in arms]
                    ledger.append(dict(tape=r['tape'],pair=pair_name,phase=phase,block=block,
                                       order=arms,query_order=direction if phase=='query' else None,
                                       repetitions=repeats,tape_sha=r['sha256'],commands=cmds))
    for key in {(r['tape'],r['pair'],r['phase']) for r in ledger}:
        exercise=[r for r in ledger if (r['tape'],r['pair'],r['phase'])==key]
        assert len(exercise)==4 and len({tuple(r['order']) for r in exercise})==2
        if key[2]=='query':
            assert len({(tuple(r['order']),r['query_order']) for r in exercise})==4
    return dict(status='plan only; does not execute or measure',
                verify_bound=verified_dir is not None,
                verify=checks, timing=ledger, memory=memory)

def main():
    p=argparse.ArgumentParser()
    p.add_argument('manifest',type=Path)
    p.add_argument('--verified',type=Path)
    a=p.parse_args()
    meta=json.loads(a.manifest.read_text())
    print(json.dumps(make(meta,a.verified),separators=(',',':'),sort_keys=True))

if __name__=='__main__':main()
