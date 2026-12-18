from pathlib import Path
s=Path('rival-cache-v2.cpp').read_text()
s='#ifndef SPARSE_RISK\n#define SPARSE_RISK 0\n#endif\n'+s
a='    int own(const Compact& b,const std::array<Greedy,8>& foe,int turn,int style)const{'
b='    // A frame depends only on the public board, not a simulated opponent type.'
x,y=s.index(a),s.index(b)
s1=s[x:y]
insertion='''        int high=*std::max_element(b.score.begin()+1,b.score.begin()+M);
'''
assert s1.count(insertion)==1
s1=s1.replace(insertion,insertion+'''        CollisionField sparse;
        bool use_sparse=false;
        Mask shared=0;
        if constexpr(SPARSE_RISK!=0){
            const Mask ours=mask;
            if constexpr(SPARSE_RISK==1)use_sparse=true;
            if constexpr(SPARSE_RISK==2){
                int pairs=0;
                for(int p=1;p<M;++p)pairs+=pop(ours&foe[p].legal_mask);
                use_sparse=pop(ours)>=8&&100*pairs<=45*(M-1)*pop(ours);
            }
            if(use_sparse)for(int p=1;p<M;++p)sparse.add(ours&foe[p].legal_mask,foe[p]);
            if constexpr(SPARSE_RISK==3)for(int p=1;p<M;++p)shared|=ours&foe[p].legal_mask;
        }
''')
old='''            double safe=1,once=0;
            for(int p=1;p<M;++p)if(foe[p].legal_mask&z){
                const double hit=(foe[p].mask&z?foe[p].chosen:0)+foe[p].random;
                once=once*(1-hit)+safe*hit;safe*=1-hit;
            }'''
new='''            double safe=1.,once=0.;
            const auto r=use_sparse?sparse.prob(z,a):(SPARSE_RISK!=3||(shared&z)?dense_risk(foe,M,z):std::pair(1.,0.));
            safe=r.first;once=r.second;'''
assert s1.count(old)==1
s=s[:x]+Path('sparse-risk.inc').read_text()+s1.replace(old,new)+s[y:]
Path('sparse-risk.cpp').write_text(s)
