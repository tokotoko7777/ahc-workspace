#!/usr/bin/env python3
"""Frozen CPU-independent artificial points. Does not know AtCoder or read the solver."""
import argparse
from collections import Counter
from hashlib import sha256
import json
from pathlib import Path
import struct

MASK = (1 << 64) - 1
R = 100_000
S = 16
MAGIC = b'M3DTAPE1'
SPEC = (
    ('q16-k15-cloud',   15, 1000, 0xA4860011, 'cloud'),
    ('q16-k17-corners', 17, 1000, 0xA4860023, 'corners'),
    ('q16-k20-cloud',   20, 1000, 0xA4860037, 'cloud'),
    ('q16-k20-slim',    20, 1000, 0xA4860047, 'slim'),
    ('q16-k20-hot',     20, 1000, 0xA4860059, 'hot'),
    ('q16-k20-same',    20, 1000, 0xA486006D, 'same'),
    ('tiny-n1',          1,  256, 0xA4861041, 'tiny'),
    ('tiny-n8',          8,  256, 0xA4861043, 'tiny'),
    ('tiny-hot32',      34,  256, 0xA4861047, 'tiny-hot'),
    ('tiny-hot33',      35,  256, 0xA4861049, 'tiny-hot'),
    ('tiny-n128',      128,  256, 0xA486104D, 'tiny'),
    ('tiny-n1024',    1024,  256, 0xA4861053, 'tiny'),
    ('tiny-n8192',    8192,  256, 0xA4861059, 'tiny'),
)
P3 = struct.Struct('<iii')
ENTRY = struct.Struct('<iiiI')
ORD = struct.Struct('<I')
HEADER = struct.Struct('<8sIIII')  # magic, K native tubes, N indexed, W warm, M queries

class RNG:
    def __init__(self, seed):
        self.s = seed

    def n(self, k):
        assert k > 0
        self.s = (self.s + 0x9e3779b97f4a7c15) & MASK
        z = self.s
        z = ((z ^ (z >> 30)) * 0xbf58476d1ce4e5b9) & MASK
        z = ((z ^ (z >> 27)) * 0x94d049bb133111eb) & MASK
        return (z ^ (z >> 31)) % k

