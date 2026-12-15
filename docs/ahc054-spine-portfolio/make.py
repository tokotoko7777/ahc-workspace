from pathlib import Path
P=Path(__file__).resolve().parent
src=(P/'incumbent.cpp').read_text()
inc=(P/'folded.inc').read_text()
src=src.replace('static int act(Clock::time_point begin) {',inc+'\nstatic int act(Clock::time_point begin) {')
src=src.replace('const auto deadline=begin+chrono::milliseconds(AHC054_MS);','const auto deadline=begin+chrono::milliseconds(AHC054_PORT_MS);')
src=src.replace('int steps=0,opened=0,','fold54::Report report;\n  int steps=0,opened=0,')
src=src.replace('w.saved=static_portfolio(p,spine,move(base),deadline,port,simulated,AHC054_MODE==5);','w.saved=fold54::choose(p,spine,base,deadline,report);')
src=src.replace('if(AHC054_TRACE) {','if(AHC054_TRACE) {\n    cerr<<"P "<<report.possible<<\' \'<<report.near<<\' \'<<report.pairs<<\' \'<<report.trials<<\' \'<<report.simulations<<\' \'<<report.selected<<\' \'<<report.length<<\' \'<<report.detour<<\'\\n\';')
(P/'candidate.cpp').write_text(src)
