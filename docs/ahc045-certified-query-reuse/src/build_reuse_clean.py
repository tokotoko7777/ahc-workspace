#!/usr/bin/env python3
"""Add only passive query collection and terminal certified two-group reassignment."""
from hashlib import sha256
from pathlib import Path
p=Path(__file__).resolve().parent
source=p/'incumbent.cpp'
assert sha256(source.read_bytes()).hexdigest()=="7bb1fb207c86989643f2c26e68e93a1d99fe8b5be6cbf327a73af22568a466f2"
s=source.read_text()
def cut(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b,1)
h=(p.parent/'proposal/size_preserving_mst_cut_flat.hpp').read_text().replace('#pragma once\n','')
s='''// AHC045 own work: optionally reuse exact induced MSTs from already answered queries.
// Pinned independent parent: https://github.com/tokotoko7777/ahc-workspace/blob/d43541d4ae00e9ceda07aabbc6be33318bdc8f11/docs/ahc045-certified-leaf-allocation/src/frozen.cpp
#ifndef D2_REUSE
#define D2_REUSE 1
#endif
'''+s
cut('#pragma GCC optimize("O3")','#pragma GCC optimize("O3")\n'+h)
cut('    Edges query(const std::vector<int>& part,bool train,bool safe=true) {','''    struct MemorizedCut {int id;std::vector<int> cities;Edges tree;};
    std::vector<MemorizedCut> cut_tape;
    Edges query(const std::vector<int>& part,bool train,bool safe=true) {''')
cut('        return answer;','''        if constexpr(D2_REUSE>0)if(part.size()>=4)cut_tape.push_back({used,part,answer});
        return answer;''')
cut('static void late_pair_rescue(Model& m,std::vector<std::vector<int>>& g,std::vector<Edges>& known){','''static void late_pair_rescue(Model& m,std::vector<std::vector<int>>& g,std::vector<Edges>& known,std::vector<unsigned char>* changed=nullptr){''')
a='        std::swap(g[z.A][0],g[z.B][j]);'
if a not in s:raise RuntimeError("Pinned late-rescue commit not found")
cut(a,'        if(changed)(*changed)[z.A]=(*changed)[z.B]=1;\n'+a)
body=(p/'reuse.inc').read_text().replace('std::array<int,14> edge_idx','std::array<int,29> edge_idx')
cut('static void late_pair_rescue(',body+'\nstatic void late_pair_rescue(')
cut('    if constexpr(SB_LATE!=0)late_pair_rescue(model,group,known);','''    if constexpr(D2_REUSE==1||D2_REUSE==2){
        std::vector<unsigned char> done(model.m);
        if constexpr(SB_LATE!=0)late_pair_rescue(model,group,known,&done);
        terminal_reuse_cuts(model,group,known,done);
    }else if constexpr(SB_LATE!=0)late_pair_rescue(model,group,known);''')
(p/'reuse_clean.cpp').write_text(s)