def tubes(n, kind, g):
    if kind == 'same':
        return [(31415, 27182, 61803)] * n
    if kind == 'corners':
        return [(R * ((i >> 0) & 1), R * ((i >> 1) & 1), R * ((i >> 2) & 1))
                if i < 8 else tuple(g.n(R + 1) for _ in range(3)) for i in range(n)]
    if kind == 'slim':
        return [(v, v + g.n(61), 2*v//3 + g.n(61))
                for i in range(n) for v in [500 + (R-1500)*i//(n-1)]]
    if kind == 'hot':
        return [(49111+g.n(19), 61222+g.n(19), 37333+g.n(19)) for _ in range(n-3)] + [
            (0,0,0), (0,R,R), (R,R,0)]
    assert kind == 'cloud'
    return [tuple(g.n(R + 1) for _ in range(3)) for _ in range(n)]

def recipe(palette, terms):
    rank = len(terms) << 30
    value = [0, 0, 0]
    for j, (i, amount) in enumerate(terms):
        rank |= i << (25-10*j)
        rank |= amount << (20-10*j)
        for axis in range(3):
            value[axis] += palette[i][axis]*amount
    return (*value, rank)

def entries_q(palette):
    k = len(palette)
    for i in range(k):
        yield recipe(palette, ((i,S),))
    for i in range(k):
        for j in range(i+1, k):
            for a in range(1,S):
                yield recipe(palette, ((i,a),(j,S-a)))
    for i in range(k):
        for j in range(i+1, k):
            for l in range(j+1,k):
                for a in range(1,S-1):
                    for b in range(1,S-a):
                        yield recipe(palette, ((i,a),(j,b),(l,S-a-b)))

def entries_tiny(n, kind, g):
    # Odd multiply modulo 2^32 is injective for positions used here. No RMAX
    # because legacy uses it as a sentinel, and many ties still occur in d².
    rank = lambda i: (2654435761*(i+7)) & 0xffffffff
    for i in range(n):
        if kind == 'tiny-hot':
            p = ((0,)*3 if i == 0 else (R*S,)*3 if i == 1 else
                 (650000+(i % 9), 750000+((i*3) % 11), 850000+((i*5) % 13)))
        elif i % 17 == 1:
            p = (650000, 750000, 850000)
        else:
            p = tuple(g.n(R*S+1) for _ in range(3))
        yield (*p, rank(i))

def queries(palette, entries, n, g):
    for j in range(n):
        mode = j % 8
        pt = entries[g.n(len(entries))]
        a = palette[g.n(len(palette))] if palette else tuple((v+S//2)//S for v in pt[:3])
        if mode == 0:
            q = [g.n(R+1) for _ in range(3)]
        elif mode == 1:
            q = a
        elif mode == 2:
            q = [x + g.n(71)-35 for x in a]
        elif mode == 3:
            q = [(v+S//2)//S + g.n(7)-3 for v in pt[:3]]
        elif mode == 4:
            q = [g.n(R+1) for _ in range(3)]
            q[g.n(3)] = (R if g.n(2) else 0)
        elif mode == 5:
            q = [R//2+g.n(2001)-1000 for _ in range(3)]
        elif mode == 6:
            other = entries[g.n(len(entries))]
            q = [(2*S//2+x+y)//(2*S) for x, y in zip(pt[:3],other[:3])]
        else:
            q = [x+g.n(361)-180 for x in a]
        yield tuple(S*min(R,max(0,x)) for x in q)

def create_row(out, label, count, m, seed, style):
    g = RNG(seed)
    palette = tubes(count, style, g) if label.startswith('q16-') else []
    points = list(entries_q(palette) if palette else entries_tiny(count,style,g))
    hot = list(range(len(palette))) if palette else list(range(min(4,len(points))))
    qs = list(queries(palette,points,m,g))
    body = (b''.join(P3.pack(*p) for p in palette),
            b''.join(ENTRY.pack(*p) for p in points),
            b''.join(ORD.pack(i) for i in hot),
            b''.join(P3.pack(*p) for p in qs))
    path = out/(label+'.m3t')
    data = HEADER.pack(MAGIC,len(palette),len(points),len(hot),len(qs))+b''.join(body)
    with path.open('xb') as f:
        f.write(data)
    low = [min(p[i] for p in points) for i in range(3)]
    high = [max(p[i] for p in points) for i in range(3)]
    shifts = [max(0,(hi-lo).bit_length()-5) for lo,hi in zip(low,high)]
    counts = Counter(tuple((p[i]-low[i])>>shifts[i] for i in range(3)) for p in points)
    return dict(tape=path.name, bytes=len(data), sha256=sha256(data).hexdigest(),
                sha_parts=dict(zip(('tube','entries','warm','queries'), (sha256(x).hexdigest() for x in body))),
                seed=f'{seed:016x}', style=style, tubes=len(palette), points=len(points),
                queries=len(qs), warm=len(hot), lo=low, hi=high, shifts=shifts,
                occupied_cells=len(counts), max_cell_points=max(counts.values()))

def main():
    p=argparse.ArgumentParser()
    p.add_argument('out',type=Path)
    o=p.parse_args().out
    o.mkdir(parents=True, exist_ok=True)
    assert not any(o.iterdir()), 'write into an empty directory; no overwrite'
    rows = [create_row(o,*s) for s in SPEC]
    meta = dict(format='M3DTAPE1', note='Synthetic only; no case generator, solver or timing.',
                coord_range=[0,R*S], max_squared_distance=3*(R*S)**2, rows=rows)
    with (o/'manifest.json').open('x', encoding='utf8',newline='\n') as f:
        f.write(json.dumps(meta, sort_keys=True,indent=2)+'\n')

if __name__ == '__main__':
    main()
