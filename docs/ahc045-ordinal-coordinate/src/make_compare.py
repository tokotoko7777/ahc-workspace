from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'study-repair.cpp').read_text()
s=s.replace('static void describe(const Model& m,const Panel& P,const std::vector<std::vector<int>>& g,',
            'static void describe(std::string source,const Model& m,const Panel& P,const std::vector<std::vector<int>>& g,')
s=s.replace('const std::string name=role==0?"proof-only":(role==1?"reuse-mean":"reuse-tail");',
            'const std::string name=source+"-"+(role==0?"proof":(role==1?"mean":"tail"));')
s=s.replace('    for(bool efficient:{false,true}){',
'''    if(!old_roads.empty()){
        for(int opt=0;opt<2;++opt){
            const auto& layer=opt?extended:base;
            std::vector<Edges> es;for(auto& u:group)es.push_back(tree(layer,u));
            calibrated_repair045::describe(opt?"gradient":"stock",m,layer,group,old_roads,es);
        }
    }
    for(bool efficient:{false,true}){''')
s=s.replace('        if(efficient&&!old_roads.empty()){','        if(!old_roads.empty()){')
s=s.replace('            calibrated_repair045::describe(m,variant,group,old_roads,e);',
            '            calibrated_repair045::describe(mode,m,variant,group,old_roads,e);')
(p/'study-compare.cpp').write_text(s)
