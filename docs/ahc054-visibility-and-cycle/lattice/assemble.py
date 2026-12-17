from pathlib import Path
p=Path(__file__).resolve().parent
a=(p.parent/'local/incumbent.cpp').read_text();entry='int main(){return online54::act(Clock::now());}\n'
assert a.endswith(entry)
(p/'pilot.cpp').write_text(a[:-len(entry)]+(p/'replay.inc').read_text()+(p/'study.inc').read_text())
