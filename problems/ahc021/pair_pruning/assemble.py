from pathlib import Path
import sys

base,polish,runner,out=map(Path,sys.argv[1:])
s=base.read_text()
def edit(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b,1)

edit("PyramidResult solve_case(const std::array<int, CELL_COUNT>& input,\n                         int width) {",
     """struct BudgetReached {};
PyramidResult solve_case(const std::array<int, CELL_COUNT>& input,int width,
    std::chrono::steady_clock::time_point deadline=std::chrono::steady_clock::time_point::max()) {""")
edit("  const int advanced = beam.run_with_key(CELL_COUNT);",
     """  int advanced=0;
  while(advanced<CELL_COUNT) {
    if(std::chrono::steady_clock::now()>=deadline)throw BudgetReached{};
    if(!beam.step_with_key())break;
    ++advanced;
  }""")
assert s.count("int main() {")==1
s=s[:s.index("int main() {")]+polish.read_text()+"\n"+runner.read_text()
out.write_text(s)
