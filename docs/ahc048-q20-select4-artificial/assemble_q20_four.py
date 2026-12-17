#!/usr/bin/env python3
"""Assemble a separate four-support artificial TU; never edit the three-support source."""
import argparse
import hashlib
from pathlib import Path

SOURCE_PINS = {
    "q20_u_wrap_port.cpp": "edf6ae13a1bba88b1984ea67d7e4882e941974c18370bf639c903416f4cc14ae",
    "q20_u_wrap.py": "a97c846837d3196ee9c079e60b470a74f12b9344f9bf9f59986184ed1e21405a",
    "verify_q20_u_wrap_port.py": "5164f7615269b8d61c28ff0375d2fbf28c73448572395db87d21cd9ac2eaf2ea",
}


def req(v, name):
    if not v:
        raise AssertionError(name)


def sha(b):
    return hashlib.sha256(b).hexdigest()


def pin(root, name):
    b = (root / name).read_bytes()
    req(sha(b) == SOURCE_PINS[name], ("source pin", name))
    return b.decode("utf-8")


def change(s, a, b, times=1):
    req(s.count(a) == times, ("non-unique patch", a, times, s.count(a)))
    return s.replace(a, b)


def native_source(art, fragment):
    s = pin(art, "q20_u_wrap_port.cpp")
    edits = [
        ("// 27 U-shaped lanes, full two-lot crossing, shared Q10(even) and Q20 physics.",
         "// 27 U-shaped lanes: isolated four-support experiment. Original three-support TU unchanged."),
        ("std::array<int,3> k={-1,-1,-1}, w={-1,-1,-1};",
         "std::array<int,4> k={-1,-1,-1,-1}, w={-1,-1,-1,-1};"),
        ("return {n,k,w};","return {n,{k[0],k[1],k[2],-1},{w[0],w[1],w[2],-1}};"),
        ("need(1<=r.n&&r.n<=3,","need(1<=r.n&&r.n<=4,"),
        ("int mixed=0,direct=0,w=0,retired=0,first=0,reload=0,peak=0,max_wrap=0;",
         "int mixed=0,direct=0,w=0,retired=0,first=0,reload=0,peak=0,max_wrap=0,four=0,support=0;"),
        ("            ++m.mixed;\n            int nwrap=0;",
         "            ++m.mixed;m.four+=(r.n==4);m.support+=r.n;\n            int nwrap=0;"),
        ("need(peak<=K+3&&peak<=S", "need(peak<=K+r.n&&peak<=S"),
        ("std::array<Attach,12>", "std::array<Attach,16>",2),
        ("            cup.attach=int(ops.size());",
         "            need(n<=14,\"proved pending-attachment bound\");\n            cup.attach=int(ops.size());"),
        ("bits<=K&&m.half_made+m.half_used<=2*m.mixed+2*m.w",
         "bits<=K&&m.half_made+m.half_used<=2*m.mixed+2*m.four+2*m.w"),
        ("need(m.visits<=3*m.mixed+m.w&&m.left<=2*m.visits-m.retired",
         "need(m.support<=3*m.mixed+m.four&&m.visits==m.support+m.w&&m.left<=2*m.visits-m.retired"),
        ("const int bound=2*H+15*m.mixed+3*K+7*m.w;",
         "const int bound=2*H+15*m.mixed+8*m.four+3*K+7*m.w;"),
        ("Recipe read_recipe(int K){","Recipe read_recipe(int K,int arity=3){"),
        ("&&1<=x.n&&x.n<=3,","&&1<=x.n&&x.n<=arity,"),
        ("int streams(){",fragment+"\nint streams(){"),
        ('need(tag=="Q20_WRAP_TAPE_V1"||tag=="Q20_WRAP_STUDY_V1","artificial stream tag");',
         'need(tag=="Q20_WRAP_TAPE_V1"||tag=="Q20_WRAP_STUDY_V1"||tag=="Q20_WRAP4_TAPE_V1"||\n'
         '         tag=="Q20_WRAP4_NEAREST_V1"||tag=="Q20_WRAP4_CHOOSE_V1","artificial stream tag");'),
        ('if(tag=="Q20_WRAP_TAPE_V1"){',
         'if(tag=="Q20_WRAP4_NEAREST_V1"){four_find(name,K,H);}\n'
         '        else if(tag=="Q20_WRAP4_CHOOSE_V1"){four_choose(name,K,H,T);}\n'
         '        else if(tag=="Q20_WRAP_TAPE_V1"||tag=="Q20_WRAP4_TAPE_V1"){'),
        ("for(int i=0;i<H;++i)tape.push_back(read_recipe(K));",
         'for(int i=0;i<H;++i)tape.push_back(read_recipe(K,tag=="Q20_WRAP4_TAPE_V1"?4:3));'),
    ]
    for e in edits:
        s = change(s,*e)
    return s


def python_source(art):
    s = pin(art,"q20_u_wrap.py")
    edits = [
        ("1<=len(r)<=3 ", "1<=len(r)<=4 "),
        ('need(peak<=self.K+3,"stock concurrency theorem")',
         'need(peak<=self.K+len(recipe),"stock concurrency theorem")'),
        ('            prepare_i=len(self.op)',
         '            need(len(pending)<=14,"proved pending-attachment bound")\n            prepare_i=len(self.op)'),
        ('        a=self.stats; H=len(self.log); M=a["mixed"]',
         '        a=self.stats; H=len(self.log); M=a["mixed"]; F4=sum(len(z["recipe"])==4 for z in self.log)\n'
         '        support=sum(len(z["recipe"]) for z in self.log if len(z["recipe"])>1)'),
        ('a["half_made"]+a["halves_used"]<=2*M+2*B','a["half_made"]+a["halves_used"]<=2*M+2*F4+2*B'),
        ('req_left<=3*M+B','req_left==support+B and support<=3*M+F4'),
        ('bound=2*H+15*M+3*self.K+7*B','bound=2*H+15*M+8*F4+3*self.K+7*B'),
        ('need(len(expected_peak)<=self.K+3,','need(len(expected_peak)<=self.K+len(t["recipe"]),'),
    ]
    for e in edits:
        s = change(s,*e)
    return s


def io_source(art):
    s = pin(art,"verify_q20_u_wrap_port.py")
    s = change(s,"from q20_u_wrap import","from q20_u_wrap4_ref import")
    return change(s,"1<=n<=3 and 0<=d<=6 and 0<=e<=6","1<=n<=4 and 0<=d<=8 and 0<=e<=8")


def parts(art,fragment):
    return {
        "q20_u_wrap4_study.cpp":native_source(art,fragment),
        "q20_u_wrap4_ref.py":python_source(art),
        "verify_q20_u_wrap4_io.py":io_source(art),
    }


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--art",type=Path,required=True)
    ap.add_argument("--fragment",type=Path,required=True)
    ap.add_argument("--dest",type=Path,required=True)
    o = ap.parse_args()
    for name,value in parts(o.art,o.fragment.read_text(encoding="utf-8")).items():
        b = value.encode("utf-8")
        # Never mutate existing staged sources.
        with (o.dest / name).open("xb") as fp:
            fp.write(b)
        print(sha(b),name)


if __name__=="__main__":
    main()
