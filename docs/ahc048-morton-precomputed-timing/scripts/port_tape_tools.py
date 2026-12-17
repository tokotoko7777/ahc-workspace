#!/usr/bin/env python3
"""Mechanically port pinned native I/O/lock/readback paths; writes Python source only."""
import argparse
from hashlib import sha256
from pathlib import Path

NATIVE={
    'run_native_window.py':'270a26526107240d7c9b41f0cc650bb271fd57464b8be4dcff77ec5e66e4193b',
    'summarize_native.py':'214518770bd91ffb457f51bde69b19ba35db0f704332fc885836c73a87ea303d',
}
def need(ok,msg):
    if not ok: raise ValueError(msg)
def swap(src,old,new):
    need(src.count(old)==1,'expected one anchor: '+old)
    return src.replace(old,new)
def old(directory,filename):
    blob=(directory/filename).read_bytes()
    need(sha256(blob).hexdigest()==NATIVE[filename],'native port source changed: '+filename)
    return blob.decode('utf8')
def port_run(s):
    s=swap(s,'import native_common as c','import tape_common as c')
    s=swap(s,"SCOPE = 'AHC048 artificial native-live only; not contest time, score or representative external hardware'",
           "SCOPE = 'AHC048 six artificial precomputed tape-live only; not contest time or adoption'")
    s=swap(s,'def run_child(stage,out,fd,wake,job,deadline):\n    relative=job[\'command\']',
           'def run_child(stage,out,fd,wake,job,deadline):\n    c.need_eligible_job(job)\n    relative=job[\'command\']')
    s=swap(s,"'frozen_native_total':len(jobs)","'frozen_precomputed_tape_total':len(jobs)")
    s=swap(s,"print('native runner blocked: '+str(exc),file=sys.stderr)",
           "print('precomputed tape runner blocked: '+str(exc),file=sys.stderr)")
    return s
def port_summary(s):
    s=swap(s,'import native_common as c','import tape_common as c\nfrom tape_descriptive import check_ref, describe')
    s=swap(s,"SCOPE='artificial q16, exact nearest-neighbor native-live; no contest inference'\n"
             "WALL_BAR=F(97,100)\nSTRESS_BAR=F(110,100)\nCPU_BAR=F(1)",
           "SCOPE='artificial q16, exact nearest-neighbor precomputed tape-live; no contest inference or adoption gate'")
    s=s[:s.index('def med(')]+s[s.index('def mono('):]
    s=swap(s,"    for record,k in zip(records,expected):\n        s,f=mono(record['start']),mono(record['finish'])",
           "    for record,k in zip(records,expected):\n        c.need_eligible_job(k)\n        s,f=mono(record['start']),mono(record['finish'])")
    s=swap(s,"return {**combine(logs),'proof':proof}","return {**describe(logs),'proof':proof}")
    s=swap(s,"    p.add_argument('window',nargs='*',type=Path)\n    a=p.parse_args()",
           "    p.add_argument('window',nargs='*',type=Path)\n"
           "    p.add_argument('--native-summary',type=Path)\n"
           "    p.add_argument('--native-summary-sha')\n"
           "    a=p.parse_args()")
    s=swap(s,"    print(json.dumps(out,ensure_ascii=False,sort_keys=True,indent=2))",
           """    if a.native_summary is not None or a.native_summary_sha is not None:
        try:
            c.need(out['status']=='complete_descriptive','tape data incomplete')
            c.need(a.native_summary is not None and a.native_summary_sha is not None and
                   re.fullmatch(r'[0-9a-f]{64}',a.native_summary_sha) is not None,'need both native file and its SHA')
            c.need(c.sha(a.native_summary)==a.native_summary_sha,'native summary hash mismatch')
            previous=c.strict_json(a.native_summary)
            c.need(c.sha(a.native_summary)==a.native_summary_sha,'native summary changed while reading')
            out['native_reference']=check_ref(previous,a.native_summary_sha,out)
        except (ValueError,OSError,KeyError,TypeError,ZeroDivisionError) as e:
            out['native_reference']={'status':'unavailable; precomputed results unchanged','reason':str(e)}
    print(json.dumps(out,ensure_ascii=False,sort_keys=True,indent=2))""")
    return s
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('pinned_native_scripts',type=Path)
    p.add_argument('destination',type=Path)
    a=p.parse_args()
    outputs={'run_tape_window.py':port_run(old(a.pinned_native_scripts,'run_native_window.py')),
             'summarize_tape.py':port_summary(old(a.pinned_native_scripts,'summarize_native.py'))}
    for name,data in outputs.items():
        path=a.destination/name
        if path.exists(): need(path.read_bytes()==data.encode('utf8'),'generated port drift: '+name)
        else:
            with path.open('xb') as f: f.write(data.encode('utf8'))

if __name__=='__main__':main()
