from pathlib import Path
r=Path(__file__).resolve().parent.parent
b=(r/'fastlibrary/conditional-ordinal-coordinate.hpp').read_text()
b=b.replace('class AxisModel {', '''struct DirectedStats {
    std::uint64_t initial_bad=0,initial_loss=0,final_bad=0,final_loss=0,focus=0,axis_probes=0,
                  bounds=0,proposals=0,lengths=0,checks=0,accept=0;
};
class AxisModel {''')
b=b.replace('\n};\n}\n','\n'+(r/'src/directed-method.inc').read_text()+'\n};\n}\n')
assert 'DirectedStats directed(' in b
f=r/'directedlibrary';f.mkdir(exist_ok=True)
(f/'conditional-ordinal-coordinate.hpp').write_text(b)
(f/'integer-distance-axis-domain.hpp').write_bytes((r/'fastlibrary/integer-distance-axis-domain.hpp').read_bytes())
