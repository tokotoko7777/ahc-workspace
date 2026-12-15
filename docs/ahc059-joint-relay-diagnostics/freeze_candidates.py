from pathlib import Path
p=Path(__file__).parent
s=(p/"research_core.cpp").read_text()
for name,mode,keep in [("candidate_rotation",10,25),("candidate_slack",10,0),("candidate_reversible",3,25)]:
 (p/(name+".cpp")).write_text(f"#define REPAIR_MODE {mode}\n#define REPAIR_RESERVE {keep}\n"+s)
old=(p/"incumbent.cpp").read_text()
a="for(int k=0;k<24&&micros()<deadline;++k)"
assert old.count(a)==1
(p/"incumbent_more.cpp").write_text(old.replace(a,"for(int k=0;k<128&&micros()<deadline;++k)"))
