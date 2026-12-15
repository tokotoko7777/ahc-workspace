// Target the incumbent's reflected load, not just the half weight of the union.
int propose_direct(const Balancer& b,int ga,int gb,const vector<Partition>& path,
                   const vector<Partition>& extra,Set u,Set all,double target,
                   Book& book,auto& ask,int allowance,Partition& winner) {
    struct Candidate {Partition p; double loss;};
    std::vector<Candidate> pool;
    auto collect=[&](const auto& vv) {
        for(int i=1;i<int(vv.size());++i){
            const auto p=vv[i];
            if(find_if(pool.begin(),pool.end(),[&](const Candidate& x){return p.a==x.p.a;})!=pool.end())continue;
            pool.push_back({p,abs(p.transfer-target)});
        }
    };
    collect(path);collect(extra);
    // Two disjoint rank-certified fragments let us leave both monotone paths.
    struct Frag {int x,y;double w;};
    std::vector<Frag> f;
    const Set other=all.cut(u);
    for(int x:b.group[ga]){
        if(b.group[ga].size()>2)f.push_back({x,-1,b.w[x]});
        for(int y:b.group[gb])if(b.rank[x]>b.rank[y])f.push_back({x,y,b.w[x]-b.w[y]});
    }
    if(f.size()>=2){
        std::sort(f.begin(),f.end(),[](auto a,auto c){return tie(a.w,a.x,a.y)<tie(c.w,c.x,c.y);});
        const int samples=std::min(18,int(f.size()));
        for(int i=0;i<samples;++i){
            const int idx=i*(int(f.size())-1)/max(1,samples-1);
            const auto a=f[idx];
            const int p=std::lower_bound(f.begin(),f.end(),target-a.w,[](const Frag& j,double w){return j.w<w;})-f.begin();
            for(int j=max(0,p-2);j<min(int(f.size()),p+2);++j){
                const auto b0=f[j];
                if(a.x==b0.x || (a.y>=0&&a.y==b0.y))continue;
                Set z=u.cut(Set::one(a.x)|Set::one(b0.x));
                if(a.y>=0)z.add(a.y);
                if(b0.y>=0)z.add(b0.y);
                if(!z||!all.cut(z))continue;
                const double m=a.w+b0.w;
                pool.push_back({{z,m},abs(m-target)});
            }
        }
    }
    std::sort(pool.begin(),pool.end(),[](auto a,auto c){return tie(a.loss,a.p.a)<tie(c.loss,c.p.a);});
    int used=0;
    for(const auto& v:pool){
        const Set p=v.p.a;
        const Set x=intersection(u,p),y=all.cut(u|p);
        const int known=book.infer(x,y);
        if(known==unk && used>=allowance)break;
        const auto [sgn,cost]=known==unk?ask(x,y):pair{known,0};
        used+=cost;
        if(sgn>0&&sgn!=unk){winner=v.p;return 1;}
    }
    return 0;
}
