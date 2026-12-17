from pathlib import Path
import sys
p=Path(sys.argv[1]).read_text()
k='int main(int argc,char**argv) {'
assert p.count(k)==1 and p.endswith('#endif\n')
Path(sys.argv[2]).write_text(p.split(k)[0]+'\n#endif\n'+Path(__file__).with_name('partial_probe.inc').read_text())
