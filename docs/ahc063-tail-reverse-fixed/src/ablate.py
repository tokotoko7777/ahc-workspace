from pathlib import Path
s=Path('stage/reverse2.inc').read_text().replace('namespace reverse2_63 {','namespace reverse3_63 {')
def rep(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
rep('    int64_t suffixSteps=0;', '''    int64_t suffixSteps=0, returnWork=0, returnLeaf=0;
    int neckDiff=0, foodDiff=0, cutDiff=0, neutralResult=0, trueDiff=0;
    int failNeck=0, failFood=0, failCut=0, failOther=0;
    int forecastNeck=0, forecastFood=0, forecastCut=0, forecastOther=0;''')
rep('''                                if(!e.apply(chk,before[at])||chk.k!=past[at+1].k){
                                    ++c.forecastReject;return false;
                                }''','''                                const int x=p.adj[chk.head()][before[at]];
                                const bool edFood=x>=0&&chk.food[x]!=past[at].food[x];
                                const bool neck=x==chk.at(1);
                                const bool ok=e.apply(chk,before[at]);
                                if(!ok||chk.k!=past[at+1].k){
                                    ++c.forecastReject;
                                    if(!ok&&neck)++c.forecastNeck;
                                    else if(edFood)++c.forecastFood;
                                    else if(ok)++c.forecastCut;
                                    else ++c.forecastOther;
                                    return false;
                                }''')
rep('''                        auto home=h.path(0,maxHome);if(!home)continue;''',
    '''                        const int64_t oldwork=lim.work;
                        auto home=h.path(0,maxHome);
                        c.returnWork+=lim.work-oldwork;
                        if(!home)continue;
                        ++c.returnLeaf;''')
rep('''                        bool ok=true;
                        for(int i=a;i<int(before.size());++i){
                            ++c.suffixSteps;
                            if(!e.apply(r,before[i])){ok=false;break;}
                        }''',
    '''                        bool ok=true;int first=0;
                        for(int i=a;i<int(before.size());++i){
                            ++c.suffixSteps;
                            const int x=p.adj[r.head()][before[i]];
                            const bool fd=x>=0&&r.food[x]!=past[i].food[x];
                            const bool nd=x==r.at(1);
                            if(!e.apply(r,before[i])){
                                if(nd)++c.failNeck;
                                else if(fd)++c.failFood;
                                else ++c.failOther;
                                if(!first)first=nd?1:fd?2:4;
                                ok=false;break;
                            }
                            const bool cd=r.k!=past[i+1].k;
                            if(!first&&(fd||cd))first=fd?2:3;
                        }
                        if(first==1)++c.neckDiff;
                        if(first==2)++c.foodDiff;
                        if(first==3)++c.cutDiff;
                        if(first==4)++c.trueDiff;
                        if(!first)++c.neutralResult;
                        if(ok&&first==3)++c.failCut;''')
s=s.replace('} // namespace reverse63','} // namespace reverse3_63')
Path('stage/reverse3.inc').write_text(s)
s=Path('stage/driver2.cpp').read_text().replace('#include "reverse2.inc"','#include "reverse3.inc"').replace('reverse2_63::','reverse3_63::')
s=s.replace('if(arm=="late")mode=15;','''if(arm=="late")mode=15;
    if(arm=="long_win")mode=8;
    if(arm=="long_neck")mode=10;
    if(arm=="long_nostable")mode=14;
    if(arm=="long_nolook")mode=11;
    if(arm=="long_plainlook")mode=12;''')
s=s.replace('<<" forecastReject "<<s.forecastReject','''<<" neckDiff "<<s.neckDiff<<" foodDiff "<<s.foodDiff<<" cutDiff "<<s.cutDiff
        <<" neutralSuffix "<<s.neutralResult<<" otherDiff "<<s.trueDiff<<" terminalNeck "<<s.forecastNeck
        <<" terminalFood "<<s.forecastFood<<" terminalCut "<<s.forecastCut<<" terminalOther "<<s.forecastOther
        <<" returnWork "<<s.returnWork<<" returnLeaf "<<s.returnLeaf
        <<" forecastReject "<<s.forecastReject''')
Path('stage/driver3.cpp').write_text(s)
