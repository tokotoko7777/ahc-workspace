    static constexpr int ford_cost(int n){
        int z=0;
        for(int k=1;k<=n;++k)z+=std::bit_width(unsigned((3*k-1)/4));
        return z;
    }
    static constexpr int mandatory(int m) {
        return (FJ_PLAN==2?ford_cost(m):sort_cost(m))+sort_cost(m-1);
    }
    V ford(const V& v){
        int n=v.size();if(n<2)return v;
        int oriq=budget;
        V upper,lower;
        for(int j=1;j<n;j+=2){
            P x=v[j-1],y=v[j];
            if(sign(x,y)>0)std::swap(x,y);
            lower.push_back(x);upper.push_back(y);
        }
        auto order=ford(upper);
        V delay;
        for(auto z:order){
            int i=0;while(upper[i].pos!=z.pos)++i;
            delay.push_back(lower[i]);
        }
        if(n%2)delay.push_back(v.back());
        V chain=order;chain.insert(chain.begin(),delay[0]);
        const int items=delay.size();
        for(int a=1,b=3;a<items;){
            for(int j=std::min(items,b)-1;j>=a;--j){
                const auto item=delay[j];
                int lo=0,hi=chain.size();
                if(j<int(order.size())){
                    hi=0;while(chain[hi].pos!=order[j].pos)++hi;
                }
                while(lo<hi){
                    int k=(lo+hi)/2;
                    if(sign(item,chain[k])<0)hi=k;else lo=k+1;
                }
                chain.insert(chain.begin()+lo,item);
            }
            int c=b+2*a;a=b;b=c;
        }
        assert(oriq-budget<=ford_cost(n));return chain;
    }
