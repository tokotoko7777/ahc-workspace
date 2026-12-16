#!/usr/bin/env python3
from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('base',type=Path);p.add_argument('out',type=Path)
p.add_argument('--mode',type=int,choices=(1,2,3),default=2)
a=p.parse_args()
s=a.base.read_text()
def rn(x,y):
    global s
    assert s.count(x)==1,x
    s=s.replace(x,y)
rn('    vector<Island> islands;','''    vector<Island> islands;
    vector<array<int,6>> cycleRooms;
    vector<vector<int>> cycleAt;
    int cyclicN=0,cyclicKept=0,cyclicGain=0;
    void indexCycles(){
        cycleRooms.clear();cycleAt.assign(n,{});
        if(n!=400)return;
        const int width=20;
        auto linked=[&](int v,int w){return find(graph[v].begin(),graph[v].end(),w)!=graph[v].end();};
        vector<array<int,6>> distinct;
        for(int y=0;y<width-1;++y)for(int x=0;x<width-1;++x){
            const int v=y*width+x;
            const array<int,4> a{v,v+1,v+width,v+width+1};
            if(find(a.begin(),a.end(),root)!=a.end()||!linked(a[0],a[1])||!linked(a[0],a[2])
                ||!linked(a[1],a[3])||!linked(a[2],a[3]))continue;
            vector<pair<int,uint8_t>> border;
            for(int j=0;j<4;++j)for(int u:graph[a[j]]){
                if(u==root||find(a.begin(),a.end(),u)!=a.end())continue;
                auto it=find_if(border.begin(),border.end(),[&](auto z){return z.first==u;});
                if(it==border.end())border.emplace_back(u,1u<<j);
                else it->second|=1u<<j;
            }
            int added=0;
            for(int l=0;l<int(border.size());++l)for(int r=l+1;r<int(border.size());++r){
                if(popcount(unsigned(border[l].second|border[r].second))<2)continue;
                array<int,6> z{a[0],a[1],a[2],a[3],border[l].first,border[r].first};
                sort(z.begin(),z.end());distinct.push_back(z);++added;
            }
            if(!added){
                array<int,6> z{a[0],a[1],a[2],a[3],-1,-1};
                distinct.push_back(z);
            }
        }
        sort(distinct.begin(),distinct.end());distinct.erase(unique(distinct.begin(),distinct.end()),distinct.end());
        for(auto p:distinct){
            const int j=cycleRooms.size();cycleRooms.push_back(p);
            for(int v:p)if(v>=0)cycleAt[v].push_back(j);
        }
    }''')
rn('        islands.clear();','''        islands.clear();
        indexCycles();''')
rn('''        if(islandMode){''','''        if(islandMode){''') if '        if(islandMode){' in s else None
start=s.index('    int harvestBatch(')
pos=s.index('        if(cells.size()<3)return 0;',start)
s=s[:pos]+'''        bool fromCycle=false;
        if(!cycleAt.empty()&&!cycleAt[sample].empty()&&(A23_CYCLE_MODE==1||batchTrials%2==0)){
            const auto& options=cycleAt[sample];
            int key=-1,top=std::numeric_limits<int>::min();
            for(int r=0;r<(A23_CYCLE_MODE==3?4:1);++r){
                const int q=options[rng.index(options.size())];
                int weight=0;
                for(int v:cycleRooms[q])if(v>=0)weight+=min(size_t(6),lanes[v].size());
                if(weight>top)top=weight,key=q;
            }
            if(key>=0){
                cells.clear();cells.push_back(sample);
                for(int v:cycleRooms[key])if(v>=0&&v!=sample)cells.push_back(v);
                door=sample;fromCycle=true;++cyclicN;
            }
        }
'''+s[pos:]
rn('        batchValue+=gain-paid;batchJobs+=placed.size();batchPaid+=paid;batchSizes+=sync;',
'''        batchValue+=gain-paid;batchJobs+=placed.size();batchPaid+=paid;batchSizes+=sync;
        if(fromCycle){++cyclicKept;cyclicGain+=gain-paid;}''')
rn('<<" split_shadow_loss="<<real.splitShadowLosses<<" split_shadow_us="<<real.splitShadowUs<<" witness_pair="',
'''<<" split_shadow_loss="<<real.splitShadowLosses<<" split_shadow_us="<<real.splitShadowUs
                <<" cycle_n="<<real.cyclicN<<" cycle_kept="<<real.cyclicKept<<" cycle_gain="<<real.cyclicGain
                <<" witness_pair="''')
a.out.write_text(f'#define A23_CYCLE_MODE {a.mode}\n'+s)
