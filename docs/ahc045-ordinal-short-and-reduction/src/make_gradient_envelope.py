from pathlib import Path
r=Path(__file__).resolve().parent.parent
s=(r/'src/pruned-gradient-probe.cpp').read_text()
s=s.replace('bool prune=false,std::array<int,4>* count=nullptr,',
            'int mode=0,std::array<int,4>* count=nullptr,std::uint64_t* checked=nullptr,')
a=s.index('    for(auto [a,b]:model.inequalities){')
b=s.index('    if(count)*count=',a)
s=s[:a]+'''    for(auto [a,b]:model.inequalities){
        const int u=intern(a),v=intern(b);
        ++deg[ends[u].a];++deg[ends[u].b];++deg[ends[v].a];++deg[ends[v].b];
        compare.emplace_back(u,v);
    }
    const int edges_before=ends.size();
    struct Bound{float low,high;};
    std::vector<Bound> real_bounds;
    std::vector<unsigned char> dead;
    if(mode){
        F cap[800];
        for(int u=0;u<n;++u)for(int k=0;k<2;++k){
            // The initial anchor expression is monotone in the random draw
            // in [0,1); round the conservative extremum by the same operations.
            cap[u][k]=std::max(high[u][k],low[u][k]+(high[u][k]-low[u][k]));
        }
        real_bounds.reserve(ends.size());
        auto dnorm=[](float x,float y){return __builtin_sqrtf(x*x+y*y+1e-10f);};
        for(const auto e:ends){
            F near{},far{};
            for(int k=0;k<2;++k){
                // Monotone round-to-nearest subtraction bounds normalized
                // floats before any integer distance rounding occurs.
                const float a=low[e.a][k]-cap[e.b][k];
                const float b=cap[e.a][k]-low[e.b][k];
                near[k]=std::max({0.0f,a,-b});
                far[k]=std::max(std::abs(a),std::abs(b));
            }
            real_bounds.push_back({std::nextafter(dnorm(near[0],near[1]),-std::numeric_limits<float>::infinity()),
                                   std::nextafter(dnorm(far[0],far[1]),std::numeric_limits<float>::infinity())});
        }
        dead.resize(compare.size());
        for(int i=0;i<int(compare.size());++i){
            const auto [large,small]=compare[i];
            dead[i]=real_bounds[small].high<=real_bounds[large].low;
        }
    }
    if(mode==1){
        // Compact ranks and edges independently, preserving original order:
        // gradient zeros were never added; nonzero accumulation order stays.
        int to=0;
        for(int i=0;i<int(compare.size());++i)if(!dead[i])compare[to++]=compare[i];
        compare.resize(to);
        std::vector<int> remap(ends.size(),-1);
        for(auto [a,b]:compare)remap[a]=remap[b]=0;
        int k=0;
        for(int i=0;i<int(ends.size());++i)if(remap[i]==0){
            ends[k]=ends[i];remap[i]=k++;
        }
        ends.resize(k);
        for(auto& [a,b]:compare){a=remap[a];b=remap[b];}
    }
''' +s[b:]
s=s.replace('''                float z=dist[small]-dist[large];
                if(z>0)''','''                float z=dist[small]-dist[large];
                if(mode==2&&dead[j]){assert(z<=0);++*checked;}
                if(z>0)''')
s=s.replace('        const bool fast=i!=repeat;','        const int fast=i==2?2:int(i!=repeat);')
s=s.replace('for(int repeat=0;repeat<2;++repeat)for(int i=0;i<2;++i){',
            'for(int repeat=0;repeat<2;++repeat)for(int i=0;i<(repeat?2:3);++i){')
s=s.replace('        latent_clear_compare(m,&next,certified_mst::Clock::time_point::max(),nullptr,fast,&stats,&bits);',
            '''        std::uint64_t checked=0;
        latent_clear_compare(m,&next,certified_mst::Clock::time_point::max(),nullptr,fast,&stats,&checked,&bits);''')
s=s.replace("<<bits.size()<<'\\n';","<<bits.size()<<' '<<checked<<'\\n';")
(r/'src/gradient-envelope-probe.cpp').write_text(s)
p=(r/'src/pruned_gradient_probe.py').read_text().replace("R/'build/pruned-gradient-probe'","R/'build/gradient-envelope-probe'")
p=p.replace('assert len(text)==4','assert len(text)==5').replace('cpu_us coords_equal','cpu_us coords_equal zero_verified')
(r/'src/gradient_envelope_probe.py').write_text(p)
