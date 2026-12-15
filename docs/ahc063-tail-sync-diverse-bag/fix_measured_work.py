from pathlib import Path
p=Path(__file__).resolve().parent/'candidate.cpp'
s=p.read_text()
x='''                const auto lim=std::min(end,Clock::now()+std::chrono::milliseconds(21));
                any|=window_reorder(p,t.i,t.j,rng,lim,23);'''
assert s.count(x)==1
p.write_text(s.replace(x,'''#ifdef FIXED_WORK
                const auto lim=end;
#else
                const auto lim=std::min(end,Clock::now()+std::chrono::milliseconds(21));
#endif
                any|=window_reorder(p,t.i,t.j,rng,lim,23);'''))
