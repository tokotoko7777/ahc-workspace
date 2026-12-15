from pathlib import Path
import sys
root=Path(__file__).parent
s=(root/'route_feedback.cpp').read_text()
s=s.replace('const auto end=Clock::now()+chrono::milliseconds(AHC036_BUDGET_MS);','const auto end=Clock::time_point::max();')
Path(sys.argv[1]).write_text(s)
