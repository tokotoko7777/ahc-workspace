    struct AxisCuts{
        struct Point{double pos=0.,rate=0.;};
        std::array<Point,100> x{};
        int n=0;
    };
    long long gibbs_moves=0,gibbs_cut_count=0,gibbs_aliases=0;
    static AxisCuts evidence_axis(const std::vector<RealObservation>& observations,
                     const std::array<double,5>& other,int dim,double eps) {
        AxisCuts c;
        // All real groups except the varied coordinate are held fixed.
        for(const auto& r:observations){
            if(r.ties[dim]==0||r.values[dim]<=0)continue;
            double best=-1.,selected=-1.;
            int ties=0;
            for(int k=0;k<5;++k)if(k!=dim&&r.ties[k]){
                const double v=k==4?0.:r.values[k]*other[k];
                if(v>best)best=v,ties=0;
                if(v==best)ties+=r.ties[k];
                if(k==r.kind&&(k==4||r.chosen==r.values[k]))selected=v;
            }
            if(ties==0)continue;
            const double h=best/r.values[dim];
            if(h<=.3||h>=1.)continue;
            const double gl=(selected==best)?1./ties:0.;
            const double gr=(r.kind==dim&&r.chosen==r.values[dim])?1./r.ties[dim]:0.;
            if(gl==gr)continue;
            const double lt=eps/r.legal+(1-eps)*gl;
            const double rt=eps/r.legal+(1-eps)*gr;
            assert(c.n<int(c.x.size())&&lt>0&&rt>0);
            c.x[c.n++]={h,std::log(rt)-std::log(lt)};
        }
        std::sort(c.x.begin(),c.x.begin()+c.n,[](auto a,auto b){return a.pos<b.pos;});
        return c;
    }
    static double evidence_draw(const AxisCuts& c,double u) {
        std::array<double,101> step{},lw{};
        double left=.3,a=0.,peak=-std::numeric_limits<double>::infinity();
        for(int j=0;j<=c.n;++j){
            const double right=j==c.n?1.:c.x[j].pos;
            step[j]=right-left;left=right;
            lw[j]=step[j]>0.?std::log(step[j])+a:-std::numeric_limits<double>::infinity();
            peak=std::max(peak,lw[j]);
            if(j<c.n)a+=c.x[j].rate;
        }
        double sum=0.;
        for(int j=0;j<=c.n;++j)sum+=(lw[j]=std::exp(lw[j]-peak));
        double x=std::clamp(u,0.,std::nextafter(1.,0.))*sum;
        int k=0;
        while(k<c.n&&(lw[k]<=0||x>=lw[k]))x-=lw[k++];
        const double lo=k==0?.3:c.x[k-1].pos,hi=k==c.n?1.:c.x[k].pos;
        assert(hi>lo);
        // The thresholds themselves have zero continuous mass, and do not
        // accidentally change the older exact tie-handling rule on a draw.
        const double v=lo+(hi-lo)*std::clamp(x/std::max(lw[k],1e-300),0.,1.);
        const double inside=std::nextafter(lo,hi),inside_end=std::nextafter(hi,lo);
        return inside<=inside_end?std::clamp(v,inside,inside_end):v;
    }
