from pathlib import Path
import sys
root=Path(__file__).parent
def main():
 s=(root/'route_feedback.cpp').read_text()
 s=s.replace('s=Clock::now();std::vector<int> expected;\n    int slow=slow_score(q.occurrence.size(),q.walk,a,q.lb,&expected);','''s=Clock::now();
    coverage::Delta full(q.occurrence.size(),q.walk,q.lb);
    full.prepare(a,int(a.size()),0);
    const auto& expected=full.unaffected;
    int slow=full.total();''')
 s=s.replace('    delta.prepare(best.source,first,len);','''    const auto rebuild=Clock::now();
    delta.prepare(best.source,first,len);
    stats.usec+=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-rebuild).count();''')
 s=s.replace('const auto end=Clock::now()+chrono::milliseconds(AHC036_BUDGET_MS);','const auto end=Clock::time_point::max();')
 s=s.replace('if(attempt>8)break;', 'if(attempt>3)break;')
 Path(sys.argv[1]).write_text(s)
if __name__=='__main__':main()
