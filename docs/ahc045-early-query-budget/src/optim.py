"""Build exact tight loops instead of relying on extra compiler optimization flags."""
from pathlib import Path
here=Path(__file__).resolve().parent
orig=(here/'incumbent.cpp').read_text()
def lat(src):
    p=src.index('void latent(Model& model,')
    q=src.index('\n}',p)+2
    return p,q,src[p:q]
p,q,old=lat(orig)
(here/'latent_exact_reference.inc').write_text(old.replace('void latent(','void reference_latent(')+'\n')
def rewrite(s,x,y):
    assert s.count(x)==1,x
    return s.replace(x,y)
def make_fast(base):
    a,b,v=lat(base)
    # Contiguous scalar arrays, no approximate math. Preserve the original loop nesting.
    v=rewrite(v,'using F=std::array<float,2>;','''struct F{
        float val[2];
        __attribute__((always_inline)) inline float& operator[](int i){return val[i];}
    };
    assert(n>0&&n<=800);''')
    v=rewrite(v,'std::vector<F> low(n),high(n),center(n);','F low[800],high[800],center[800];')
    v=rewrite(v,'std::vector<float> dist(ends.size()),delta(ends.size()),expect(n*n);','''std::vector<float> dist_mem(ends.size()),delta_mem(ends.size()),expect_mem(panel?0:n*n);
    auto *dist=dist_mem.data(),*delta=delta_mem.data(),*expect=expect_mem.data();''')
    v=rewrite(v,'std::vector<F> x(n),anchor(n),vel(n),square(n),force(n);','F x[800],anchor[800],vel[800],square[800],force[800];')
    v=rewrite(v,'std::vector<float> precision(n);','float precision[800];')
    v=rewrite(v,'std::vector<F> slope(ends.size());','''std::vector<F> slope_mem(ends.size());auto* slope=slope_mem.data();
    const int ne=int(ends.size()),nc=int(compare.size());
    const auto* er=ends.data();const auto* cp=compare.data();''')
    v=rewrite(v,'for(int i=0;i<n;++i)for(int j=i+1;j<n;++j)pairs.push_back(i*n+j);',
            'if(!panel){pairs.reserve(n*(n-1)/2);for(int i=0;i<n;++i)for(int j=i+1;j<n;++j)pairs.push_back(i*n+j);}')
    for k,count in [('vel','n'),('square','n'),('delta','ne'),('force','n')]:
        v=rewrite(v,f'std::fill({k}.begin(),{k}.end(),',f'std::fill_n({k},{count},')
    v=v.replace('for(int e=0;e<int(ends.size());++e){','for(int e=0;e<ne;++e){')
    v=v.replace('auto [a,b,_]=ends[e];','auto [a,b,_]=er[e];')
    v=rewrite(v,'for(auto [large,small]:compare){','for(int j=0;j<nc;++j){int large=cp[j].first,small=cp[j].second;')
    v=v.replace('std::sqrt(','__builtin_sqrtf(')
    v=rewrite(v,'float span=std::max(0.12f,high[i][k]-low[i][k]);','float span=high[i][k]-low[i][k];if(span<0.12f)span=0.12f;')
    v=rewrite(v,'x[i][k]=std::clamp(x[i][k]-eta*vel[i][k]/(0.00001f+__builtin_sqrtf(square[i][k])),low[i][k],high[i][k]);',
              '''float u=x[i][k]-eta*vel[i][k]/(0.00001f+__builtin_sqrtf(square[i][k]));
                x[i][k]=u<low[i][k]?low[i][k]:u>high[i][k]?high[i][k]:u;''')
    base=base[:a]+v+base[b:]
    # Subsequent nearest rows of the same initial regroup, same tie order.
    base=rewrite(base,'''std::partial_sort(nodes.begin(),nodes.begin()+span,nodes.end(),
                [&](int u,int v){return std::pair{w[a*n+u],u}<std::pair{w[a*n+v],v};});''',
             '''const float* row=w.data()+n*a;
            iq045::nearest<28>(n,-1,span,[&](int i){return row[i];},nodes.data());''')
    base=rewrite(base,'const int cap=std::min({IR_EARLY_CAP,(512+m.limit-1)/m.limit,std::max(0,m.budget-compulsory-30)});\n    return cap;', '''const int cap=std::min({IR_EARLY_CAP,(512+m.limit-1)/m.limit,std::max(0,m.budget-compulsory-30)});
    // Always retain all compulsory small groups, boundary warmups and late phase.
    const int room=std::max(0,m.budget-compulsory-30);
    if constexpr(IQ_PRESSURE==1)return std::min({(2*m.n+m.limit-1)/m.limit,room,192});
    if constexpr(IQ_PRESSURE==2)return std::min(224,(room*2)/3);
    if constexpr(IQ_PRESSURE==3)return std::min(256,room*4/5);
    return cap;''')
    return base
