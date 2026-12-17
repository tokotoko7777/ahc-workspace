from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'study.cpp').read_text()
z=(p/'repair.inc').read_text()
a=s.rfind('int main(){')
assert a>=0
s=s[:a]+z+s[a:]
s=s.replace('    assert(std::cin);\n    if(m.inequalities.empty())return 3;',
'''    assert(std::cin);
    const auto old_roads=calibrated_repair045::read_original(m,group);
    if(m.inequalities.empty())return 3;''')
s=s.replace('        output(mode,variant,group,kernel);',
'''        output(mode,variant,group,kernel);
        if(efficient&&!old_roads.empty()){
            std::vector<Edges> e;
            for(auto& u:group)e.push_back(tree(variant,u));
            calibrated_repair045::describe(m,variant,group,old_roads,e);
        }''')
(p/'study-repair.cpp').write_text(s)
