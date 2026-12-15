    struct Shock {
        double none=0,dups=0,mean=0;
        std::array<double,8> one{};
    };
    Shock counterfactual(const Compact& b,int a,const std::array<Prob,8>& prob)const{
        const int o=b.owner[a],lv=b.level[a];
        const int high=*std::max_element(b.score.begin()+1,b.score.begin()+M);
        std::array<double,8> harm{};
        double w=0;
        for(int p=1;p<M;++p){
            harm[p]=std::exp(std::max(-32.,(double(b.score[p])/high-1.)*7.5));w+=harm[p];
        }
        const double ratio=double(b.score[0])/high;
        for(int p=1;p<M;++p)harm[p]*=ratio/w;
        Shock d;
        const int our=o==0&&lv<U?V[a]:0;
        d.none=o==0?our:o==8?V[a]:V[a]*(harm[o]+(lv==1));
        d.dups=our;
        for(int p=1;p<M;++p){
            double z;
            if(o==0)z=our+V[a]*(1+(lv==1?harm[p]:0));
            else if(o==p)z=0;
            else if(o==8)z=V[a]*harm[p];
            else z=V[a]*((lv==1?harm[p]:0)-harm[o]);
            d.one[p]=z;
        }
        double v0=1,v1=0;
        for(int p=1;p<M;++p)v0*=1-prob[p][a];
        d.mean=v0*d.none;
        for(int p=1;p<M;++p){
            double x=prob[p][a];
            for(int j=1;j<M;++j)if(j!=p)x*=1-prob[j][a];
            v1+=x;
            d.mean+=x*d.one[p];
        }
        d.mean+=(1-v0-v1)*d.dups;
        return d;
    }
    double root_sample(Shock d,const std::array<int,8>& proposed,int a)const{
        int q=0;
        for(int p=1;p<M;++p)if(proposed[p]==a){
            if(q)return d.dups;
            q=p;
        }
        return q?d.one[q]:d.none;
    }
