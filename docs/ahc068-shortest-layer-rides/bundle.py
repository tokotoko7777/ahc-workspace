from pathlib import Path
p=Path(__file__).parent
print('#pragma GCC optimize("O3")')
for f in ('engine.hpp','sweep.hpp'): print(f'// {f}\n'+(p/f).read_text())
