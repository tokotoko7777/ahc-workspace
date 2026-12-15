from pathlib import Path
p=Path(__file__).parent
for f in ('old.hpp','comb.hpp'):
    print(f'// {f}\n'+(p/f).read_text())
