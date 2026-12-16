
from pathlib import Path
import sys
p=Path(__file__).resolve().parent
s=(p/sys.argv[1]).read_text()
s='#ifndef A23_FINISH_PASS\n#define A23_FINISH_PASS 1\n#endif\n#ifndef A23_GRAPH_ADAPT\n#define A23_GRAPH_ADAPT 0\n#endif\n'+s
def put(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
put('''    pair<int,int> append(vector<Task>& answer, Clock::time_point stop) {''','''    int primCount=0,primGain=0,repackGain=0,repackCount=0,primDone=0;
    int64_t primUs=0,repackUs=0,snapshotUs=0;
    pair<int,int> append(vector<Task>& answer, Clock::time_point stop,
        Clock::time_point first={}) {
        const auto mark=Clock::now();if(first==Clock::time_point{})first=stop;''')
put('''        for(int i=0;i<n;){
            if(!A23_FX_GRAPH&&Clock::now()>=stop)break;''','''        int progress=0;
        for(int i=0;i<n;){
            progress=i;
            if(!A23_FX_GRAPH&&Clock::now()>=first)break;''')
put('''            if(v<0){i+=8;continue;}
            apply(v,todo,answer);gain+=best;''','''            if(v<0){i+=8;progress=i;continue;}
            apply(v,todo,answer);gain+=best;''')
put('''        if constexpr(GRAPH_REPACK){
            int swaps=0,extra=0;''','''        primDone=progress>=n;primCount=attempted;primGain=gain;
        const auto firstAt=Clock::now();primUs=chrono::duration_cast<chrono::microseconds>(firstAt-mark).count();
        if constexpr(GRAPH_REPACK){
            int swaps=0,extra=0;
            int trials=0;''')
put('''                const int v=j<n?cells[j]:cells[rng.index(n)];
                int inc=repack(v);''','''                const int v=j<n?cells[j]:cells[rng.index(n)];
                ++trials;int inc=repack(v);''')
put('''            answer=tasks();gain+=extra;''','''            answer=tasks();gain+=extra;repackCount=trials;repackGain=extra;''')
put('''        return {gain,attempted};
    }
};''','''        repackUs=chrono::duration_cast<chrono::microseconds>(Clock::now()-firstAt).count();
        return {gain,attempted};
    }
};''')
put('''        PhaseAccess real(t,root,crop,adj,candidate);
        auto [gain,tries]=real.append(candidate,stop-chrono::milliseconds(A23_ARM?A23_CHANGE:0));
        plan.diag.raw+=gain;''','''        const auto gm=Clock::now();
        PhaseAccess real(t,root,crop,adj,candidate);
        real.snapshotUs=chrono::duration_cast<chrono::microseconds>(Clock::now()-gm).count();
        const auto opt=stop-chrono::milliseconds(A23_ARM?A23_CHANGE:0);
        auto [gain,tries]=real.append(candidate,opt,A23_FINISH_PASS?stop:opt);
        plan.diag.raw+=gain;
        cerr<<"tree_area="<<plan.diag.raw-gain<<" append_pts="<<real.primGain
            <<" repack_pts="<<real.repackGain<<" append_complete="<<real.primDone
            <<" prepare_us="<<real.snapshotUs<<" append_us="<<real.primUs
            <<" repack_us="<<real.repackUs<<" repack_trials="<<real.repackCount<<' ';''')
(p/sys.argv[2]).write_text(s)
