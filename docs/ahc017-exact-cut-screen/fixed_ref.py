from pathlib import Path
import sys
p=Path(__file__).resolve().parent
s=(p/'frozen.cpp').read_text()
i=s.index('static std::vector<int> search(Roads& r,const Graph& g')
assert 'namespace sparse17' in s[:i]
s=s[:i]+s[i:].replace('for(;SearchClock::now()<stop;){','for(;stats.proposals<AHC017_FIXED_PROPOSALS;){',1)
s=s.replace('const auto end=begin+std::chrono::milliseconds(AHC017_TOTAL_MS);','const auto end=begin+std::chrono::milliseconds(12000);')
Path(sys.argv[1]).write_text(s)
