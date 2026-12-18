from pathlib import Path
s=Path('rival-cache-v2.cpp').read_text()
a='    int choose(int turn,[[maybe_unused]] std::chrono::steady_clock::time_point deadline) {'
assert s.count(a)==1
s=s.replace(a,'    std::vector<std::pair<double,int>> observed_order;\n'+a)
a='        if(mode>0)return ledger(ranked,probs,turn,deadline);'
assert s.count(a)==1
s=s.replace(a,'        observed_order=ranked;\n        if(mode==-9)return ranked[0].second;\n'+a)
Path('frontier-probe.cpp').write_text(s)
