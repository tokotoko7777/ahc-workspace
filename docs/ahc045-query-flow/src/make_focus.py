from pathlib import Path
import sys
r=Path(__file__).resolve().parent
base,name,mode=sys.argv[1:]
s=(r/(base+'.cpp')).read_text()
def f(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b)
f('#pragma GCC optimize("O3")\n','#pragma GCC optimize("O3")\n#define QF_FOCUS '+mode+'\n')
f('Clock::time_point start,Clock::time_point end,Issue issue,Tape* trace=nullptr) {',
  'Clock::time_point start,Clock::time_point end,Issue issue,Tape* trace=nullptr,const std::set<std::vector<int>>* skip=nullptr) {')
f('        if(!unique.insert(v).second)return;', '        if(skip&&skip->contains(v))return;\n        if(!unique.insert(v).second)return;')
f('static EarlyObservation045 initial_observe(', (r/'focus.inc').read_text()+'\nstatic EarlyObservation045 initial_observe(')
f('    const int cap=standard_cap-moved;', '''    int cover=0,mid=0;
    for(int g:m.sizes){if(2<=g&&g<=m.limit)cover+=g;if(2<=g&&g<=m.limit*2)mid+=g;}
    const bool short_only=m.limit<=6&&cover<400;
    int cap=short_only?std::min(24,standard_cap):standard_cap-moved;
    if constexpr(QF_FOCUS==4||QF_FOCUS==5){
        const char* c=std::getenv("QFLOW_MATCH_LENGTH");
        assert(c);
        cap=std::atoi(c);assert(0<=cap&&cap<=standard_cap);
    }''')
f('''    const auto u=iq045::plan<IQ_PLAN>(m,coarse,cap,out.seen,begin,max_time,[&](const auto& w){m.query(w,true);});
    out.used=u.queried;''','''    std::set<std::vector<int>> skip;int aimed=0,pivots=0;
    const auto start_obs=Clock::now();
    if constexpr(QF_FOCUS!=5){
        const int focus=short_only?cap:std::min(36,cap/3);
        auto jobs=focus045::propose(m,coarse,focus,std::min(max_time,begin+std::chrono::milliseconds(15)),m.limit>=6);
        for(auto& j:jobs){
            if(aimed>=focus||Clock::now()>=max_time)break;
            ++aimed;pivots+=j.pivots.size();
            auto ok=skip.insert(j.ids).second;assert(ok);
            for(int v:j.ids)++out.seen[v];
            m.query(j.ids,true);
        }
    }
    auto u=iq045::plan<IQ_PLAN>(m,coarse,cap-aimed,out.seen,begin,max_time,[&](const auto& w){m.query(w,true);},nullptr,&skip);
    out.used=m.used-q0;
#ifdef QFLOW_AUDIT
    std::cerr<<"QFINFO "<<aimed<<' '<<pivots<<' '<<short_only<<' '<<std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start_obs).count()<<'\\n';
#endif''')
f('''        const bool use=!IR_SCOPE||2*near_queryable>=model.n||
            (IQ_SCOPE==1&&model.m>=64&&model.limit>=7)||
            (IQ_SCOPE==2&&model.limit>=7);''','''        int medium=0;
        for(int g:model.sizes)if(2<=g&&g<=model.limit*2)medium+=g;
        const bool extension=medium>=model.n/3&&model.m>=2&&model.limit<=6;
        const bool use=!IR_SCOPE||2*near_queryable>=model.n||
            (IQ_SCOPE==1&&model.m>=64&&model.limit>=7)||
            (IQ_SCOPE==2&&model.limit>=7)||((QF_FOCUS>=2)&&extension);''')
if mode=='4':
    f('#define IR_EARLY 1','#define IR_EARLY 2')
    f('const auto max_time=std::min(m.stop-std::chrono::milliseconds(1250),begin+std::chrono::milliseconds(45));',
      'const auto max_time=m.stop-std::chrono::milliseconds(1250);')
q=r/(name+'.cpp')
if q.exists():assert q.read_text()==s
else:q.write_text(s)
