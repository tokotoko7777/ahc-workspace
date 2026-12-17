from pathlib import Path
import sys
h=Path(__file__).resolve().parent
s=(h/'v3.cpp').read_text()
def sub(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b)
sub('        RootStats r;\n        for(const auto& row:moves){','''        RootStats r;
        std::array<Shock,100> approximation;
        if(rival_mode==4) for(int a:choices[0]) approximation[a]=counterfactual(b,a,probs);
        for(const auto& row:moves){''')
sub('                r.mean[a]+=val-old;', '''                if(rival_mode==4){
                    // Same candidate-level random tape, original linear proxy.
                    r.mean[a]+=root_sample(approximation[a],row,a)/scale;
                }else r.mean[a]+=val-old;''')
Path(sys.argv[1]).write_text(s)
