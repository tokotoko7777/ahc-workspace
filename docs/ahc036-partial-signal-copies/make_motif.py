#!/usr/bin/env python3
from pathlib import Path
root=Path(__file__).parent
s=(root/"solver.cpp").read_text()
s=s.replace("namespace trim {",(root/"motif.part").read_text()+"\nnamespace trim {")
s=s.replace("    splice::Ch joined;\n    splice::optimize(best,trip.n,trip.lb,end,joined);","""    splice::Ch joined;
    motif::D motifs;
    Plan backing=best;
    splice::optimize(best,trip.n,trip.lb,end,joined);
    if(motif::augment(backing,trip.n,trip.lb,end,motifs)){
        splice::Ch trial;
        splice::optimize(backing,trip.n,trip.lb,end,trial);
        motifs.spliced=std::max(0,best.signals-backing.signals);
        if(motifs.spliced)best=std::move(backing);
    }
#ifdef AHC036_STATS
    cerr<<"Motif = "<<motifs.free_cells<<" "<<motifs.longest<<" "<<motifs.proposals<<" "<<motifs.packed<<" "<<motifs.spliced<<'\\n';
#endif""")
(root/"motif_challenger.cpp").write_text(s)
