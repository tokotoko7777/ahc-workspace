from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'candidate.cpp').read_text()
def edit(a,b):
 global s
 assert s.count(a)==1,(a[:100],s.count(a))
 s=s.replace(a,b)
edit('''#ifndef RISK_GATE
#define RISK_GATE 0
#endif''','''#ifndef RISK_GATE
#define RISK_GATE 0
#endif
#ifndef ACCESS_LEAF
#define ACCESS_LEAF 0
#endif''')
edit('''    double compact_value(const Compact& b,const double scale) const{''','''    double frontier_value(const Compact& b,double scale,int turn)const{
        const int remaining=T-turn;
        if(remaining<2)return compact_value(b,scale);
        std::array<Mask,8> reach{},other{};
        for(int p=0;p<M;++p)reach[p]=legal(b,p);
        Mask cover=0,multiple=0;
        for(int p=0;p<M;++p){multiple|=cover&reach[p];cover|=reach[p];}
        std::array<double,8> estimate{};
        for(int p=0;p<M;++p){
            const Mask safe=reach[p]&~multiple;
            // Public-state option values: several best moves in the frontier
            // rather than a count of cells already owned by the player.
            double best=0,second=0,third=0;
            Mask relevant=reach[p]&(~b.mine[p]|~b.full);
            for(Mask vg:value_groups){
                Mask q=vg&relevant;
                for(;q;){
                    const int a=pull(q),o=b.owner[a],lv=b.level[a];
                    const bool free=(safe&bit(a))!=0;
                    double weight=o==8?(free?1.30: .82):
                        o==p?(free?.86:.72):
                        lv==1?(free?1.16:.66):(free?.72:.39);
                    if(ACCESS_LEAF==2){
                        // A disconnected piece-basin cannot reinforce its
                        // remote territory; cap the contribution by available
                        // fortification turns.
                        if(o==p)weight*=(1+.10*std::min(U-lv,remaining));
                        if(o!=8&&o!=p&&lv>1)weight*=.90;
                    }
                    const double value=V[a]*weight;
                    if(value>best)third=second,second=best,best=value;
                    else if(value>second)third=second,second=value;
                    else if(value>third)third=value;
                }
                if(third>0&&vg&&1.35*V[first(vg)]<=third)break;
            }
            const double confidence=std::min(1.,(remaining-1.)/7.);
            estimate[p]=b.score[p]+confidence*(best+(.55*second+.3*third))* (ACCESS_LEAF==2?1.45:1.25);
        }
        return std::log1p(estimate[0] / *std::max_element(estimate.begin()+1,estimate.begin()+M))*scale;
    }
    double compact_value(const Compact& b,const double scale) const{''')
edit('''                double tail=compact_value(b,scale);''','''                double tail=ACCESS_LEAF?frontier_value(b,scale,t+horizon):compact_value(b,scale);''')
(p/'candidate.cpp').write_text(s)
