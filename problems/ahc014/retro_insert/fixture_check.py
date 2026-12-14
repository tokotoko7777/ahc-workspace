"""Run the two chronology regression boards through the official vis."""
import sys
from pathlib import Path
import tempfile
import subprocess
from compare import replay

tests=[
    (
        [(4,2),(4,5),(0,5),(3,1),(2,0),(1,1)],
        (0,2,4,2,4,5,0,5),(2,2,3,1,2,0,1,1),True,
    ),
    (
        [(1,2),(7,2),(7,6),(6,5),(3,8),(0,5)],
        (1,6,1,2,7,2,7,6),(3,2,6,5,3,8,0,5),False,
    )
]
vis=Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory(prefix='rectjoin-fixtures-') as d:
    folder=Path(d);board=folder/'in.txt';out=folder/'out.txt'
    for i,(marks,a,b,both) in enumerate(tests):
        data='11 '+str(len(marks))+'\n'+''.join(f'{x} {y}\n' for x,y in marks)
        board.write_text(data)
        for label,ops,expected in [('A',[a],True),('B',[b],True),('AB',[a,b],both),('BA',[b,a],False)]:
            answer=str(len(ops))+'\n'+''.join(' '.join(map(str,s))+'\n' for s in ops)
            out.write_text(answer)
            official=subprocess.run([vis,board,out],cwd=folder,check=True,capture_output=True,text=True).stdout.strip()
            try:
                finite=replay(data,answer)
            except ValueError:
                assert not expected and official.startswith('Score = 0\n'),(i,label,official)
            else:
                assert expected and official==f"Score = {finite['score']}",(i,label,official,finite)
            print(i,label,expected,official.replace('\n','; '))

