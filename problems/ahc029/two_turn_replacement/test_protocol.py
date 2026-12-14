"""Protocol fixtures: legal flush script, level, slots, and illegal cases."""
from benchmark import replay

case=b"""2 2 2 3
3 7
5 11
1 20
5 8
4 9
4 9
4 9
4 9
4 0
1 5
0 1 0
0 20 99
0 1 0
0 3 3
0 1 0
0 4 4
"""
correct=b"0 0\n0\n1 0\n1\n1 0\n0\n"
r=replay(case,correct)
assert r["score"]==52 and r["level"]==1 and r["finished"]==3 and r["canceled"]==0
for z in (correct.replace(b"1 0",b"1 1",1),correct.replace(b"0 0\n0",b"0 0\n1",1),
          correct+b"0\n",correct.replace(b"1 0",b"2 0",1)):
    try:replay(case,z)
    except (AssertionError,ValueError):pass
    else:raise AssertionError("illegal action accepted")
print("fixture: 52 cash; 4 malformed/illegal transcripts rejected.")
