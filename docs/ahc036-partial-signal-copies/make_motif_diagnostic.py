from pathlib import Path
import sys
root=Path(__file__).parent
for src,out in zip(("solver.cpp","motif_challenger.cpp"),sys.argv[1:],strict=True):
 s=(root/src).read_text()
 s=s.replace('const auto end=Clock::now()+chrono::milliseconds(AHC036_BUDGET_MS);','const auto end=Clock::time_point::max();')
 Path(out).write_text(s)
