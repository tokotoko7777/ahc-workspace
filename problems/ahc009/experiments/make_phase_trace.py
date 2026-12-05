from pathlib import Path
for v in ('grid-backward-gather','grid-score-pointer'):
 s=Path(v+'.cpp').read_text()
 t='''    double best_score=-1.0;'''
 r='''    double best_score=-1.0;
    const auto trace_start=std::chrono::steady_clock::now();
    struct PhaseSample { const char* name; int i; double wall,score; unsigned long long hash; };
    std::vector<PhaseSample> trace; trace.reserve(256);
    auto sample=[&](const char* name,int i,const std::vector<int>& route,double score) {
        unsigned long long hash=1469598103934665603ULL;
        for(int a:route) hash=(hash^unsigned(a+1))*1099511628211ULL;
        const auto elapsed=std::chrono::steady_clock::now()-trace_start;
        trace.push_back({name,i,std::chrono::duration<double,std::milli>(elapsed).count(),score,hash});
    };'''
 assert s.count(t)==1
 s=s.replace(t,r)
 s=s.replace('''    } while(std::next_permutation(directions.begin(),directions.end()));''','''    } while(std::next_permutation(directions.begin(),directions.end()));
    sample("G",0,best,best_score);''',1)
 s=s.replace('''    for(auto& seed:seeds) advance_seed(seed,10);''','''    for(auto& seed:seeds) advance_seed(seed,10);
    sample("S",0,best,best_score);''',1)
 t='''    const auto refine_stop=std::chrono::steady_clock::now()+std::chrono::milliseconds(225);'''
 s=s.replace(t,'    sample("C",0,best,best_score);\n'+t,1)
 t='''        score_and_consider(actions);
#else
        cache.build(initial,std::move(actions),transitions);
        for(int k=0;k<12'''
 assert s.count(t)==1
 s=s.replace(t,'''        const double polished=score_and_consider(actions);
        sample("P",0,actions,polished);
#else
        cache.build(initial,std::move(actions),transitions);
        for(int k=0;k<12''',1)
 s=s.replace('''    std::mt19937 search_rng(1909924);
    auto search=best;''','''    sample("L",0,best,best_score);
    std::mt19937 search_rng(1909924);
    auto search=best;''',1)
 s=s.replace('''            if(score>best_score) {best_score=score;best=search;}''','''            if(score>best_score) {best_score=score;best=search;sample("B",it,best,best_score);}''',1)
 t='''    for(int a:best) std::cout<<Maze::labels[a];'''
 assert s.count(t)==1
 s=s.replace(t,'''    sample("F",0,best,best_score);
    std::cerr.precision(12);
    for(const auto& row:trace)
        std::cerr<<row.name<<' '<<row.i<<' '<<row.wall<<' '<<row.score<<' '<<row.hash<<'\\n';
'''+t,1)
 Path(v+'-phase-trace.cpp').write_text(s)
