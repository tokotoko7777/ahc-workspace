"""Artificial only; never read run/v1-authentic2000 during this test."""
from pathlib import Path
import resource,subprocess,tempfile
w=20
program=Path('run/independent-authentic-v1-bfs').resolve()
def no_cores():
    resource.setrlimit(resource.RLIMIT_CORE,(0,0))
with tempfile.TemporaryDirectory(prefix='auth-check-toy-',dir='run') as tmp:
    root=Path(tmp)
    (root/'in').mkdir()
    (root/'cases/0000').mkdir(parents=True)
    vertical=['1'*(w-1)+'0' if y%2==0 else '0'+'1'*(w-1) for y in range(w-1)]
    horizontal=['0'*(w-1)]*w
    (root/'in/0000.txt').write_text('\n'.join(['100 20 20 0',*vertical,*horizontal,'2','1 3','3 4'])+'\n')
    out=root/'cases/0000/out.txt'
    out.write_text('2\n1 0 1 1\n2 0 2 1\n') # plant distal first even though listed second
    a=subprocess.run([program,root,'1'],capture_output=True,text=True,check=True,preexec_fn=no_cores)
    assert a.stdout=='0000 125 2 5\n',a.stdout
    out.write_text('2\n1 0 1 1\n2 0 2 2\n') # path now blocked by job 1
    b=subprocess.run([program,root,'1'],capture_output=True,text=True,preexec_fn=no_cores)
    assert b.returncode!=0 and 'dep[v]>=0' in b.stderr
    out.write_text('2\n1 0 1 1\n1 0 2 1\n')
    c=subprocess.run([program,root,'1'],capture_output=True,text=True,preexec_fn=no_cores)
    assert c.returncode!=0 and 'used[id]' in c.stderr
print('Score 125, order-independent legality, blocked planting and duplicate-ID rejection.')
