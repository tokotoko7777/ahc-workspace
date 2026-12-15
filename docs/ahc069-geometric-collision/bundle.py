from pathlib import Path
p=Path(__file__).parent
for n in ('base.hpp','policy.hpp'):print(f'// {n}\n'+(p/n).read_text())
