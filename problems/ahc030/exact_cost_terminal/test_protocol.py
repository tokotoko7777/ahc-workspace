from benchmark import Judge
from math import floor, sqrt

def fixture():
    cells=[0]*100
    shapes=[(0,0),(0,1),(1,0),(1,1)]
    for y,x in shapes:
        cells[y*10+x]=2
    rs=["10 2 0.10","4 0 0 0 1 1 0 1 1","4 0 0 0 1 1 0 1 1","0 0","0 0",
        " ".join(map(str,cells)),
        " ".join("3.0" if i==2 else "0.0" for i in range(200))]
    return ("\n".join(rs)+"\n").encode()

s=Judge(fixture())
assert s.operate(b"q 1 0 0")==2
assert s.operate(b"a 1 0 0")==0
assert s.operate(b"# stats do not count") is None
mu=(2-4)*.1+4*.9
assert s.operate(b"q 2 0 0 0 1")==floor(mu+3*sqrt(2*.1*.9)+.5)
assert s.operate(b"a 4 0 0 0 1 1 0 1 1")==1
assert s.result()["score"]==2707107
try:s.operate(b"q 1 5 5")
except AssertionError:pass
else:raise AssertionError("extra command after success")
for A in (b"q 2 0 0 0 0",b"q 1 10 0",b"a 0",b"q 1 0",b"a 1 0 0 1 1"):
    try:Judge(fixture()).operate(A)
    except AssertionError:pass
    else:raise AssertionError("invalid operation accepted")
t=Judge(fixture())
assert t.operate(b"a 4 0 0 0 1 1 0 1 1")==1
assert t.result()["score"]==100000
print("Protocol: clip/round with indexed noise, wrong-answer fee, score floor, six invalid-operation checks.")
