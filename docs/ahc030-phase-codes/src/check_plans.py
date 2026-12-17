import json,sys
from pathlib import Path
def load(p):
    d={}
    for f in Path(p).glob('*.json'):
        x=json.loads(f.read_text());del x['cpu_ms'];d[f.name]=x
    assert len(d)==18
    return d
assert load(sys.argv[1])==load(sys.argv[2]),'public plan differs (CPU excluded)'
print('18 independently re-created public plans; all masks, sizes and prior statistics match')
