"""Reassemble each actual trial by replacing blocks in the immutable previous source."""
from pathlib import Path
import subprocess,sys,os
root=Path(__file__).resolve().parent.parent
tool=root/'src/create.py'
recipes={
    'old_audit':'','fast':'IQ_PLAN=1','shadow':'IQ_PLAN=1 IR_EARLY=2',
    'wave':'IQ_PLAN=2','witness':'IQ_PLAN=3','speed':'IQ_FASTER=1',
    'twice':'IQ_FASTER=1 IQ_PRESSURE=1','heavy':'IQ_FASTER=1 IQ_PRESSURE=2',
    'broad':'IQ_FASTER=1 IQ_PRESSURE=2 IR_SCOPE=0',
    'broad_shadow':'IQ_FASTER=1 IQ_PRESSURE=2 IR_SCOPE=0 IR_EARLY=2',
    'scope':'IQ_PLAN=1 IQ_SCOPE=1 IQ_PRESSURE=2 IQ_FASTER=1 IQ_V3=1',
    'diverse':'IQ_PLAN=4 IQ_SCOPE=1 IQ_PRESSURE=2 IQ_FASTER=1 IQ_V3=1',
    'reserve':'IQ_PLAN=1 IQ_SCOPE=1 IQ_PRESSURE=4 IQ_FASTER=1 IQ_V3=1',
    'fused':'IQ_PLAN=4 IQ_SCOPE=1 IQ_PRESSURE=4 IQ_FASTER=1 IQ_V3=1',
    'full':'IQ_PLAN=1 IQ_SCOPE=2 IQ_PRESSURE=4 IQ_FASTER=1 IQ_V3=1',
    'reask':'IQ_PAIR=1 IQ_PLAN=4 IQ_SCOPE=1 IQ_PRESSURE=4 IQ_FASTER=1 IQ_V3=1',
    'reask_nop':'IQ_PAIR=2 IQ_PLAN=4 IQ_SCOPE=1 IQ_PRESSURE=4 IQ_FASTER=1 IQ_V3=1',
    'nominee':'IQ_PLAN=4 IQ_SCOPE=2 IQ_PRESSURE=4 IQ_FASTER=1 IQ_V3=1',
}
if __name__=='__main__':
    for arm,args in recipes.items():
        subprocess.run([sys.executable,tool,arm,*args.split()],check=True,cwd=root)
    subprocess.run([sys.executable,root/'tests/make_shadow.py','nominee','match'],cwd=root,check=True)
    subprocess.run(['sha256sum','-c','history/sources.sha256'],cwd=root,check=True)
