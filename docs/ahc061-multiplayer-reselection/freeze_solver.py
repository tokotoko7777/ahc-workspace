#!/usr/bin/env python3
"""No case-dependent settings. The two-player path always keeps the protected old budget."""
from pathlib import Path
import sys
base=Path(__file__).resolve().parent
s=(base/'v5.cpp').read_text()
winner=sys.argv[1]
assert winner in ('eps','tactic','root')
def sub(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b)
s='''// Single-file trial. Compiler flags below are ablations, not requirements.
#ifndef CHOICE
#define CHOICE '''+str({'eps':1,'tactic':2,'root':3}[winner])+'''
#endif
#ifndef SHADOW
#define SHADOW 0
#endif
#ifndef WIDTH
#define WIDTH 88
#endif
'''+s
sub('    double diag_checksum=0.;','    mutable double diag_checksum=0.;')
sub('            if(M>2&&eps_mode){','''            if(M>2&&eps_mode&&shadow_mode){
                const auto draw=ahc::cdf_residual(weights[p],u);
                assert(draw.index<profiles);
                diag_checksum+=eps_pick(p,int(draw.index),draw.residual);
            }
            if(M>2&&eps_mode&&!shadow_mode){''')
sub('        if(M>2&&policy_mode>=1&&policy_mode<=4)return contest(b,foe,turn);','''        if(M>2&&policy_mode>=1&&policy_mode<=4){
            const int proposal=contest(b,foe,turn);
            if(!shadow_mode)return proposal;
            diag_checksum+=proposal;
        }''')
sub('    int rival_mode=1,eps_mode=1,shadow_mode=0,policy_mode=0;','''    int rival_mode=(CHOICE==3),eps_mode=(CHOICE==1),shadow_mode=SHADOW,policy_mode=(CHOICE==2);''')
sub('        p.paths=88;','        p.paths=WIDTH;')
# Keep the old M=2 work and switch off connectivity certificates there.
sub('        mutable unsigned whole=0;','''        mutable unsigned whole=0;
        bool memo=true;''')
sub('        b.piece=cur.piece;','        b.piece=cur.piece; b.memo=M>2;')
sub('        if(b.whole&(1u<<p))return b.mine[p];','''        if(!b.memo)return uncached(b,p);
        if(b.whole&(1u<<p))return b.mine[p];''')
# The development history includes other branches; production ignores CLI flags.
# Telemetry is observational only. No STUDY flag or CLI is needed.
sub('#ifdef STUDY\n    std::cerr<<"Telemetry "', '#if 1\n    if(trace)std::cerr<<"Telemetry "')
sub('    std::cerr<<"Belief "','    if(trace)std::cerr<<"Belief "')
Path(sys.argv[2]).write_text(s)
