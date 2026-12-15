from pathlib import Path
p=Path(__file__).parent
s=(p/'incumbent.cpp').read_text()
s='''#ifndef FAST_PANEL
#define FAST_PANEL 1
#endif
#ifndef SWAP_MODE
#define SWAP_MODE 2
#endif
#ifndef SWAP_MS
#define SWAP_MS 335
#endif
#ifndef SWAP_PROBES
#define SWAP_PROBES 104
#endif
#ifndef SWAP_WARM
#define SWAP_WARM 8
#endif
'''+s
a='    std::vector<std::pair<int,int>> inequalities;'
assert s.count(a)==1
s=s.replace(a,a+'''
    std::vector<std::pair<int,int>> safe_inequalities;
    const std::vector<std::pair<int,int>>& safeOrders() const {
        if constexpr(SWAP_MODE<0)return inequalities;
        else return safe_inequalities;
    }
''',1)
s=s.replace('Edges query(const std::vector<int>& part,bool train) {',
            'Edges query(const std::vector<int>& part,bool train,bool safe=true) {')
a='''                        for(int e:path) inequalities.emplace_back(edge(part[from],part[v]),e);'''
b='''                        for(int e:path){
                            auto z=std::pair{edge(part[from],part[v]),e};
                            inequalities.push_back(z);
                            if constexpr(SWAP_MODE>=0)if(safe)safe_inequalities.push_back(z);
                        }'''
assert s.count(a)==1;s=s.replace(a,b)
s=s.replace('''        inequalities.erase(std::unique(inequalities.begin(),inequalities.end()),inequalities.end());''','''        inequalities.erase(std::unique(inequalities.begin(),inequalities.end()),inequalities.end());
        if constexpr(SWAP_MODE>=0){
            std::sort(safe_inequalities.begin(),safe_inequalities.end());
            safe_inequalities.erase(std::unique(safe_inequalities.begin(),safe_inequalities.end()),safe_inequalities.end());
        }''',1)
s=s.replace('certified_mst::WitnessIndex ind(m.n,m.inequalities);','certified_mst::WitnessIndex ind(m.n,m.safeOrders());')
s=s.replace('certified_mst::WitnessIndex witness(model.n,model.inequalities);','certified_mst::WitnessIndex witness(model.n,model.safeOrders());')
s=s.replace('&&int(c.size())<=m.limit&&m.used<m.budget)known[g]=m.query(c,false);','&&int(c.size())<=m.limit&&m.used<m.budget&&known[g].empty())known[g]=m.query(c,false);')
a='#ifndef AHC045_UNIT\nint main()'
assert s.count(a)==1
s=s.replace(a,(p/'boundary.part').read_text()+'\n'+a,1)
a='''    auto group=model.groups();
    if constexpr(GROUP_ENABLE){'''
b='''    auto group=model.groups();
    std::vector<float> prior_costs;
    if constexpr(GROUP_ENABLE){'''
assert a in s;s=s.replace(a,b)
a='''      auto [tried,changed]=position_model.refine(group);
#ifdef AHC045_DIAGNOSTIC'''
b='''      auto [tried,changed]=position_model.refine(group);
      if constexpr(SWAP_MODE>=0)prior_costs=std::move(position_model.w);
#ifdef AHC045_DIAGNOSTIC'''
assert a in s;s=s.replace(a,b)
a='''    std::vector<Edges> known(model.m);
    if constexpr(ADAPT_MODE<0)'''
b='''    std::vector<Edges> known(model.m);
    if constexpr(SWAP_MODE>=0)Boundary045(model,group,known,prior_costs).run();
    if constexpr(ADAPT_MODE<0)'''
assert a in s;s=s.replace(a,b,1)
(p/'research.cpp').write_text(s)
