#!/usr/bin/env python3
"""Offline audit: at the *realized* next drop, was a stable merger available and used?"""
import argparse
import csv
from pathlib import Path
from compare import load, shifted

DIR = b"FBLR"
DRC = {ord('F'):(-1,0),ord('B'):(1,0),ord('L'):(0,-1),ord('R'):(0,1)}


def neighbours(r,c):
    for dr,dc in DRC.values():
        a,b=r+dr,c+dc
        if 0<=a<10 and 0<=b<10:
            yield a,b


def labeling(board,color):
    labels={}
    sizes=[]
    for r in range(10):
        for c in range(10):
            if board[r][c]!=color or (r,c) in labels:
                continue
            li=len(sizes)
            group=[(r,c)];labels[r,c]=li
            for r1,c1 in group:
                for a,b in neighbours(r1,c1):
                    if board[a][b]==color and (a,b) not in labels:
                        labels[a,b]=li;group.append((a,b))
            sizes.append(len(group))
    return labels,sizes


def preserving(board, direction):
    dr,dc=DRC[direction]
    for r in range(10):
        for c in range(10):
            if board[r][c]:
                a,b=r+dr,c+dc
                if 0<=a<10 and 0<=b<10 and not board[a][b]:
                    return False
    return True


def placer(board,r,c,dir):
    dr,dc=DRC[dir]
    while 0<=r+dr<10 and 0<=c+dc<10 and not board[r+dr][c+dc]:
        r+=dr;c+=dc
    return r,c


def audit(board,color,rank,acted):
    empty=[(r,c) for r in range(10) for c in range(10) if not board[r][c]]
    r,c=empty[rank-1]
    label,sizes=labeling(board,color)
    if len(sizes)<2:return (0,0,0,0)
    opts={}
    for d in DIR:
        if not preserving(board,d):continue
        a,b=placer(board,r,c,d)
        near={label[p] for p in neighbours(a,b) if p in label}
        sizes_here=[sizes[k] for k in near]
        delta=sum(sizes_here)**2-sum(v*v for v in sizes_here)
        opts[d]=delta
    peak=max(opts.values(),default=0)
    return (1, int(peak>0), int(peak>0 and opts.get(acted,0)==peak), int(peak>0 and acted not in opts))


def audit_case(data,actions):
    f,ranks=load(data)
    stats=[0,0,0,0]
    board=[[0]*10 for _ in range(10)]
    for i,d in enumerate(actions):
        empty=[(r,c) for r in range(10) for c in range(10) if not board[r][c]]
        r,c=empty[ranks[i]-1];board[r][c]=f[i]
        board=shifted(board,d)
        if i!=99:
            actual=audit(board,f[i+1],ranks[i+1],actions[i+1])
            for k,v in enumerate(actual):stats[k]+=v
    return stats


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--seeds',type=Path,required=True)
    p.add_argument('--inputs',type=Path,required=True)
    p.add_argument('--outputs',type=Path,required=True)
    p.add_argument('--out',type=Path,required=True)
    a=p.parse_args()
    with a.out.open('w',newline='') as g:
        output=csv.writer(g);output.writerow(('seed','arm','split_next_color','positive_realized_gate','best_preserving_taken','other_direction'))
        for i,s in enumerate(a.seeds.read_text().split()):
            data=(a.inputs/f'{i:04}.txt').read_bytes()
            for arm in ('control','merge','archived40'):
                actions=b''.join((a.outputs/arm/f'{i:04}.txt').read_bytes().split())
                assert len(actions)==100
                output.writerow([s,arm,*audit_case(data,actions)])

