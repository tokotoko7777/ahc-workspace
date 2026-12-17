import sys
from pathlib import Path
z=Path(sys.argv[1]).read_text()
def sub(a,b):
    global z
    assert z.count(a)==1,a
    z=z.replace(a,b)
sub('                       std::vector<Task>& answer) {\n    struct Profile',
    '                       std::vector<Task>& answer,std::vector<int>* guide=nullptr) {\n    struct Profile')
sub('    assert(score==0 && best.first>=strong.first);\n    const auto& final',
    '    assert(score==0 && best.first>=strong.first);\n    if(guide){*guide=best.second;return;}\n    const auto& final')
sub('    const auto stop=ROOM_STOCK_PREFIX?', '    auto stop=ROOM_STOCK_PREFIX?')
sub('    for(auto& R:room){\n        if(Clock::now()+std::chrono::milliseconds(1)>=stop)break;\n        const int v=R.door;',
    '    auto expand=[&](Room23& R,const std::vector<int>* external){\n        if(Clock::now()+std::chrono::milliseconds(1)>=stop)return;\n        const int v=R.door;')
sub('            std::vector<int> draft(C.B*C.B);',
    '            std::vector<int> stock,draft;\n            if(external)draft=*external;else stock=available;')
sub('                for(auto c:z){int D=C.e(c.type);assert(1<=c.day&&c.day<D);++draft[D*C.B+c.day];}',
    '                for(auto c:z){\n                    if(external){int D=C.e(c.type);assert(1<=c.day&&c.day<D);++draft[D*C.B+c.day];}\n                    else {if(stock[c.type]==0)return false;--stock[c.type];}\n                }')
sub('auto P=laneMarginal23(C,a,1,t,hold,tasks[a],draft,available,price);',
    'auto P=external?laneMarginal23(C,a,1,t,hold,tasks[a],draft,available,price):C.lane(a,1,t,hold,tasks[a],stock,available,price);')
sub('auto P=laneMarginal23(C,v,l,r,R.outside,tasks[v],draft,available,price);',
    'auto P=external?laneMarginal23(C,v,l,r,R.outside,tasks[v],draft,available,price):C.lane(v,l,r,R.outside,tasks[v],stock,available,price);')
sub('    }\n    room_soft23(begin,stop,start,t,C,room,city,available,crop,adj,answer);',
    r'''    };
    for(auto& R:room)expand(R,nullptr);
    std::vector<int> guide;
    room_soft23(begin,stop,start,t,C,room,city,available,crop,adj,answer,&guide);
    if(!ROOM_STOCK_PREFIX)stop=std::min(full-std::chrono::milliseconds(800),
                                      begin+std::chrono::milliseconds(80));
    const int B=C.B,m=room.size();
    std::vector<int> allDraft(B*B),emptyDraft(B*B);
    for(int i=0;i<m;++i)for(auto j:room[i].plan[guide[i]].jobs)++allDraft[C.e(j.type)*B+j.day];
    auto geometry=[&](const R23Plan& q){
        std::vector<std::tuple<int,int,int>> signature;
        for(auto j:q.jobs)signature.emplace_back(j.cell,j.day,C.e(j.type));
        std::sort(signature.begin(),signature.end());return signature;
    };
    auto relative=[&](const std::vector<int>& outer,const R23Plan& q){
        auto Q=outer;
        for(auto j:q.jobs)++Q[C.e(j.type)*B+j.day];
        int value=0;
        for(int d=2;d<B;++d){
            int pending=0;
            for(int S=1;S<d;++S){
                pending+=Q[d*B+S];
                int n=std::min(pending,available[S*B+d]);
                pending-=n;value+=n*(d-S+1);
            }
        }
        return value;
    };
    int useConditional=ROOM_COND_MODE;
    if(ROOM_STOCK_PREFIX)
        if(const char* s=std::getenv("ROOM_COLUMN_POLICY"))useConditional=(s[0]=='1');
    int added=0,areas=0;
    for(int i=0;i<m;++i){
        if(!ROOM_STOCK_PREFIX&&Clock::now()+std::chrono::milliseconds(4)>=stop)break;
        auto& R=room[i];
        const int prior=R.plan.size();
        auto outer=allDraft;
        for(auto j:R.plan[guide[i]].jobs)--outer[C.e(j.type)*B+j.day];
        auto extra=[&](const std::vector<int>& init){
            expand(R,&init);
            std::set<std::vector<std::tuple<int,int,int>>> seen;
            for(int j=0;j<prior;++j)seen.insert(geometry(R.plan[j]));
            std::vector<std::pair<int,int>> ranked;
            for(int j=prior;j<int(R.plan.size());++j)ranked.emplace_back(-relative(outer,R.plan[j]),j);
            std::sort(ranked.begin(),ranked.end());
            std::vector<R23Plan> picks;
            for(auto [score,j]:ranked){
                if(!seen.insert(geometry(R.plan[j])).second)continue;
                picks.push_back(std::move(R.plan[j]));
                if(picks.size()==2)break;
            }
            R.plan.resize(prior);return picks;
        };
        auto conditional=extra(outer);
        auto independent=extra(emptyDraft);
        int n=std::min(conditional.size(),independent.size());
        auto& picked=useConditional?conditional:independent;
        added+=n;areas+=n>0;
        for(int j=0;j<n;++j)R.plan.push_back(std::move(picked[j]));
    }
#ifdef AHC023_ROOM_AUDIT
    std::cerr<<"COLUMNS "<<added<<' '<<areas<<'\n';
#endif
    room_soft23(begin,stop,start,t,C,room,city,available,crop,adj,answer);''')
z='#ifndef ROOM_COND_MODE\n#define ROOM_COND_MODE 1\n#endif\n'+z
if len(sys.argv)>2:
    with Path(sys.argv[2]).open('x') as f:f.write(z)
else:sys.stdout.write(z)
