from pathlib import Path
p=Path(__file__).parent
s=(p/"research.cpp").read_text()
s='#ifndef BACKBONE_TRIALS\n#define BACKBONE_TRIALS 4\n#endif\n'+s
look="int main() {"
s=s.replace(look,(p/"backbone.part").read_text()+"\n"+look,1)
look="    std::vector<unsigned char> used(k),empty(t+1);"
s=s.replace(look,"""    auto startPlan=[&](const std::vector<int>& order,const std::vector<int>& parent,
                        const std::vector<std::vector<int>>& children){
"""+look,1)
look="""    gate_lns::Diagnostic diag;
    if constexpr(AHC023_GATE_POLICY!=0)"""
s=s.replace(look,"""    return result;
    };
    auto result=startPlan(order,parent,children);
    auto value=[&](const auto& out){int s=0;for(auto x:out)s+=crops[x.crop].end-crops[x.crop].start+1;return s;};
    auto leaves=[&](const auto& kids){return std::count_if(kids.begin(),kids.end(),[](const auto& x){return x.empty();});};
    int bestInitial=value(result),selected=-1;
#ifdef AHC023_GATE_DIAGNOSTICS
    std::cerr<<"BACKBONE "<<leaves(children)<<':'<<bestInitial;
#endif
    for(int i=0;i<BACKBONE_TRIALS;++i){
        auto [p,k,o]=dominatingTree(root,adj,dist,0x418545cea767a4d9ULL*(i+1),i%2?5:1);
        auto a=startPlan(o,p,k);
        int v=value(a);
#ifdef AHC023_GATE_DIAGNOSTICS
        std::cerr<<' '<<leaves(k)<<':'<<v;
#endif
        if(v>bestInitial){bestInitial=v;selected=i;result=std::move(a);
            parent=std::move(p);children=std::move(k);order=std::move(o);}
    }
#ifdef AHC023_GATE_DIAGNOSTICS
    std::cerr<<" chosen "<<selected<<'\\n';
#endif
    gate_lns::Diagnostic diag;
    if constexpr(AHC023_GATE_POLICY!=0)""",1)
(p/"backbone.cpp").write_text(s)
