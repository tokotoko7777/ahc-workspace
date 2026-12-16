from pathlib import Path
import sys
p=Path(__file__).resolve().parent
s=(p/sys.argv[1]).read_text()
s='#ifndef A23_CERTIFICATE\n#define A23_CERTIFICATE 1\n#endif\n#ifndef A23_CERT_EVERY\n#define A23_CERT_EVERY 11\n#endif\n'+s
def put(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
key='    void suggestWitness(Clock::time_point stop,int style,int level,int fixed=0,int rent=0) {'
put(key,(p/'certificate.part').read_text()+'\n'+key)
put('int y=witnessMove(v,u,lo,hi,(i&1)&&u>=0,rent,temp,&rng);',
    '''int y=A23_CERTIFICATE&&i%A23_CERT_EVERY==A23_CERT_EVERY-1?certificateMove(v,rng,A23_CERTIFICATE)
                      :witnessMove(v,u,lo,hi,(i&1)&&u>=0,rent,temp,&rng);''')
put('<<" record_updates="<<real.annealUpdates<<\' \';','''<<" record_updates="<<real.annealUpdates<<" certificate_trial="<<real.certificateTrials
                <<" certificate_kept="<<real.certificateKept<<" certificate_bfs="<<real.certificateBfs
                <<" certificate_gain="<<real.certificateGain<<" refreshed_days="<<real.certificateUp<<' ';''')
(p/sys.argv[2]).write_text('#pragma GCC optimize("O3")\n'+s)
