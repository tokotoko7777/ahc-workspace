from pathlib import Path
import sys
p=Path(__file__).resolve().parent
s=(p/sys.argv[1]).read_text()
s='#ifndef A23_RUIN\n#define A23_RUIN 1\n#endif\n#ifndef A23_RUIN_EVERY\n#define A23_RUIN_EVERY 16\n#endif\n'+s
def put(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
key='    void suggestWitness(Clock::time_point stop,int style,int level,int fixed=0,int rent=0) {'
put(key,(p/'ruin.part').read_text()+'\n'+key)
put('int y=witnessMove(v,u,lo,hi,(i&1)&&u>=0,rent,temp,&rng);',
    '''int y=A23_RUIN&&i%A23_RUIN_EVERY==A23_RUIN_EVERY-1?regionalWitness(v,rng,A23_RUIN,temp)
                      :witnessMove(v,u,lo,hi,(i&1)&&u>=0,rent,temp,&rng);''')
put('<<" record_updates="<<real.annealUpdates<<\' \';','''<<" record_updates="<<real.annealUpdates<<" ruin_trials="<<real.ruinTries
                <<" ruin_kept="<<real.ruinKept<<" ruin_value="<<real.ruinTrueGain
                <<" ruin_crops="<<real.ruinCrops<<" ruin_spanning="<<real.ruinCircuit<<' ';''')
(p/sys.argv[2]).write_text(s)
