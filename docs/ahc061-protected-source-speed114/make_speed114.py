from pathlib import Path
from hashlib import sha256
target=Path('prior/ahc061-conditional-epsilon-root-risk-20261216/publication/candidate.cpp')
b=target.read_bytes()
assert sha256(b).hexdigest()=='075e7a6775e659a0dc421e049b4ffb7a3e03ba2b0dd8c737c4c1032b8cdd8413'
s=b.decode()
n=Path('rank0.cpp').read_text()
assert sha256(n.encode()).hexdigest()=='658c557ec334d533e8040f5b3d75c8e0533889fa504bb443c342d663489666d5'
s='''#ifndef SPEED114
#define SPEED114 3
#endif
#define RANK0_MODE ((SPEED114&2)?4:0)
#define CACHE_TOP 1
#define CACHE_BOUNDARY 1
'''+s
def splice(x,y):
    global s
    assert s.count(x)==1,(x,s.count(x))
    s=s.replace(x,y)
def amount(src,a,b):
    k=src.index(a)
    return src[k:src.index(b,k)]
a='    static int pop(Mask m)'
b='    std::array<Mask,13> value_groups{};'
piece=amount(n,'    static int pop64(uint64_t m)',b)
old=amount(s,a,b)
splice(old,'#if (SPEED114&2)\n'+piece+'#else\n'+old+'#endif\n')
a='    std::array<Mask,100> same_value{};'
splice(a,'''    std::array<Mask,100> same_value{};
#if (SPEED114&1)
    std::array<Mask,100> strictly_higher{};
#endif''')
a='        for(int i=0;i<100;){\n            int j=i;Mask equal=0;'
splice(a,'''#if (SPEED114&1)
        Mask prefix=0;
#endif
'''+a+'''
#if (SPEED114&1)
            const int first114=i;
#endif''')
a='            for(;i<j;++i)same_value[ids[i]]=equal;'
splice(a,a+'''
#if (SPEED114&1)
            for(int p=first114;p<i;++p)strictly_higher[ids[p]]=prefix;
            prefix|=equal;
#endif''')
# Preserve frozen behavior outside the compile-time fast arm. C5/C6 cache
# shares only within one sample epoch + depth + opponent and exact geometry.
a='        Mask occupied=0,unclaimed=all,one=0,full=0;'
splice(a,a+'''
#if (SPEED114&1)
        mutable unsigned whole=0;
        bool memo=true;
#endif''')
a='        b.piece=cur.piece;'
splice(a,a+'''
#if (SPEED114&1)
        b.memo=M>2;
#endif''')
a='    static Mask connected(const Compact& b,int p){'
b='    static Mask legal(const Compact& b,int p){'
splice(amount(s,a,b),'#if (SPEED114&1)\n'+amount(n,a,b)+'#else\n'+amount(s,a,b)+'#endif\n')
a='                if(o<8)b.mine[o]^=q,b.score[o]-=V[a];'
splice(a,'''                if(o<8){
                    b.mine[o]^=q;b.score[o]-=V[a];
#if (SPEED114&1)
                    b.whole&=~(1u<<o);
#endif
                }''')
a='    Greedy opponent(const Compact& b,int p,int model,double r1,double r2,double noise=-1)const{'
b='    struct Frame{'
old=amount(s,a,b)
new=amount(n,'    Greedy opponent_for(',b).replace('    long long short_work=0,deep_work=0,deep_paths=0;\n','')
mark='        Mask q=r1<(noise<0?w[4]:noise)?choices:winners;'
z=amount(n,'        if constexpr(RANK0_MODE>=2){','    struct RivalGeometry {')
old=old[:old.index(mark)]+z
splice(amount(s,a,b),'#if (SPEED114&1)\n'+new+'#else\n'+old+'#endif\n')
a='        int high=*std::max_element(b.score.begin()+1,b.score.begin()+M);'
a1='    int own(const Compact& b,const std::array<Greedy,8>& foe,int turn,int style)const{'
b1='    // A frame depends only on the public board, not a simulated opponent type.'
old=amount(s,a1,b1)
new=old.replace(a,a+'''
#if (SPEED114&2)
        Mask shared=0;
        for(int p=1;p<M;++p)shared|=mask&foe[p].legal_mask;
#endif''')
mark='            for(int p=1;p<M;++p)if(foe[p].legal_mask&z){'
new=new.replace(mark,'''#if (SPEED114&2)
            if(shared&z)
#endif
'''+mark)
splice(old,new)
a='        for(int sample=0;sample<end_work;++sample){'
splice(a,'''#if (SPEED114&1)
        std::array<std::array<RivalFrame,8>,12> frames;
#endif
'''+a)
a='                            foe[p]=opponent(b,p,c.type[p],c.frame[d].r1[p],c.frame[d].r2[p],c.noise[p]);'
splice(a,'''#if (SPEED114&1)
                            if(M>2)
                                foe[p]=share_rival(b,p,c.type[p],c.frame[d].r1[p],c.frame[d].r2[p],c.noise[p],frames[d][p],sample+1);
                            else
#endif
'''+a)
splice('#pragma GCC optimize("O3")','#pragma GCC optimize("O3")\n#include <bit>\n#include <ctime>')
Path('speed114.cpp').write_text(s)
# Shared native-only instrumentation stays out of the one-file proposal.
splice('int main(int argc,char** argv) {','int main(int argc,char** argv) {\n    const auto cpu_start114=std::clock();')
a='    const bool trace=std::getenv("AHC061_TRACE")!=nullptr;'
splice(a,a+r'''
    if(trace)std::cerr<<"Config88 "<<p.mode<<' '<<p.paths<<' '<<p.depth_cap<<' '<<p.shortlist<<' '<<p.budget_ms<<' '<<p.algorithm_seed<<' '<<EXTRA_FINAL<<'\n';
    if(trace)std::cerr<<"Mode114 "<<SPEED114<<'\n';
''')
a='        int a=p.choose(t,p.mode?deadline:end);'
splice(a,a+r'''
        if(trace&&t==0)std::cerr<<"First114 "<<p.visited<<' '<<p.shortfall<<'\n';
''')
a='    const auto s=p.land(p.s);'
splice(a,r'''    if(trace)std::cerr<<"Self114 "<<double(std::clock()-cpu_start114)/CLOCKS_PER_SEC<<'\n';
'''+a)
Path('timed-speed114.cpp').write_text(s)
