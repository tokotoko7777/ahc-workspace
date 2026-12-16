
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine.cpp').read_text()
s='#ifndef A23_ANNEAL\n#define A23_ANNEAL 1\n#endif\n#ifndef A23_FORCED_FAMILY\n#define A23_FORCED_FAMILY 0\n#endif\n'+s
def put(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
put('''    int witnessMove(int a,int b,int lo,int hi,bool reverseOrder,int rent=false) {''','''    int annealed=0,thermalAccepted=0,resetEpochs=0,annealUpdates=0;
    void resetPlanting(const vector<Task>& a) {
        for(auto& x:lanes)x.clear();
        fill(used.begin(),used.end(),0);
        for(int k=0;k<2;++k)for(int d=0;d<=t;++d){
            std::fill(blocked[k][d].begin(),blocked[k][d].end(),0);
            std::fill(demand[k][d].begin(),demand[k][d].end(),0);
        }
        if(!sid.empty()){for(auto& q:sid)q.fill(-1);fill(laneOf.begin(),laneOf.end(),-1);}
        for(auto x:a){lanes[x.cell].push_back({x.crop,x.start});paint(x.cell,{x.crop,x.start},1);}
    }
    bool annealTry(int delta,double temp,Rng* rng,int from,int to) {
        if(delta>0)return true;
        if(!A23_ANNEAL||!rng||temp<=0.0)return false;
        if(delta==0){
            if(from==to&&(rng->next()&3))return false;
            ++annealed;return true;
        }
        if(A23_ANNEAL==2||delta<=-14)return false;
        const auto u=(rng->next()>>11)*0x1.0p-53;
        if(u<exp(double(delta)/temp)){++thermalAccepted;return true;}
        return false;
    }
    int witnessMove(int a,int b,int lo,int hi,bool reverseOrder,int rent=false,double temp=0.0,Rng* thermal=nullptr) {''')
put('''                    if(plan.value>loss){
                        exactPairSaved+=plan.value-loss;''','''                    if(annealTry(plan.value-loss,temp,thermal,a,b)){
                        exactPairSaved+=max(0,plan.value-loss);''')
put('''        if(earned>loss){witnessGain+=earned-loss;++witnessKept;witnessReleased+=loss;witnessBatches+=b>=0;return earned-loss;}''','''        if((changed||!added.empty())&&annealTry(earned-loss,temp,thermal,a,b)){
            witnessGain+=earned-loss;++witnessKept;witnessReleased+=loss;witnessBatches+=b>=0;return earned-loss;
        }''')
put('''        Rng rng;int epoch=0,fit=0;
        vector<int> cells(n-1);''','''        Rng rng;int epoch=0,fit=0;
        const auto begin=Clock::now();
        auto best=tasks();
        int net=0,peak=0;
        vector<int> cells(n-1);''')
put('''            if(i==0||((style&4)&&i%140==0)){
                buildWitness(rng,style,epoch++);''','''            if(i==0||((style&4)&&i%140==0)){
                if constexpr(A23_ANNEAL==1)if(i>0&&(fit>750||net+18<peak)){
                    resetPlanting(best);net=peak;witnessGain=peak;fit=0;++resetEpochs;
                }
                buildWitness(rng,style,epoch++);''')
put('''            int y=witnessMove(v,u,lo,hi,(i&1)&&u>=0,rent);
            if(!y)++fit;else fit=0;
        }
        actualNet+=witnessGain;''','''            if(A23_FORCED_FAMILY&&u<0&&i%2&&!graph[v].empty()){
                const int test=graph[v][rng.index(graph[v].size())];
                if(test!=root)u=test;
            }
            const double elapsed=fixed?double(i)/fixed:
                double((Clock::now()-begin).count()) / max<int64_t>(1,(stop-begin).count());
            const double cover=max(0.0,1.0-elapsed);
            const double temp=A23_ANNEAL?0.32+cover*cover*2.35:0.0;
            int y=witnessMove(v,u,lo,hi,(i&1)&&u>=0,rent,temp,&rng);
            net+=y;
            if(net>peak){peak=net;best=tasks();fit=0;++annealUpdates;}else ++fit;
        }
        if(net!=peak||A23_ANNEAL)resetPlanting(best);
        assert(peak>=0);
        witnessGain=peak;actualNet+=peak;''')
put('''<<" two_lane_exact="<<real.exactPairOk<<" two_lane_gains="<<real.exactPairSaved<<' ';''','''<<" two_lane_exact="<<real.exactPairOk<<" two_lane_gains="<<real.exactPairSaved
                <<" neutral="<<real.annealed<<" uphill="<<real.thermalAccepted<<" resets="<<real.resetEpochs
                <<" record_updates="<<real.annealUpdates<<' ';''')
(p/'anneal.cpp').write_text(s)
