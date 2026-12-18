from pathlib import Path
s=Path('portfolio-solver.cpp').read_text()
def sub(a,b):
    global s
    assert s.count(a)==1,(a,s.count(a))
    s=s.replace(a,b)
sub('    int mode=0,budget_ms=','    int portfolio_probe_extra=0;\n    int mode=0,budget_ms=')
a='        const int plain_end=std::min(work+EXTRA_FINAL+(M>2?APPEND_WINDOW:0),256);'
sub(a,'        const int plain_end=std::min(work+EXTRA_FINAL+(M>2?APPEND_WINDOW+portfolio_probe_extra:0),256);')
Path('portfolio-probe-source.cpp').write_text(s)
