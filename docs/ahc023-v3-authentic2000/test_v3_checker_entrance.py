from pathlib import Path
from tempfile import TemporaryDirectory
from replay import replay
import subprocess,resource,json,argparse
premise='100 20 20 0\n'+('0'*20+'\n')*19+('0'*19+'\n')*20
p=argparse.ArgumentParser()
p.add_argument('--checker',required=True,type=Path)
p.add_argument('--vis',required=True,type=Path)
a=p.parse_args();checker=a.checker.resolve();vis=a.vis.resolve()
resource.setrlimit(resource.RLIMIT_CORE,(0,0))
examples=[
    ('plant_behind_after_harvesting_entrance','1 2\n3 4','1 0 0 1\n2 0 1 3',100),
    ('simultaneous_plant_and_harvest_through_entrance','1 2\n1 2','1 0 0 1\n2 0 1 1',100),
    ('plant_blocked_until_harvesting_phase','1 2\n2 3','1 0 0 1\n2 0 1 2',None),
    ('harvest_blocked_behind_immature_entrance','1 3\n1 2','1 0 0 1\n2 0 1 1',None),
]
records=[]
with TemporaryDirectory(prefix='v3-entrance-artificial-') as t:
    x=Path(t);(x/'cases'/'0000').mkdir(parents=True);(x/'in').mkdir()
    ip=(x/'in'/'0000.txt').resolve();op=(x/'cases'/'0000'/'out.txt').resolve()
    for name,data,acts,expect in examples:
        raw=(premise+'2\n'+data+'\n').encode();answer=('2\n'+acts+'\n').encode()
        ip.write_bytes(raw);op.write_bytes(answer)
        far=subprocess.run([checker,x,'1'],capture_output=True)
        native=subprocess.run([vis,ip,op],cwd=x,capture_output=True)
        try:r=replay(raw,answer)[0]
        except AssertionError:r=None
        if expect is not None:
            assert far.returncode==native.returncode==0
            assert int(far.stdout.split()[1])==r==expect and native.stdout==f'Score = {expect}\n'.encode()
        else:
            assert far.returncode!=0 and r is None, (name,far.returncode,r)
            assert native.stdout.splitlines()[:1]==[b'Score = 0'],(name,native.stdout,native.stderr)
        records.append(dict(case=name,independent_legal=far.returncode==0,python_legal=r is not None,
                            native_stdout=native.stdout.decode().splitlines(),score=expect))
print(json.dumps(records,indent=2))
