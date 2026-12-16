    // A retained pair is a legal two-item moving unit, not a full freeze.
    // Either partner can leave as an individual, and later reunite.
    vector<int> mate(n,-1),owner(n);
    for(auto& u:bundle)if(u.size()==2)mate[u[0]]=u[1],mate[u[1]]=u[0];
    for(int a=0;a<d;++a)for(int i:p.g[a])owner[i]=a;
    double cur=p.trueModel(),recordFull=cur;
    auto keep=p.g;
    for(int it=0;it<J25_BLOCK_STEPS*6;++it){
        if((it&127)==0&&cert::Clock::now()>=stop)break;
        const int a=rng()%d,c0=rng()%(d-1),c=c0+(c0>=a);
        const int x=p.g[a][rng()%p.g[a].size()],y=p.g[c][rng()%p.g[c].size()];
        int ids[4]{x},s[4]{1,1,-1,-1};
        const bool A=it%3!=0&&mate[x]>=0&&owner[mate[x]]==a;
        const bool C=it%7!=0&&mate[y]>=0&&owner[mate[y]]==c;
        const int nA=A?2:1;
        if(A)ids[1]=mate[x];
        const int nC=it%5==0&&p.g[a].size()>unsigned(nA)?0:C?2:1;
        if(nC)ids[nA]=y;
        if(nC==2)ids[nA+1]=mate[y];
        const int z=nA+nC;
        for(int i=0;i<z;++i)s[i]=i<nA?1:-1;
        double k=0.;
        for(int i=0;i<z;++i){
            const int u=ids[i];
            k+=s[i]*(p.F[c][u]-p.F[a][u]);
            for(int j=0;j<z;++j)k+=s[i]*s[j]*p.H[u][ids[j]];
        }
        k*=2.;
        const double f=1.-double(it)/(J25_BLOCK_STEPS*6),T=.045*f*f*f+.00001;
        if(k>0.&&(k>T*12||generate_canonical<double,32>(rng)>=exp(-k/T)))continue;
        for(int i=0;i<z;++i){
            const int u=ids[i],a0=i<nA?a:c,c0=i<nA?c:a;
            auto& src=p.g[a0];
            auto z=find(src.begin(),src.end(),u);
            assert(z!=src.end());*z=src.back();src.pop_back();
            p.g[c0].push_back(u);owner[u]=c0;
        }
        for(int j=0;j<n;++j){
            double q=0.;
            for(int i=0;i<z;++i)q+=s[i]*p.H[ids[i]][j];
            p.F[a][j]-=q;p.F[c][j]+=q;
        }
        cur+=k;
#ifdef J25_START_CHECK
        if((it&63)==0)assert(abs(cur-p.trueModel())<1.e-7*(1+abs(cur)));
#endif
        if(cur<recordFull-1.e-10){
            recordFull=cur;keep=p.g;info.split+=nA==2||nC==2;
        }
    }
    p.g=move(keep);p.update();
