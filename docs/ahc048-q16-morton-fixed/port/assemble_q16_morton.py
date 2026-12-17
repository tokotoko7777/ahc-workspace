#!/usr/bin/env python3
"""Make a separate q16 Morton TU. Never edit the pinned original source/module."""
import argparse
import hashlib
import importlib.util
from pathlib import Path

PINS={
    'old_module':'eff56fa6dd4b2bf0d1b67827ae6f50707aca063e69c4b88b920cee72513b56f9',
    'old_probe':'ea6efa214a57927228406bad213003cb87daca85bb196090f58c128e30c16e64',
    'old_assembly':'29fad8edf390e2a44ba01ccf80aba8e17286ff30c8c565f96640b37e96762727',
}

def once(s,a,b):
    if s.count(a)!=1:raise ValueError('wrong insertion: '+repr(a[:128]))
    return s.replace(a,b,1)

def overlay(inc,grid):
    inc=once(inc,'#include <limits>\n','#include <limits>\n#include <memory>\n')
    inc=once(inc,'    U limit=std::numeric_limits<U>::max(),charge=0,polls=0;\n',
        '    U limit=std::numeric_limits<U>::max(),charge=0,polls=0;\n'
        '#ifdef AHC048_Q16_MORTON_QA\n'
        '    std::string_view qa_phase{};\n'
        '    unsigned qa_skip=0;\n'
        '#endif\n')
    inc=once(inc,'        ++polls;\n        if(charge>=limit',
        '        ++polls;\n'
        '#ifdef AHC048_Q16_MORTON_QA\n'
        '        if(qa_phase==w && qa_skip--==0)throw Stop{w};\n'
        '#endif\n'
        '        if(charge>=limit')
    inc=once(inc,'using Cell=std::uint16_t;\n',grid.rstrip()+'\n\nusing Cell=std::uint16_t;\n')
    inc=once(inc,'    Ledger stock{};\n    Board board{};\n',
             '    GridStats grid{};\n    Ledger stock{};\n    Board board{};\n')
    inc=once(inc,'            KD kd(tube,watch);z.mesh=kd.mesh;z.unique=kd.items.size();\n',
             '            CountedGrid kd(tube,watch,z.grid);z.mesh=kd.mesh;\n')
    inc=once(inc,'        <<" old "<<old<<" chosen "<<take<<" actual "<<(take?a.cost:old)<<\'\\n\';',
        '''        <<" grid_init "<<a.grid.initialized<<" grid_count "<<a.grid.recipes
        <<" grid_prefix "<<a.grid.prefix<<" grid_scatter "<<a.grid.scatter
        <<" grid_merge "<<a.grid.merges<<" grid_tile "<<a.grid.tiles<<" grid_tile_points "<<a.grid.tile_build_points
        <<" grid_occupied "<<a.grid.occupied<<" grid_max_leaf "<<a.grid.max_leaf
        <<" grid_box "<<a.grid.box_tests<<" grid_visit "<<a.grid.tree_visits<<" grid_leaves "<<a.grid.leaves
        <<" grid_tile_test "<<a.grid.tiles_tested<<" grid_tile_pruned "<<a.grid.tiles_pruned
        <<" grid_point "<<a.grid.point_offers<<" grid_equal_pruned "<<a.grid.equal_prunes
        <<" grid_coincident "<<a.grid.coincident
        <<" old "<<old<<" chosen "<<take<<" actual "<<(take?a.cost:old)<<'\\n';''')
    return inc

def extra_probe(old,more):
    old=once(old,'#include <stdexcept>\n','#include <stdexcept>\n#include <sstream>\n')
    a='} // namespace\n\nint main(int argc,char** argv){'
    old=once(old,a,more.rstrip()+'\n'+a)
    a='        if(argc==2&&std::string_view(argv[1])=="--unit")return unit();\n'
    old=once(old,a,a+'''        if(argc==2&&std::string_view(argv[1])=="--morton-unit")return morton_unit();
        if(argc==4&&std::string_view(argv[1])=="--abort-demo")
            return abort_demo(argv[2],argv[3]);
''')
    a='        <<",\\"physical_hash\\":"<<a.bhash<<"}\\n";'
    old=once(old,a,
        '''        <<",\\"physical_hash\\":"<<a.bhash
        <<",\\"grid_count\\":"<<a.grid.recipes<<",\\"grid_prefix\\":"<<a.grid.prefix
        <<",\\"grid_scatter\\":"<<a.grid.scatter<<",\\"grid_merge\\":"<<a.grid.merges
        <<",\\"grid_tile_build_points\\":"<<a.grid.tile_build_points<<",\\"grid_tile\\":"<<a.grid.tiles
        <<",\\"grid_box\\":"<<a.grid.box_tests<<",\\"grid_leaves\\":"<<a.grid.leaves
        <<",\\"grid_point\\":"<<a.grid.point_offers<<",\\"grid_equal\\":"<<a.grid.equal_prunes
        <<",\\"grid_tile_pruned\\":"<<a.grid.tiles_pruned<<",\\"grid_max_leaf\\":"<<a.grid.max_leaf
        <<"}\\n";''')
    return old

def get_assembly(path):
    if hashlib.sha256(path.read_bytes()).hexdigest()!=PINS['old_assembly']:
        raise ValueError('previous assembly SHA')
    s=importlib.util.spec_from_file_location('previous_q16_assembly',path)
    x=importlib.util.module_from_spec(s);s.loader.exec_module(x)
    return x

def read_prior(path,which):
    b=path.read_bytes()
    if hashlib.sha256(b).hexdigest()!=PINS[which]:
        raise ValueError(which+' SHA')
    return b.decode()

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('kind',choices=('solver','fixed'))
    p.add_argument('--previous',type=Path,required=True)
    p.add_argument('--grid',type=Path,required=True)
    p.add_argument('--grid-probe',type=Path)
    p.add_argument('--base',type=Path)
    p.add_argument('--out',type=Path)
    a=p.parse_args()
    x=get_assembly(a.previous/'assemble_q16_medium.py')
    inc=overlay(read_prior(a.previous/'q16_medium48.inc','old_module'),a.grid.read_text())
    if a.kind=='solver':
        assert a.base and not a.grid_probe
        src=x.solver(a.base.read_bytes(),inc)
    else:
        assert not a.base and a.grid_probe
        probe=extra_probe(read_prior(a.previous/'q16_medium_probe.cpp','old_probe'),a.grid_probe.read_text())
        src=x.fixed('#define AHC048_Q16_MORTON_QA\n'+inc,probe)
    if a.out:
        with a.out.open('x',encoding='utf-8',newline='\n') as f:f.write(src)
    else:
        import sys
        sys.stdout.write(src)
if __name__=='__main__':main()
