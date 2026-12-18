from pathlib import Path
import json,sys,hashlib
D=Path(sys.argv[1]);T=D/'receipt_refill'
source=(T/'KNOWN12.json').read_bytes()
j=json.loads(source)
assert len(j)==12 and len({r['entry']['sha256'] for r in j})==12
small=sorted([x for x in j if int(x['entry']['L'])<=6],key=lambda z:z['entry']['sha256'])
high=[x for x in j if int(x['entry']['L'])>=8]
assert len(small)==4 and len(high)==8
def m(z):return int(z['entry']['M'])
def L(z):return int(z['entry']['L'])
def sha(z):return z['entry']['sha256']
selection=small+[min(high,key=m),max(high,key=m),max(high,key=L),min(high,key=sha)]
assert len({x['name'] for x in selection})==8
prior=(T/'LOGICAL12.json').read_bytes()
rules={x['case']:x for x in json.loads(prior)['cases']}
data=[]
for x in selection:
    z=x['entry'];r=rules[x['name']]
    assert x['origin'] in ('dev','repeat2_inputs')
    assert r['input_sha']==z['sha256']
    assert r['verified_expanded_dialogue']
    assert r['modes']['base']['mode']==0
    data.append({"name":x['name'],"origin":x['origin'],"split":z['split'],"file":z['file'],
                 "M":m(x),"L":L(x),"flags":z.get('flags',[]),"input_sha":sha(x),
                 "archived_base_out_sha":r['modes']['base']['published'],
                 "archived_base_final_sha":r['modes']['base']['final_bytes_sha'],
                 "archived_score":r['modes']['base']['score'],
                 "archived_queries":r['modes']['base']['Qwarn']})
print(json.dumps({"source_manifest":hashlib.sha256(source).hexdigest(),
                  "archived_reference":hashlib.sha256(prior).hexdigest(),
                  "cases":data},indent=2))
