from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('input',type=Path);p.add_argument('output',type=Path)
a=p.parse_args();s=a.input.read_text()
x='    std::cout<<std::flush;\n#ifdef QFLOW_AUDIT'
assert s.count(x)==1
s=s.replace(x,'    std::cout<<std::flush;\n'
            '    std::cerr<<"FOCUS_MARGIN "<<std::chrono::duration_cast<std::chrono::microseconds>(model.stop-certified_mst::Clock::now()).count()<<\'\\n\';\n'
            '#ifdef QFLOW_AUDIT')
a.output.write_text(s)

