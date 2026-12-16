from pathlib import Path
import sys
p=Path(__file__).resolve().parent
s=(p/sys.argv[1]).read_text()
s='#ifndef A23_ADAPT_CHUNK\n#define A23_ADAPT_CHUNK 39\n#endif\n#ifndef A23_CAN_ALTERNATE\n#define A23_CAN_ALTERNATE 1\n#endif\n'+s
def put(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
put('    int primCount=0,primGain=0,repackGain=0,repackCount=0,primDone=0;',
    (p/'adaptive.part').read_text()+'\n    int primCount=0,primGain=0,repackGain=0,repackCount=0,primDone=0;')
put('stop-chrono::milliseconds(A23_ARM?A23_CHANGE:0)','stop-chrono::milliseconds(A23_ARM?A23_CHANGE:0)')
put('''        if constexpr(A23_ARM==3){
            real.suggestWitness(stop,A23_STYLE,A23_DEPTH,A23_FX_CHANGE,A23_RENT);
            candidate=real.tasks();plan.diag.raw+=real.actualNet;''','''        if constexpr(A23_ARM==3){
            real.suggestWitness(stop,A23_STYLE,A23_DEPTH,A23_FX_CHANGE,A23_RENT);
            candidate=real.tasks();plan.diag.raw+=real.actualNet;''')
put('''    }
    if(plan.diag.raw>=plan.diag.initial&&exact_valid''','''        if constexpr(A23_ARM==4){
            real.adaptiveTail(stop,A23_STYLE,A23_DEPTH,A23_CAN_ALTERNATE);
            candidate=real.tasks();plan.diag.raw+=real.actualNet;
            cerr<<"picked_real="<<real.selectorDirect<<" picked_witness="<<real.selectorForest
                <<" exact_gain="<<real.selectorMgain<<" witness_gain="<<real.selectorWgain
                <<" exact_us="<<real.selectorMtime<<" witness_us="<<real.selectorWtime
                <<" switched="<<real.selectorSwitch<<' ';
        }
    }
    if(plan.diag.raw>=plan.diag.initial&&exact_valid''')
(p/sys.argv[2]).write_text(s)
