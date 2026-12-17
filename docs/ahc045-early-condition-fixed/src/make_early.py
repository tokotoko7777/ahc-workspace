from pathlib import Path
p=Path(__file__).resolve().parent
original=(p/'incumbent.cpp').read_text()
source=(p/'hub-wire.cpp').read_text()
# Shared first 56 updates, then additional updates from the exact same optimizer.
start=original.index('void latent(')
g=original.index(') {\n    const auto began=',start)+3
d=1
for j in range(g+1,len(original)):
    if original[j]=='{':d+=1
    if original[j]=='}':
        d-=1
        if d==0:break
long=original[start:j+1].replace('void latent(','void latent_long(',1)
long=long.replace('const int step_limit=panel?56:LATENT_STEPS;', 'const int step_limit=panel?112:LATENT_STEPS;')
long=long.replace('const float eta=0.021f*(1.0f-0.71f*it/step_limit);',
                  'const float eta=0.021f*(1.0f-0.71f*std::min(it,56)/56.0f);')
idx=source.index('namespace wire045')
source=source[:idx]+long+'\n'+source[idx:]
a=source.index('void solve(Model&')
b=source.index('\n}\nint main(',a)
source=source[:a]+'''void solve(Model& m,const EarlyObservation045& early,const std::vector<ahc045_axis::BoundingBox>& box,
           const G& groups,int mode){
    PriorRegroup engine(m);
    G g=groups;
    EarlyObservation045 repl=early;
    const std::string arm=mode==0?"stock":mode==1?"long":mode==2?"reject":"axis";
    if(mode==1){
        repl.panel.clear();
        latent_long(m,&repl.panel);
        assert(repl.panel.size()==8);
    }else if(mode>=2){
        ahc045_axis::AxisModel family(box,m.inequalities);
        ahc045_axis::AxisStats stat{};
        for(int i=0;i<8;++i){
            auto s=family.repair(repl.panel[i],1600,4,901232917u+i*1612617u,mode==3);
            stat.before_bad+=s.before_bad;stat.after_bad+=s.after_bad;
            stat.before_loss+=s.before_loss;stat.after_loss+=s.after_loss;
            stat.candidate+=s.candidate;stat.accepted+=s.accepted;
            stat.local_lengths+=s.local_lengths;stat.scanned_ineq+=s.scanned_ineq;
        }
        std::cerr<<"ORDER "<<arm<<' '<<stat.before_bad<<' '<<stat.after_bad<<' '<<stat.before_loss<<' '<<stat.after_loss
             <<' '<<stat.candidate<<' '<<stat.accepted<<' '<<stat.local_lengths<<' '<<stat.scanned_ineq<<'\\n';
    }
    engine.refine(g,&repl);
    std::cout<<"ARM "<<arm<<"\\n";
    for(auto& c:g){
        for(auto v:c)std::cout<<v<<' ';std::cout<<"\\n";
        auto r=engine.mst(c);
        for(auto x:r.edges)std::cout<<x.a<<' '<<x.b<<"\\n";
    }
}'''+source[b:]
a=source.index('    if(argc>=2&&std::string(argv[1])=="coarse")')
b=source.index('    EarlyObservation045 shared;',a)
source=source[:a]+'''    if(argc>=2&&std::string(argv[1])=="plan"){
        const auto g=m.groups();
        int near_queryable=0;
        for(int k:m.sizes)if(k>=2&&k<=m.limit)near_queryable+=k;
        const bool use=!IR_SCOPE||2*near_queryable>=m.n||
            (IQ_SCOPE==1&&m.m>=64&&m.limit>=7)||
            (IQ_SCOPE==2&&m.limit>=7);
        std::vector<int> hits(m.n,0);G all;
        auto begin=certified_mst::Clock::now();
        if(use)iq045::plan<IQ_PLAN>(m,g,iq045::budget(m),hits,begin,m.stop,
                                  [&](const auto& w){all.push_back(w);});
        std::cout<<all.size()<<'\\n';
        for(auto const& r:all){std::cout<<r.size();for(auto u:r)std::cout<<' '<<u;std::cout<<'\\n';}
        return 0;
    }
'''+source[b:]
source=source.replace('    const auto g=repart?m.groups():fixed_groups(m);\n    solve(m,shared,box,g,repart,false);\n    solve(m,shared,box,g,repart,true);',
                      '    const auto g=m.groups();\n    for(int k=0;k<4;++k)solve(m,shared,box,g,k);')
(p/'early-condition-study.cpp').write_text(source)
