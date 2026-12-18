"""Construct invented 20x20 fields and exercise entrance reachability."""
import pathlib
import subprocess
import sys
import tempfile
checker=pathlib.Path(sys.argv[1]).resolve()
cases=[
    ('accepted_entrance','2\n1 3\n1 4\n','2\n1 0 0 1\n2 0 1 1\n',175),
    ('blocked_harvest','2\n1 4\n1 3\n','2\n1 0 0 1\n2 0 1 1\n',None),
    ('blocked_planting','2\n1 4\n2 5\n','2\n1 0 0 1\n2 0 1 2\n',None),
    ('same_deadline_entrance_first','2\n1 3\n1 3\n','2\n1 0 0 1\n2 0 1 1\n',150)
]
for name, crops, plan, score in cases:
    with tempfile.TemporaryDirectory() as d:
        d=pathlib.Path(d)
        (d/'in').mkdir()
        (d/'cases/0000').mkdir(parents=True)
        (d/'in/0000.txt').write_text('100 20 20 0\n'+('0'*20+'\n')*19+('0'*19+'\n')*20+crops)
        (d/'cases/0000/out.txt').write_text(plan)
        r=subprocess.run([str(checker),str(d),'1'],cwd=d,capture_output=True,text=True)
        if score is None:
            assert r.returncode!=0 and ('dep[v]>=0' in r.stderr or 'done[id]>d' in r.stderr), (name,r)
        else:
            assert not r.returncode and int(r.stdout.split()[1])==score,(name,r)
        print(name,'accepted, exact score' if score is not None else 'correctly rejected',score or '')
