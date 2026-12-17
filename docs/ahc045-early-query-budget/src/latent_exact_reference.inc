void reference_latent(Model& model,std::vector<std::vector<std::array<int,2>>>* panel=nullptr,
            certified_mst::Clock::time_point cap=certified_mst::Clock::time_point::max()) {
    const auto began=certified_mst::Clock::now();
    const int n=model.n;
    if(model.inequalities.empty())return;
    using F=std::array<float,2>;
    struct End{uint16_t a,b;float w;};
    std::vector<int> table(n*n,-1);
    std::vector<End> ends;
    std::vector<std::pair<int,int>> compare;
    compare.reserve(model.inequalities.size());
    std::vector<int> deg(n);
    std::vector<F> low(n),high(n),center(n);
    const float scale=1.0f/std::max(1,model.width);
    for(int i=0;i<n;++i){
        const auto a=model.pos[i];low[i]={a.lx*scale,a.ly*scale};high[i]={a.rx*scale,a.ry*scale};
        for(int k=0;k<2;++k)center[i][k]=(low[i][k]+high[i][k])*0.5f;
    }
    auto intern=[&](int code) {
        if(table[code]>=0)return table[code];
        int a=code/n,b=code%n;assert(a<b);
        table[code]=ends.size();
        ends.push_back({uint16_t(a),uint16_t(b),0.0f});
        return table[code];
    };
    for(auto [a,b]:model.inequalities){
        const int u=intern(a),v=intern(b);
        ++deg[ends[u].a];++deg[ends[u].b];++deg[ends[v].a];++deg[ends[v].b];
        compare.emplace_back(u,v);
    }
    std::vector<float> dist(ends.size()),delta(ends.size()),expect(n*n);
    std::vector<F> x(n),anchor(n),vel(n),square(n),force(n);
    std::vector<float> precision(n);
    for(int i=0;i<n;++i)precision[i]=(LATENT_REG/100.0f)*std::sqrt(float(deg[i]));
    std::vector<F> slope(ends.size());
    std::vector<int> pairs;
    for(int i=0;i<n;++i)for(int j=i+1;j<n;++j)pairs.push_back(i*n+j);
    uint64_t state=0xa921a8a6931abf11ULL;
    auto random=[&](){
        state^=state<<13;state^=state>>7;state^=state<<17;
        return float((state>>40)&16777215)/16777216.0f;
    };
    int reps=0,steps=0;
    const int particles=panel?8:LATENT_PARTICLES;
    const int step_limit=panel?56:LATENT_STEPS;
    auto reserve=std::chrono::milliseconds(panel?0:120);
    const auto deadline=std::min(model.stop,cap);
    for(int j=0;j<particles;++j){
        if(certified_mst::Clock::now()+reserve>=deadline)break;
        for(int i=0;i<n;++i)for(int k=0;k<2;++k) {
            anchor[i][k]=LATENT_PRIOR ? low[i][k]+(high[i][k]-low[i][k])*random() : center[i][k];
            x[i][k]=anchor[i][k];
        }
        std::fill(vel.begin(),vel.end(),F{});std::fill(square.begin(),square.end(),F{});
        int frame=0;
        for(int it=0;it<step_limit;++it){
            if(it%4==0&&certified_mst::Clock::now()+reserve>=deadline)break;
            ++frame;
            for(int e=0;e<int(ends.size());++e){
                auto [a,b,_]=ends[e];
                float dx=x[a][0]-x[b][0],dy=x[a][1]-x[b][1];
                float d=std::sqrt(dx*dx+dy*dy+1e-10f);
                dist[e]=d;slope[e]={dx/d,dy/d};
            }
            std::fill(delta.begin(),delta.end(),0.0f);
            for(auto [large,small]:compare){
                float z=dist[small]-dist[large];
                if(z>0){delta[small]+=z;delta[large]-=z;}
            }
            std::fill(force.begin(),force.end(),F{});
            for(int e=0;e<int(ends.size());++e) {
                auto [a,b,_]=ends[e];
                for(int k=0;k<2;++k){
                    const float f=delta[e]*slope[e][k];
                    force[a][k]+=f;force[b][k]-=f;
                }
            }
            const float eta=0.021f*(1.0f-0.71f*it/step_limit);
            for(int i=0;i<n;++i)for(int k=0;k<2;++k){
                float span=std::max(0.12f,high[i][k]-low[i][k]);
                float f=force[i][k]+precision[i]*(x[i][k]-anchor[i][k])/(span*span);
                vel[i][k]=0.84f*vel[i][k]+0.16f*f;
                square[i][k]=0.96f*square[i][k]+0.04f*f*f;
                x[i][k]=std::clamp(x[i][k]-eta*vel[i][k]/(0.00001f+std::sqrt(square[i][k])),low[i][k],high[i][k]);
            }
        }
        if(frame<12)break;
        if(panel){
            std::vector<std::array<int,2>> one(n);
            for(int i=0;i<n;++i){
                auto box=model.pos[i];
                one[i]={std::clamp(int(std::lround(x[i][0]*model.width)),box.lx,box.rx),
                        std::clamp(int(std::lround(x[i][1]*model.width)),box.ly,box.ry)};
            }
            panel->push_back(std::move(one));
        }
        if constexpr(LATENT_FULL) if(!panel){
            for(int key:pairs){
                int a=key/n,b=key%n;float dx=x[a][0]-x[b][0],dy=x[a][1]-x[b][1];
                expect[key]+=std::sqrt(dx*dx+dy*dy);
            }
        }
        steps+=frame;++reps;
    }
    if(!reps||panel)return;
    const float ratio=LATENT_BLEND/100.0f;
    const float mul=model.width/float(reps);
    for(int key:pairs) {
        auto val=model.cost[key]*(1-ratio)+expect[key]*ratio*mul;
        model.cost[key]=std::clamp(val,model.lower[key],model.upper[key]);
    }
    project_bounded_order(model.cost,model.lower,model.upper,model.inequalities,6);
#ifdef AHC045_DIAGNOSTIC
    std::cerr<<"LATENT "<<reps<<' '<<steps<<' '<<ends.size()<<' '<<compare.size()<<' '
        <<std::chrono::duration_cast<std::chrono::microseconds>(certified_mst::Clock::now()-began).count()<<'\n';
#endif
}
