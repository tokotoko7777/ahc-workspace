from pathlib import Path
s=Path('stage/reverse.inc').read_text().replace('namespace reverse63 {','namespace reverse2_63 {')
def rep(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
rep('    int64_t suffixSteps=0;', '''    int64_t suffixSteps=0;
    int onlyTransient=0,positiveSurvival=0,liveAfter=0,lostLength=0,keptErrors=0,nextDirectionReject=0,forecastReject=0;''')
rep('    int goal,keep,rot;', '''    int goal,keep,rot,forbid=-1;
    std::function<bool(const std::string&)> terminal;''')
rep('        if(fed!=(final&&want==EAT))return false;',
    '        if(fed!=(final&&want==EAT))return false;\n        if(final&&want==FREE&&from==forbid)return false;')
rep('        if(t==T)return head==goal;', '        if(t==T)return head==goal&&(!terminal||terminal(out));')
rep('if(want==FREE&&h==goal)return std::string{};',
    'if(want==FREE&&h==goal&&f.at(1)!=forbid&&(!terminal||terminal(std::string{})))return std::string{};')
rep('int maxPick=17,int maxHome=15,int nRot=2) {',
    'int maxPick=17,int maxHome=15,int nRot=2,int mode=0) {')
rep('    struct Win{int gain,time,drop,geom;};',
    '    std::vector<int> minLen(past.size());int low=p.m;\n'
    '    for(int i=int(past.size());i--;){low=std::min(low,int(past[i].k));minLen[i]=low;}\n'
    '    struct Win{int gain,time,drop,geom,survives;};')
rep('''            int e0=0,e1=0;
            for(int j=0;j<n;++j){
                e0+=a.col[a.k-n+j]!=p.goal[a.k-n+j];
                e1+=a.col[a.k-1-j]!=p.goal[a.k-n+j];
            }
            if(e0<=e1)continue;''',
    '''            int e0=0,e1=0,effects=0;
            for(int j=0;j<n;++j){
                const int at=a.k-n+j;
                const int prev=a.col[at]!=p.goal[at],next=a.col[a.k-1-j]!=p.goal[at];
                e0+=prev;e1+=next;
                if(at<minLen[t])effects+=prev-next;
            }
            if(e0>e1&&effects<=0)++c.onlyTransient;
            if(effects>0)++c.positiveSurvival;
            if((mode&1)?effects<=0:e0<=e1)continue;''')
rep('work.push_back({e0-e1,t,n,best});',
    'work.push_back({(mode&1)?effects:e0-e1,t,n,best,effects});')
rep('std::tuple{-a.gain,a.geom,-a.time,a.drop}<std::tuple{-b.gain,b.geom,-b.time,b.drop};',
    'std::tuple{-a.gain,a.geom,-a.time,a.drop}<std::tuple{-b.gain,b.geom,-b.time,b.drop};')
rep('limAnchor<t+6','limAnchor<t+((mode&8)?16:6)')
rep('''                        ++c.anchors;Paths h(p,v->f,lim,FREE,past[a].head(),0,rot2);
                        auto home=h.path(0,maxHome);if(!home)continue;''','''                        ++c.anchors;Paths h(p,v->f,lim,FREE,past[a].head(),0,rot2);
                        if((mode&2)&&a<int(before.size()))h.forbid=p.adj[past[a].head()][before[a]];
                        if(mode&4)h.terminal=[&](const std::string& op){
                            F chk=v->f;
                            if(!play_neutral(e,chk,op)||chk.k!=s.k||!board(chk,past[a],p))return false;
                            for(int at=a;at<std::min(a+8,int(before.size()));++at){
                                if(!e.apply(chk,before[at])||chk.k!=past[at+1].k){
                                    ++c.forecastReject;return false;
                                }
                            }
                            return true;
                        };
                        auto home=h.path(0,maxHome);if(!home)continue;''')
rep('''                        if(!ok){++c.suffixFailed;continue;}
                        ++c.suffixValid;''',
    '''                        if(!ok){++c.suffixFailed;continue;}
                        ++c.suffixValid;
                        c.liveAfter+=w.survives>0;
                        c.lostLength+=r.k<final.k;
                        c.keptErrors+=int(final.e)-r.e;''')
Path('stage/reverse2.inc').write_text(s)
s=Path('stage/driver.cpp').read_text().replace('#include "reverse.inc"','#include "reverse2.inc"').replace('reverse63::','reverse2_63::')
s=s.replace('auto a=reverse2_63::solve(p,original,arm!="forward",lim,each);','''int mode=0;
    if(arm=="stable")mode=1;
    if(arm=="neck")mode=2;
    if(arm=="both")mode=3;
    if(arm=="look")mode=7;
    if(arm=="late")mode=15;
    auto a=reverse2_63::solve(p,original,true,lim,each,13,17,15,2,mode);''')
s=s.replace('<<" nodes "<<lim.work', '''<<" transient "<<s.onlyTransient<<" durable "<<s.positiveSurvival
        <<" survives "<<s.liveAfter<<" lostLength "<<s.lostLength<<" keptErrors "<<s.keptErrors
        <<" forecastReject "<<s.forecastReject<<" nodes "<<lim.work''')
Path('stage/driver2.cpp').write_text(s)
