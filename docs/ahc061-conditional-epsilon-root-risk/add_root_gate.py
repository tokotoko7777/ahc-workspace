from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'candidate.cpp').read_text()
def edit(a,b):
    global s
    assert s.count(a)==1,(a[:90],s.count(a))
    s=s.replace(a,b)
edit('''#ifndef ACCESS_LEAF
#define ACCESS_LEAF 0
#endif''','''#ifndef ACCESS_LEAF
#define ACCESS_LEAF 0
#endif
#ifndef EXACT_ROOT
#define EXACT_ROOT 0
#endif
#ifndef MODE_GATED_EPS
#define MODE_GATED_EPS 0
#endif''')
# Gated fallback is used only in preregistered player regimes. If it selects the
# old path, reproduce the old fixed epsilon particles and timings.
edit('''    void eps_setup(){''','''    bool use_eps()const{
        return INTEGRATE_EPS && (MODE_GATED_EPS==0 || (MODE_GATED_EPS==1?M==2:M>=3));
    }
    void eps_setup(){''')
edit('''        if constexpr(INTEGRATE_EPS) {
            eps_setup();''','''        if(use_eps()) {
            eps_setup();''')
s=s.replace('if constexpr(INTEGRATE_EPS)post=eps_post[p][at];','if(use_eps())post=eps_post[p][at];')
s=s.replace('if constexpr(INTEGRATE_EPS){trial=eps_refit','if(use_eps()){trial=eps_refit')
s=s.replace('if constexpr(INTEGRATE_EPS)post=trial;','if(use_eps())post=trial;')
s=s.replace('if constexpr(INTEGRATE_EPS){x[4]=post.mean;','if(use_eps()){x[4]=post.mean;')
s=s.replace('if constexpr(INTEGRATE_EPS)eps_post[p]=relocated_eps;','if(use_eps())eps_post[p]=relocated_eps;')
s=s.replace('if constexpr(INTEGRATE_EPS){\n                    EDist','if(use_eps()){\n                    EDist')
s=s.replace('if constexpr(INTEGRATE_EPS&&SAMPLE_EPS)c.noise','if(use_eps()&&SAMPLE_EPS)c.noise')
s=s.replace('k<(INTEGRATE_EPS?4:5)','k<(use_eps()?4:5)')
edit('''        int pick=s.piece[0];
        double best=-1e30;
        for(int a:choices[0]) {''','''        Compact root_for_value;
        if(EXACT_ROOT)root_for_value=compact(s);
        int pick=s.piece[0];
        double best=-1e30;
        for(int a:choices[0]) {''')
edit('''            double value=V[a]*gain;
#ifdef AHC061_ACCESS''','''            double value=V[a]*gain;
            if(EXACT_ROOT){
                const auto delta=counterfactual(root_for_value,a,probs);
                const double gross=EXACT_ROOT==2?.62:.42;
                value=value*(1.-gross)+gross*delta.mean;
                // Exclusively leading to another frontier may be preferable
                // to one more copy of the same reinforcement.
                if(EXACT_ROOT==2&&capture&&remaining>.12){
                    double next=0;
                    const Mask access=(legal(root_for_value,0)|root_for_value.occupied)&all;
                    for(Mask q=grow(bit(a))&~access&all;q;){
                        const int u=pull(q);
                        if(root_for_value.unclaimed&bit(u))next=std::max(next,.18*V[u]);
                    }
                    value+=safe*remaining*next;
                }
            }
#ifdef AHC061_ACCESS''')
# Optional candidate-only stratification by public type when the repeated best
# scoring moves are all variants of the same plan.
edit('''        if(mode>0)return ledger(ranked,probs,turn,deadline);''','''        if(EXACT_ROOT==2 && int(ranked.size())>shortlist && shortlist>=5){
            std::array<char,5> seen{};
            for(int j=0;j<shortlist-2;++j)seen[type(s,0,ranked[j].second)]=1;
            int out=shortlist-2;
            for(int i=out;i<int(ranked.size())&&out<shortlist;++i){
                const int k=type(s,0,ranked[i].second);
                if(seen[k])continue;
                seen[k]=1;
                std::rotate(ranked.begin()+out,ranked.begin()+i,ranked.begin()+i+1);
                ++out;
            }
        }
        if(mode>0)return ledger(ranked,probs,turn,deadline);''')
(p/'candidate.cpp').write_text(s)
