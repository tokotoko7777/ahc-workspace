#!/usr/bin/env python3
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine.cpp').read_text()
def put(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
put('''reused=0,closed=0,known=0''','''reused=0,cross_pair=0,closed=0,known=0''')
put('''    vector<Line> proposals;
    auto enter''','''    // Leave the potential reference items out of ALL calibration-only sums.
    // This is not a move: each item remains in its genuine output bag.
    // Now even at D=3 one set R can be measured against all three bag differences.
    vector<Set> Cal=G;
    Set anchorMask;
    Ruler universal;
    if(mode>=5){
        vector<int> anchor;
        vector<vector<int>> U=b.group;
        for(auto& u:U)sort(u.begin(),u.end(),[&](int a,int c){return pair(m.mean[a],a)<pair(m.mean[c],c);});
        for(int round=0;round<3;++round){
            for(int g=0;g<D&&anchor.size()<size_t(mode==7?11:7);++g){
                if(round+2>int(U[g].size()))continue;
                const int i=U[g][round];
                anchor.push_back(i);anchorMask.add(i);Cal[g]=Cal[g].cut(Set::one(i));
            }
        }
        for(Set z:Cal){assert(z&&z.cut(anchorMask)==z);}
        universal=build(anchor,m);
    }
    vector<Line> proposals;
    auto enter''')
put('''        enter({G[a],G[c],{},a,c,0,-1,0,false});
        if(mode==2){''','''        enter({G[a],G[c],{},a,c,0,-1,0,false});
        if(mode>=5)enter({Cal[a],Cal[c],{},a,c,0,-1,0,false});
        if(mode==2||mode==6){''')
put('''                auto w=b.group[g];''','''                auto w=(mode==6?Cal[g].items():b.group[g]);''')
put('''                    if(g==a)enter({G[a].cut(s),G[c],{},a,c,0,-1,0,false});
                    else enter({G[a],G[c].cut(s),{},a,c,0,-1,0,false});''','''                    if(g==a)enter({Cal[a].cut(s),Cal[c],{},a,c,0,-1,0,false});
                    else enter({Cal[a],Cal[c].cut(s),{},a,c,0,-1,0,false});''')
put('''        }else for(int lane=0;lane<D;++lane){''','''        }else if(mode==5||mode==7){
            for(int j=1;j<int(universal.refs.size());++j){
                const auto w=universal.refs[j];
                enter({Cal[a],Cal[c]|w,w,a,c,j,0,1,true});
                enter({Cal[a]|w,Cal[c],w,a,c,j,0,-1,true});
            }
        }else for(int lane=0;lane<D;++lane){''')
put('''    vector<pair<int,int>> previous;
    diag(b,m,0);''','''    vector<tuple<Set,int,int>> previous;
    diag(b,m,0);
    if(WB_DIAG&&mode>=5){cout<<"#rb";anchorMask.each([&](int i){cout<<' '<<i;});cout<<'\\n';}''')
put('''            else seen.push_back(bestLine.R);
        }else ++stat.unshifted;''','''            else seen.push_back(bestLine.R);
            if(any_of(previous.begin(),previous.end(),[&](auto z){
               return get<0>(z)==bestLine.R&&(get<1>(z)!=bestLine.a||get<2>(z)!=bestLine.c);
            }))++stat.cross_pair;
            previous.emplace_back(bestLine.R,bestLine.a,bestLine.c);
        }else ++stat.unshifted;''')
put('''<<" wb_closed="<<stat.closed''','''<<" wb_cross_pair="<<stat.cross_pair<<" wb_closed="<<stat.closed''')
(p/'engine-global.cpp').write_text(s)
