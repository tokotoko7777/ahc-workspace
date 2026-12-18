from pathlib import Path
s=Path('sparse-risk.cpp').read_text()
a=s.index('    int own(const Compact&')
b=s.index('    // A frame depends only',a)
x=s[a:b]
needle='        CollisionField sparse;'
assert x.count(needle)==1
x=x.replace(needle,'''        const int candidates=pop(mask);
        int pairs=0;Mask shared_obs=0;
        for(int p=1;p<M;++p){const Mask q=mask&foe[p].legal_mask;pairs+=pop(q);shared_obs|=q;}
        const int denom=candidates*(M-1);
        dens_calls++;dens_legal+=candidates;dens_touches+=pairs;
        dens_zero_cells+=candidates-pop(shared_obs);
        dens_cells[std::min(4,denom?int(4*pairs/denom):0)]++;
        dens_no_overlap+=!shared_obs;
        CollisionField sparse;''')
a1='''    mutable long long dens_calls=0,dens_legal=0,dens_touches=0,dens_zero_cells=0,dens_no_overlap=0;
    mutable std::array<long long,5> dens_cells{};
'''
s=s[:a]+a1+x+s[b:]
where='    if(trace)std::cerr<<"Reselect "'
assert s.count(where)==1
s=s.replace(where,'''    if(trace){
        std::cerr<<"Density "<<p.dens_calls<<' '<<p.dens_legal<<' '<<p.dens_touches<<' '<<p.dens_zero_cells<<' '<<p.dens_no_overlap;
        for(auto z:p.dens_cells)std::cerr<<' '<<z;
        std::cerr<<'\\n';
    }
'''+where)
Path('risk-density.cpp').write_text(s)
