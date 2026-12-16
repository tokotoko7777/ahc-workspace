    void spread(mt19937 rng,int work,Clock::time_point stop){
        constexpr bool kick=J25_START==6;
        vector<vector<int>> kept;
        double current=0.,best=0.;
        if constexpr(kick){kept=g;best=current=trueModel();}
        int stagnant=0;
        for(int it=0;it<work;++it){
            if((it&63)==0&&Clock::now()>=stop)break;
            const int k=min(d,2+int(rng()%5));
            int a[K],used=0;
            unsigned old[K]{};
            int hu[K],nitem=0;
            for(int i=0;i<k;++i){
                int z=rng()%(d-i);
                unsigned left=((1u<<d)-1)^unsigned(used);
                while(z--)left&=left-1;
                const int v=countr_zero(left);a[i]=v;used|=1<<v;
                int take=1;
                if(it%3==0&&i==0)take=2;
                if(it%3==0&&i==1)take=0;
                take=min(take,int(g[v].size()));
                if(take){
                    const int r=rng()%g[v].size();
                    hu[nitem]=g[v][r];old[i]|=1u<<nitem++;
                    if(take==2){
                        int q=rng()%(g[v].size()-1);q+=q>=r;
                        hu[nitem]=g[v][q];old[i]|=1u<<nitem++;
                    }
                }
            }
            double c[K][1<<K], one[K][K]{};
            const unsigned universe=(1u<<nitem)-1;
            assert(nitem<=K);
            for(int i=0;i<k;++i){
                const int v=a[i];
                c[i][0]=g[v].size()==popcount(old[i])?INFINITY:0.;
                for(int j=0;j<nitem;++j){
                    const int x=hu[j];double z=F[v][x];
                    for(unsigned q=old[i];q;q&=q-1)z-=H[hu[countr_zero(q)]][x];
                    c[i][1<<j]=one[i][j]=2.*z+H[x][x];
                    for(int h=0;h<j;++h)c[i][(1<<j)|(1<<h)]=one[i][j]+one[i][h]+2.*H[x][hu[h]];
                }
            }
            const int forced = kick&&it%7==0&&old[0]?countr_zero(old[0]):-1;
            auto p=ahc_capacitated_batch::solve(k,nitem,[&](int v,unsigned x){
                return v==0&&forced>=0&&(x>>forced&1u)?INFINITY:c[v][x];
            });
            double origin=0.;
            for(int i=0;i<k;++i)origin+=c[i][old[i]];
            if(forced<0)assert(isfinite(p.value)&&p.value<=origin+1.e-8);
            ++info.attempts;
            if(!isfinite(p.value))continue;
            const double step=p.value-origin;
            if(step>=-1.e-10){
                if(forced<0)continue;
                const double f=1.-double(it)/work,T=.045*f*f*f+.00001;
                if(step>.45||generate_canonical<double,32>(rng)>=exp(-step/T))continue;
            }
            int touched=0;
#ifdef J25_START_CHECK
            const double was=trueModel();
#endif
            for(int i=0;i<k;++i){
                unsigned del=old[i]&~p.assigned[i],add=p.assigned[i]&~old[i];
                const int v=a[i];
                touched+=del||add;
                for(;del;del&=del-1){
                    const int x=hu[countr_zero(del)];
                    auto j=find(g[v].begin(),g[v].end(),x);
                    assert(j!=g[v].end());
                    *j=g[v].back();g[v].pop_back();
                    for(int h=0;h<n;++h)F[v][h]-=H[x][h];
                }
                for(;add;add&=add-1){
                    const int x=hu[countr_zero(add)];
                    g[v].push_back(x);for(int h=0;h<n;++h)F[v][h]+=H[x][h];
                }
                assert(!g[v].empty());
            }
            if(step<0)++info.improve;
            info.multi+=touched>=3;
#ifdef J25_START_CHECK
            assert(std::abs(was-trueModel()-(origin-p.value))<1.e-7*(1.+abs(origin-p.value)));
#endif
            if constexpr(kick){
                current+=step;
                if(current<best-1.e-10){best=current;kept=g;stagnant=0;}
                else if(++stagnant>90){g=kept;current=best;update();stagnant=0;}
            }
        }
        if constexpr(kick){g=move(kept);update();}
    }
