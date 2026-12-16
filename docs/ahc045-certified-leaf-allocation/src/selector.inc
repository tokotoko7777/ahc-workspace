    std::vector<int> select(const std::vector<Choice>& scored) {
        const float floor=0.013f*m.width+2;
        std::vector<int64_t> mass;
        for(const auto& c:scored){
            if(c.score<=floor)break;
            mass.push_back(std::max<int64_t>(1,std::llround(double(c.score-floor)*1024)));
        }
        int n=mass.size(),all=0,non=0,singles=0,components=0;
        std::vector<unsigned char> busy(m.m),orig(n);
        std::vector<int> greedy,inter,exact,wide;
        auto single=[&](int i){return g[scored[i].x.A].size()==1||g[scored[i].x.B].size()==1;};
        auto use=[&](int i){auto x=scored[i].x;
            if(busy[x.A]||busy[x.B])return false;
            busy[x.A]=busy[x.B]=1;return true;};
        auto sum=[&](const auto& v){int64_t out=0;for(int j:v)out+=mass[j];return out;};
        auto matching=[&](){
            std::vector<ahc045_match::Edge> e;
            std::vector<int> from;
            for(int i=0;i<n;++i)if(single(i)){
                auto x=scored[i].x;
                if(busy[x.A]||busy[x.B])continue;
                if(g[x.A].size()!=1)std::swap(x.A,x.B);
                // Preserve the same greedy offer on exact model ties, where possible.
                e.push_back({x.A,x.B,mass[i]*(m.m+1)+orig[i]});from.push_back(i);
            }
            all+=e.size();
            auto r=ahc045_match::solve(m.m,m.m,e,SB_COMPONENT);
            for(int &i:r)i=from[i];
            return r;
        };
        auto t0=Clock::now();
        for(int i=0;i<n;++i)if(use(i)){
            greedy.push_back(i);orig[i]=1;if(!single(i))inter.push_back(i);else ++singles;
        }
        std::fill(busy.begin(),busy.end(),0);
        for(int i:inter){bool ok=use(i);assert(ok);}
        exact=matching();non=inter.size();
        exact.insert(exact.end(),inter.begin(),inter.end());
        std::sort(exact.begin(),exact.end());
        assert(sum(exact)>=sum(greedy));
        if constexpr(SB_POLICY==3||SB_POLICY==4){
            std::fill(busy.begin(),busy.end(),0);
            wide=matching();
            for(int i:wide){bool ok=use(i);assert(ok);}
            for(int i=0;i<n;++i)if(!single(i)&&use(i))wide.push_back(i);
            std::sort(wide.begin(),wide.end());
        }
        auto actual=greedy;
        if constexpr(SB_POLICY!=2&&SB_POLICY!=4){
            if(sum(exact)>sum(actual))actual=exact;
            if(sum(wide)>sum(actual))actual=wide;
        }
        int changed_keys=0;
        for(int j:actual)changed_keys+=!orig[j];
#ifdef AHC045_DIAGNOSTIC
        std::cerr<<"MATCH "<<n<<' '<<all<<' '<<non<<' '<<singles<<' '<<sum(greedy)<<' '
          <<sum(exact)<<' '<<sum(wide)<<' '<<sum(actual)<<' '<<changed_keys<<' '
          <<std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-t0).count()<<'\n';
        if constexpr(SB_TRACE){
            for(int h=0;h<m.m;++h){
                std::cerr<<"MEMBERS "<<h;
                for(int j:g[h])std::cerr<<' '<<j;
                std::cerr<<'\n';
            }
            for(auto [name,ptr]:std::initializer_list<std::pair<const char*,const std::vector<int>*>>{
                  {"basis",&greedy},{"residual",&exact},{"first",&wide},{"selected",&actual}}) {
                std::cerr<<"PICK "<<name;
                for(int i:*ptr)std::cerr<<' '<<i;
                std::cerr<<'\n';
            }
            for(int i=0;i<n;++i) {
                auto z=scored[i].x;
                std::cerr<<"OFFER "<<z.A<<' '<<z.B<<' '<<z.a<<' '<<z.b<<' '<<z.a2<<' '<<z.b2<<' '
                  <<g[z.A].size()<<' '<<g[z.B].size()<<' '<<mass[i]<<'\n';
            }
        }
#endif
        return actual;
    }
