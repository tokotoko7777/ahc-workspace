namespace spacing25 {
struct Row {
    int a=-1,b=-1;
    double base=0;
    ahc::positive_tilt site;
    double value(const Moments& m) const {
        return base+(a<0?0.:m.mean[a])-(b<0?0.:m.mean[b]);
    }
    double variance(const Moments& m) const {
        return (a<0?0.:m.C[a][a])+(b<0?0.:m.C[b][b])-(a<0||b<0?0.:2*m.C[a][b]);
    }
    bool adapt(Moments& m){
        const auto z=site.next(value(m),variance(m),.55,.00005);
        if(!z)return false;
        std::array<double,100> u;
        for(int i=0;i<m.n;++i)u[i]=(a<0?0.:m.C[a][i])-(b<0?0.:m.C[b][i]);
        for(int i=0;i<m.n;++i){
            m.mean[i]+=z.mean*u[i];
            auto * const r=m.C[i].data();const double s=z.cov*u[i];
            for(int j=0;j<m.n;++j)r[j]-=s*u[j];
        }
        return true;
    }
};
struct Update {
    std::vector<Row> rows;
    int mode=0,index=0,calls=0,moved=0;
    void prepare(Moments& m,const std::vector<std::vector<int>>& ord,double limit,int policy) {
        mode=policy;
        if(int(ord.size())!=m.n)return; // do not hallucinate within-bucket gaps
        int prev=-1;
        for(const auto& b:ord){ rows.push_back({b[0],prev,0.,{}});prev=b[0]; }
        rows.push_back({-1,prev,limit,{}});
        for(auto& r:rows)if(!r.site.reset(r.value(m),r.variance(m))){rows.clear();break;}
    }
    void apply(Moments& m){
        if(rows.empty())return;
        if(mode==7 || mode==8) {
            const int count=mode==7?1:3;
            for(int i=0;i<count;++i){
                ++calls;moved+=rows[index].adapt(m);
                if(++index==int(rows.size()))index=0;
            }
        }else if(mode==9){
            if(m.updates%16)return;
            for(int t=0;t<6;++t){
                int k=-1;double worst=1.4;
                for(int i=0;i<int(rows.size());++i) {
                    const double v=rows[i].variance(m);
                    if(v>0. && rows[i].value(m)/std::sqrt(v)<worst){
                        worst=rows[i].value(m)/std::sqrt(v);k=i;
                    }
                }
                if(k<0)break;
                ++calls;bool ok=rows[k].adapt(m); moved+=ok;
                if(!ok)break;
            }
        }
    }
};
inline Update updater;
}
