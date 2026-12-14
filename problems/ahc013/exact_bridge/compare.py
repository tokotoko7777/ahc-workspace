#!/usr/bin/env python3
"""Paired, serialized AHC013 replay. Every result is scored by vis and a BFS scorer."""
import argparse
import csv
import os
from pathlib import Path
import re
import resource
import statistics
import subprocess
import tempfile
import time


def load(board_file):
    header, *rows = Path(board_file).read_text().splitlines()
    n, k = map(int, header.split())
    assert len(rows) == n and all(len(r) == n for r in rows)
    board = [int(c) for r in rows for c in r]
    assert all(board.count(c) == 100 for c in range(1, k + 1))
    return n, k, board


def replay(board_file, output):
    n, k, tile = load(board_file)
    data = iter(map(int, output.split()))

    def check(r, c):
        if not (0 <= r < n and 0 <= c < n):
            raise ValueError(f'out-of-range {r,c}')
        return r*n+c

    moved = next(data)
    if not (0 <= moved <= 100*k):
        raise ValueError('invalid move count')
    for i in range(moved):
        r, c, s, t = (next(data) for _ in range(4))
        x, y = check(r, c), check(s, t)
        if abs(r-s)+abs(c-t) != 1 or tile[x] == 0 or tile[y] != 0:
            raise ValueError(f'invalid move {i}: {r,c,s,t}')
        tile[x], tile[y] = tile[y], tile[x]
    wired = next(data)
    if not (0 <= wired <= 100*k-moved):
        raise ValueError('invalid connection count or operation budget')
    occupied = set()
    edges = set()
    graph = [[] for _ in tile]
    for i in range(wired):
        r, c, s, t = (next(data) for _ in range(4))
        x, y = check(r, c), check(s, t)
        edge = tuple(sorted((x, y)))
        if x == y or not (r == s or c == t) or min(tile[x], tile[y]) == 0 or edge in edges:
            raise ValueError(f'invalid cable endpoints {i}: {r,c,s,t}')
        lo, hi = edge
        step = 1 if r == s else n
        for v in range(lo+step, hi, step):
            if tile[v] or v in occupied:
                raise ValueError(f'blocked/crossed cable {i}: {divmod(v, n)}')
            occupied.add(v)
        edges.add(edge)
        graph[x].append(y)
        graph[y].append(x)
    if next(data, None) is not None:
        raise ValueError('unexpected output after first solution')
    score = 0
    seen = set()
    largest = [0]*(k+1)
    num_nonsingleton = 0
    mixed = 0
    for start, c in enumerate(tile):
        if not c or start in seen:
            continue
        todo = [start]
        seen.add(start)
        counts = [0]*(k+1)
        while todo:
            p = todo.pop()
            counts[tile[p]] += 1
            for q in graph[p]:
                if q not in seen:
                    seen.add(q)
                    todo.append(q)
        total = sum(counts)
        score += sum(h*(h-1) for h in counts) - total*(total-1)//2
        largest = [max(x, y) for x, y in zip(largest, counts)]
        num_nonsingleton += total > 1
        mixed += (total != max(counts))
    return dict(score=max(0, score), n=n, k=k, moves=moved, wires=wired, slack=100*k-moved-wired,
                cable_cells=len(occupied), components=num_nonsingleton, mixed=mixed,
                largest=','.join(map(str, largest[1:])))


def parse_arm(item):
    key, val = item.split('=', 1)
    return key, Path(val).resolve()


def usage_time():
    r = resource.getrusage(resource.RUSAGE_CHILDREN)
    return r.ru_utime+r.ru_stime


