#!/usr/bin/env python3
"""Sequential, pinned official local tester; independent exact physical replay."""
import argparse,csv,hashlib,io,pathlib,re,resource,subprocess,time

REPLAY_FIELDS="score best_turn box_w box_h used eq_refs eq_valid eq_wrong eq_abs_bias eq_max_bias prefix packed proposals filter_updates n_dims sse_prior sse_after diag_variance".split()
SETS={"dev":(402603115,8),"holdout":(402604125,24),"edge":(402605154,6),"bare":(402605825,4)}
def check(seeds,seed):
    assert len(seeds)==len(set(seeds)) and set(seeds).isdisjoint(seed)
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("tools",type=pathlib.Path)
    ap.add_argument("run",type=pathlib.Path)
    ap.add_argument("groups",nargs="+")
    ap.add_argument("--cpu",default="7")
    ap.add_argument("--arms",default="incumbent,mixed,nominal,robust,post")
    ap.add_argument("--official-seeds",required=True,type=pathlib.Path)
    a=ap.parse_args()
    bin=a.run.resolve(); tool=a.tools.resolve(); official=set(map(int,a.official_seeds.read_text().split()))
    m=[i for s,n in SETS.values() for i in range(s,s+n)]
    check(m,official)
    arms=a.arms.split(",")
    pin=["taskset","-c",a.cpu] if a.cpu!="none" else []
    for grp in a.groups:
        seed_start,amount=SETS[grp]
        group=bin/grp
        group.mkdir(exist_ok=True,parents=True)
        seeds=list(range(seed_start,seed_start+amount))
        (group/"seeds.txt").write_text("".join(f"{seed}\n" for seed in seeds))
        args=["--N","100","--T","400","--sigma","10000"] if grp=="edge" else []
        meta=subprocess.check_output([str(tool/"gen"),str(group/"seeds.txt"),"--verbose","--dir",str(group/"in")]+args,text=True,stderr=subprocess.PIPE)
        meta=list(csv.DictReader(io.StringIO(meta)))
        fields="set seed file N T sigma input_sha256 arm wall_s total_user_s total_sys_s official prefix_sha256 output_sha256".split()+REPLAY_FIELDS
        with (group/"results.csv").open("w",newline="") as fh:
            writer=csv.DictWriter(fh,fieldnames=fields);writer.writeheader()
            for i,row in enumerate(meta):
                fi=group/"in"/(row["file"]+".txt")
                inp=fi.read_bytes()
                local={}
                mixed_local=set()
                prefix=min(24,max(4,int(row["T"])//4))
                for arm in arms[i%len(arms):]+arms[:i%len(arms)]:
                    before=resource.getrusage(resource.RUSAGE_CHILDREN); start=time.perf_counter()
                    p=subprocess.run(pin+[str(tool/"tester"),str(bin/arm)],input=inp,stdout=subprocess.PIPE,stderr=subprocess.PIPE,timeout=6,check=True)
                    dt=time.perf_counter()-start; after=resource.getrusage(resource.RUSAGE_CHILDREN)
                    mo=re.findall(rb"(?m)^Score = (\d+)\r?$",p.stderr)
                    assert len(mo)==1 and int(mo[0])>0,(grp,row,arm,p.stderr[-400:])
                    output=group/f'{row["file"]}-{arm}.out'
                    diagnostics=group/f'{row["file"]}-{arm}.stderr'
                    output.write_bytes(p.stdout);diagnostics.write_bytes(p.stderr)
                    r=subprocess.check_output(pin+[str(bin/"replay"),str(fi),str(output),str(diagnostics)],text=True)
                    record=dict(zip(REPLAY_FIELDS,r.strip().split(","),strict=True))
                    assert int(record["score"])==int(mo[0]),(grp,row,arm,record,int(mo[0]))
                    assert int(record["used"])==int(row["N"])*int(row["T"]),(grp,row,arm)
                    sha=lambda x:hashlib.sha256(x).hexdigest()
                    phase=sha(b"".join(p.stdout.splitlines(keepends=True)[:prefix*(1+int(row["N"]))]))
                    if arm not in ("mixed","fast","suffix","fresh"):
                        assert not local or phase in local.keys(),(grp,row,arm,phase,local)
                        local[phase]=True
                    if arm in ("mixed","fast","suffix","fresh"):
                        assert not mixed_local or phase in mixed_local,(grp,row,arm,phase,mixed_local)
                        mixed_local.add(phase)
                    result={"set":grp,**row,"input_sha256":sha(inp),"arm":arm,"wall_s":f"{dt:.6f}","total_user_s":f"{after.ru_utime-before.ru_utime:.6f}","total_sys_s":f"{after.ru_stime-before.ru_stime:.6f}","official":int(mo[0]),"prefix_sha256":phase,"output_sha256":sha(p.stdout),**record}
                    writer.writerow(result);fh.flush()
                    print(f'{grp}/{row["file"]} {arm:9} {int(mo[0]):>9} {dt:.4f}s ({record["eq_refs"]} eq/{record["eq_wrong"]} wrong)',flush=True)
if __name__=="__main__":main()
