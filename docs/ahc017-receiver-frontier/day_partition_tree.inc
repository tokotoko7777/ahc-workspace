namespace day_partition {
// Min-plus subset convolution for disjoint assignments over a run of days.
// Row changes only touch ancestors. Row witnesses are reconstructed lazily.
template<class Cost,unsigned MaxDays=32,unsigned States=8>
struct Tree {
    using ResultT=Result<Cost,MaxDays,States>;
    static_assert(MaxDays>0&&(MaxDays&(MaxDays-1))==0);
    unsigned days=0,base=1,full=0;
    Cost inf;
    std::array<std::array<Cost,States>,2*MaxDays> t{};
    std::array<std::array<unsigned char,States>,MaxDays> witness{};
    Tree(Cost inf):inf(inf){}
    void pull(unsigned k) {
        const auto& l=t[k*2];const auto& r=t[k*2+1];
        for(unsigned mask=0;mask<=full;++mask){
            auto best=inf;unsigned selected=0;
            for(unsigned s=mask;;s=(s-1)&mask){
                const auto a=l[s],b=r[mask^s];
                if(a<inf&&b<inf&&a+b<best){best=a+b;selected=s;}
                if(!s)break;
            }
            t[k][mask]=best;witness[k][mask]=static_cast<unsigned char>(selected);
        }
    }
    void initialize(const Cost (&cost)[MaxDays][States],unsigned nd,unsigned state) {
        days=nd;full=state;assert(days<=MaxDays&&full<States);
        base=1;while(base<days)base*=2;
        for(unsigned i=0;i<base;++i) {
            auto& v=t[base+i];
            if(i<days)std::copy_n(cost[i],full+1,v.begin());
            else{v.fill(inf);v[0]=0;}
        }
        for(unsigned k=base-1;k;--k)pull(k);
    }
    void update(unsigned j,const Cost* row) {
        assert(j<days);
        unsigned k=base+j;
        std::copy_n(row,full+1,t[k].begin());
        for(k/=2;k;k/=2)pull(k);
    }
    ResultT best() const {
        ResultT answer{t[1][full],{}};
        if(answer.cost>=inf)return answer;
        auto recall=[&](auto self,unsigned k,unsigned m)->void {
            if(!m)return;
            if(k>=base){assert(k-base<days);answer.assigned[k-base]=m;return;}
            const unsigned left=witness[k][m];
            self(self,k*2,left);self(self,k*2+1,m^left);
        };
        recall(recall,1,full);
        return answer;
    }
};
}
