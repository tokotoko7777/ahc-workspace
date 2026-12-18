    // Index only with a bit in touched. Maintaining the exact opponent order
    // gives the very same two recurrences as scanning by our destination.
    struct CollisionField {
        std::array<double,100> none,once;
        Mask touched=0;
        void add(Mask cells,const Greedy& foe){
            for(;cells;){
                const int a=pull(cells);const Mask z=bit(a);
                if(!(touched&z)){touched|=z;none[a]=1.;once[a]=0.;}
                const double hit=(foe.mask&z?foe.chosen:0)+foe.random;
                once[a]=once[a]*(1.-hit)+none[a]*hit;none[a]*=1.-hit;
            }
        }
        std::pair<double,double> prob(Mask z,int a)const{
            if(!(touched&z))return {1.,0.};
            return {none[a],once[a]};
        }
    };
    static std::pair<double,double> dense_risk(const std::array<Greedy,8>& foe,int m,Mask z){
        double safe=1.,once=0.;
        for(int p=1;p<m;++p)if(foe[p].legal_mask&z){
            const double hit=(foe[p].mask&z?foe[p].chosen:0)+foe[p].random;
            once=once*(1-hit)+safe*hit;safe*=1-hit;
        }
        return {safe,once};
    }
    static CollisionField sparse_risk(const std::array<Greedy,8>& foe,int m,Mask choices) {
        CollisionField q;
        for(int p=1;p<m;++p)q.add(choices&foe[p].legal_mask,foe[p]);
        return q;
    }