def run(args):
    if args.cpu is not None:
        os.sched_setaffinity(0, {args.cpu})
    if args.vis:
        args.vis = Path(args.vis).resolve()
    arms = dict(parse_arm(x) for x in args.arm)
    if len(arms) != len(args.arm):
        raise ValueError('duplicate arm name')
    seeds = list(map(int, args.seeds.read_text().split()))
    results = []
    outdir = args.out.parent
    outdir.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='ahc013-vis-') as place:
        place = Path(place)
        for case, seed in enumerate(seeds):
            board_file = (args.inputs/f'{case:04}.txt').resolve()
            use = list(arms)
            use = use[case % len(use):] + use[:case % len(use)]
            solutions = {}
            for label in use:
                cpu0 = usage_time()
                start = time.perf_counter()
                with board_file.open('rb') as src:
                    ret = subprocess.run([str(arms[label])], stdin=src,
                                         capture_output=True, check=True, timeout=10)
                seconds = time.perf_counter()-start
                cpu = usage_time()-cpu0
                checked = replay(board_file, ret.stdout)
                if args.vis:
                    path = place/'answer.txt'
                    path.write_bytes(ret.stdout)
                    official = subprocess.run([args.vis, board_file, path], cwd=place, check=True,
                                              capture_output=True, text=True).stdout.strip()
                    if official != f"Score = {checked['score']}":
                        raise ValueError((seed, label, 'official disagree', official, checked))
                diag = {}
                if ret.stderr:
                    for a, v in re.findall(rb'([a-z_0-9]+)=(-?[0-9]+)', ret.stderr):
                        diag[a.decode()] = int(v)
                    if 'score' in diag and diag.pop('score') != checked['score']:
                        raise ValueError((seed, label, 'solver score disagrees'))
                row = dict(seed=seed, arm=label, wall=f'{seconds:.6f}', cpu=f'{cpu:.6f}', **checked, **diag)
                results.append(row)
                solutions[label] = ret.stdout
                if args.answers:
                    folder = outdir/args.out.stem/'outputs'/label
                    folder.mkdir(parents=True, exist_ok=True)
                    (folder/f'{case:04}.txt').write_bytes(ret.stdout)
                print(seed, label, checked['score'], checked['moves'], checked['wires'],
                      f'{seconds:.6f}', flush=True)
            if args.identical:
                x, y = args.identical.split(',')
                if solutions[x] != solutions[y]:
                    raise ValueError((seed, 'fixed-work outputs are not byte-for-byte equal'))
    # Stable ordering independent of run order.
    results.sort(key=lambda r: (seeds.index(r['seed']), list(arms).index(r['arm'])))
    fields = list(dict.fromkeys(x for row in results for x in row))
    with args.out.open('w', newline='') as stream:
        writer = csv.DictWriter(stream, fieldnames=fields)
        writer.writeheader()
        writer.writerows(results)
    for arm in arms:
        group = [r for r in results if r['arm'] == arm]
        print('summary',arm,'cases',len(group),'score',sum(r['score'] for r in group),
              'wall_max',max(r['wall'] for r in group),'cpu_median',statistics.median(float(r['cpu']) for r in group),
              'moves',sum(r['moves'] for r in group),'wires',sum(r['wires'] for r in group),'slack',sum(r['slack'] for r in group))
    if len(arms) >= 2:
        first = next(iter(arms))
        scores = {r['seed']: r['score'] for r in results if r['arm'] == first}
        for arm in list(arms)[1:]:
            diffs = [r['score']-scores[r['seed']] for r in results if r['arm'] == arm]
            print(f'vs {first}: {arm} delta {sum(diffs):+d}, W/T/L',
                  *(sum((x>0)-(x<0)==out for x in diffs) for out in (1,0,-1)))


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--cpu',type=int)
    p.add_argument('--seeds',type=Path,required=True)
    p.add_argument('--inputs',type=Path,required=True)
    p.add_argument('--out',type=Path,required=True)
    p.add_argument('--vis')
    p.add_argument('--arm',action='append',required=True)
    p.add_argument('--identical',help='Two comma separated arms must have identical outputs on every case')
    p.add_argument('--answers',action='store_true')
    run(p.parse_args())

