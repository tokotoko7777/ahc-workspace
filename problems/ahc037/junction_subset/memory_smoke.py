#!/usr/bin/env python3
"""Per-process Linux peak RSS for one already used smoke input."""
import argparse
import os
from pathlib import Path

p=argparse.ArgumentParser()
p.add_argument("work",type=Path)
a=p.parse_args()
root=a.work.resolve()
for mode in ("heap","bare"):
    child=os.fork()
    if child==0:
        with (root/"in"/"0032.txt").open("rb") as src, open(os.devnull,"wb") as sink:
            os.dup2(src.fileno(),0);os.dup2(sink.fileno(),1);os.dup2(sink.fileno(),2)
            os.execv(root/mode,[str(root/mode)])
    _,status,usage=os.wait4(child,0)
    assert os.waitstatus_to_exitcode(status)==0
    print(f"{mode} peak-rss-kib={usage.ru_maxrss}")
