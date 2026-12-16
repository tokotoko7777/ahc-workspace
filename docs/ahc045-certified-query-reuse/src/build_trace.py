from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'incumbent.cpp').read_text()
def once(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b,1)
once('    std::vector<Offer> moves;','    std::vector<Offer> moves;\n    const auto original_g=g; const auto original_tree=known;')
once('    std::vector<int> seen_a(m.m),seen_b(m.m);','    const auto original_ask=ask;\n    std::vector<int> seen_a(m.m),seen_b(m.m);')
once('    while(m.used<end_query&&!ask.empty()&&C::now()<stop){','''    auto dump_tape=[&](){
        std::cerr<<"D2META "<<initial<<' '<<end_query<<' '<<end_total<<' '<<m.used<<'\\n';
        for(int h:b) if(original_g[h].size()>=3) {
            std::cerr<<"D2GROUP "<<h<<' '<<original_g[h].size();
            for(int v:original_g[h])std::cerr<<' '<<v;
            for(auto [u,v]:original_tree[h])std::cerr<<' '<<u<<' '<<v;
            std::cerr<<'\\n';
        }
        for(const auto& t:original_ask)if(original_g[t.B].size()>=3)
            std::cerr<<"D2QUERY "<<t.A<<' '<<t.B<<' '<<t.u<<' '<<t.v<<' '<<t.w<<' '<<t.value<<'\\n';
        for(const auto& z:moves)
            std::cerr<<"D2OFFER "<<z.A<<' '<<z.B<<' '<<z.city<<' '<<z.in_pair<<' '<<z.why<<' '<<z.score<<'\\n';
    };
    while(m.used<end_query&&!ask.empty()&&C::now()<stop){''')
once('    if(moves.empty()){','    if(moves.empty()){\n        dump_tape();')
once('    if(C::now()>=m.stop-std::chrono::milliseconds(1))return;','    if(C::now()>=m.stop-std::chrono::milliseconds(1)){dump_tape();return;}')
anchor='''#if defined(AHC045_DIAGNOSTIC) || defined(AHC045_LATE_AUDIT)
    std::cerr<<"LATEPAIR "<<prior<<' '<<m.used-initial'''
once(anchor,'    dump_tape();\n'+anchor)
once('    if constexpr(SB_LATE!=0)late_pair_rescue(model,group,known);',
     '    std::cerr<<"D2ENTER "<<model.used<<\' \'<<model.budget<<\' \'<<model.limit<<\'\\n\';\n    if constexpr(SB_LATE!=0)late_pair_rescue(model,group,known);')
(p/'trace.cpp').write_text(s)
