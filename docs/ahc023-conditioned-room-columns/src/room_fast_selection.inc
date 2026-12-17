    struct FastBin {int i,n;};
    using Profile=std::vector<FastBin>;
    const int B=C.B,K=rooms.size();
    std::vector<std::vector<Profile>> plans(K);
    std::vector<std::vector<int>> days(K);
    std::vector<int> have(B*B),need(B*B),spare(B*B);
    std::vector<unsigned char> first(B*B);
    for(int d=2;d<B;++d)for(int s=1;s<d;++s)have[d*B+s]=stock[s*B+d];
    int old=0,nodes=0;
    for(int i=0;i<K;++i){
        old+=rooms[i].plan[0].req.value;
        std::vector<unsigned char> seen(B);
        for(const auto& R:rooms[i].plan){
            std::vector<int> x;
            for(auto q:R.jobs){
                const int d=C.e(q.type);assert(1<=q.day&&q.day<d);
                x.push_back(d*B+q.day);seen[d]=1;
            }
            std::sort(x.begin(),x.end());
            Profile profile;
            for(int j=0,k;j<int(x.size());j=k){
                k=j+1;while(k<int(x.size())&&x[k]==x[j])++k;
                profile.push_back({x[j],k-j});
            }
            plans[i].push_back(std::move(profile));
        }
        for(int d=2;d<B;++d)if(seen[d])days[i].push_back(d);
    }
    auto install=[&](const Profile& p,int sign){
        for(auto z:p){need[z.i]+=sign*z.n;assert(need[z.i]>=0);}
    };
    auto fullValue=[&](){
        int v=0;
        for(int d=2;d<B;++d){
            const int b=d*B;int pending=0;
            for(int s=1;s<d;++s){
                pending+=need[b+s];const int z=std::min(pending,have[b+s]);pending-=z;
                v+=z*(d-s+1);
            }
        }
        return v;
    };
    auto refresh=[&](int i){
        for(int d:days[i]){
            const int b=d*B;int pending=0;
            for(int s=1;s<d;++s){
                pending+=need[b+s];const int z=std::min(pending,have[b+s]);pending-=z;
                spare[b+s]=have[b+s]-z;
            }
            first[b+d]=d;
            int s0=d;
            for(int s=d-1;s>=1;--s){if(spare[b+s])s0=s;first[b+s]=s0;}
        }
    };
    auto inserted=[&](const Profile& p){
        ++nodes;int d=0,s=0,left=0,b=0,v=0;
        for(auto z:p){
            const int e=z.i/B,P=z.i%B;
            if(e!=d){d=e;s=left=0;b=z.i-P;}
            if(s<P){s=first[z.i];left=spare[b+s];}
            int c=z.n;
            while(c&&s<d){
                assert(left>0);
                const int a=std::min(c,left);v+=a*(d-s+1);c-=a;left-=a;
                if(!left){s=first[b+s+1];left=spare[b+s];}
            }
        }
        return v;
    };
    const std::vector<int> zero(K);
    auto scoreChoice=[&](const std::vector<int>& p){
        for(int i=0;i<K;++i)install(plans[i][p[i]],1);
        const int v=fullValue();
        for(int i=0;i<K;++i)install(plans[i][p[i]],-1);
        return v;
    };
    auto sweep=[&](int shift,const std::vector<int>& initial){
        auto v=initial;
        for(int i=0;i<K;++i)install(plans[i][v[i]],1);
        for(int j=0;j<K;++j){
            const int i=(shift+j)%K,at=v[i];
            install(plans[i][at],-1);refresh(i);
            int best=inserted(plans[i][at]);
            for(int k=0;k<int(plans[i].size());++k)if(k!=at){
                const int x=inserted(plans[i][k]);
                if(x>best){best=x;v[i]=k;}
            }
            install(plans[i][v[i]],1);
        }
        const int score=fullValue();
        for(int i=0;i<K;++i)install(plans[i][v[i]],-1);
        return std::pair{score,std::move(v)};
    };
    const int fixed=scoreChoice(zero);
    assert(fixed>=old);
    auto strong=std::pair{fixed,zero};
    int one=fixed;
    if(!(ROOM_FAST_COORD23==2&&seed)){
        for(int r=0;r<K;++r){
            if(r>0&&!ROOM_STOCK_PREFIX&&Clock::now()>=stop)break;
            auto q=sweep(r,zero);
            if(r==0)one=q.first;
            if(q.first>strong.first)strong=std::move(q);
        }
    }
    auto best=strong;
    if(seed){
        const int keep=scoreChoice(*seed);
        if(keep>best.first)best={keep,*seed};
    }
    if(ROOM_STOCK_PREFIX||Clock::now()<stop){
        auto q=sweep(0,best.second);
        if(q.first>best.first)best=std::move(q);
    }
    // Exact matching, approximate portfolio selection.
    const bool full=false;
