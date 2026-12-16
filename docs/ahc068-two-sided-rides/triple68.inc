// A rectangle is an involution. Let P be the final source-label permutation
// of the old three operations. If X is a legal first replacement, Y=X∘P.
// Alter the labels of P at their inverse images to index Y, then verify all cells.
struct Triple68 {
    using Small=array<uint16_t,V>;
    using Hash=uint64_t;
    const Plans& plans;
    vector<Hash> table;
    unordered_multimap<Hash,int> catalogue;
    vector<int> code_to_rect;
    int tested=0,eligible=0,replacements=0,checks=0,probes=0,seen_rects=0;
    static Hash mix(Hash x) {
        x+=0x9e3779b97f4a7c15ULL;
        x=(x^(x>>30))*0xbf58476d1ce4e5b9ULL;
        x=(x^(x>>27))*0x94d049bb133111ebULL;
        return x^(x>>31);
    }
    static void apply(Small& p,const Op& o){
        Fusion::pairs(o,[&](int a,int b){swap(p[a],p[b]);});
    }
    Hash term(int cell,int label)const{return table[cell*V+label];}
    explicit Triple68(const Plans& sr,Clock::time_point deadline):plans(sr),
           table(V*V),code_to_rect(2*N*N*(N+1)*(N+1),-1){
        for(size_t i=0;i<table.size();++i)table[i]=mix(i+10978816356ULL);
        catalogue.reserve(sr.rect.size());
        for(int i=0;i<int(sr.rect.size());++i){
            if((i&255)==0&&Clock::now()>=deadline)break;
            const auto& op=sr.rect[i].op;
            Hash h=0;
            Fusion::pairs(op,[&](int a,int b){ h^=term(a,a)^term(b,b)^term(a,b)^term(b,a);});
            catalogue.emplace(h,i);code_to_rect[Fusion::code(op)]=i;++seen_rects;
        }
    }
    bool find(const Small& wanted,int r0,int c0,int r1,int c1,Op& a,Op& b){
        if(r1<=r0||c1<=c0||(r1-r0)*(c1-c0)>AHC068_TRIPLE_AREA)return false;
        ++eligible;
        Small inverse{};
        Hash start=0;
        for(int i=0;i<V;++i){
            inverse[wanted[i]]=i;
            if(wanted[i]!=i)start^=term(i,i)^term(i,wanted[i]);
        }
        for(int r=r0;r<r1;++r)for(int c=c0;c<c1;++c)
          for(int h=1;h+r<=r1;++h)for(int w=1;w+c<=c1;++w)for(char axis:{'H','V'}){
            if((axis=='H'?w:h)&1)continue;
            Op first{axis,r,c,h,w};
            const int k=code_to_rect[Fusion::code(first)];
            if(k<0)continue;
            ++probes;
            Hash moved=start;
            Fusion::pairs(first,[&](int x,int y){
                const int u=inverse[x],v=inverse[y];
                moved^=term(u,x)^term(v,y)^term(u,y)^term(v,x);
            });
            auto [lo,hi]=catalogue.equal_range(moved);
            for(;lo!=hi;++lo){
                ++checks;
                Small test;iota(test.begin(),test.end(),0);
                const Op second=plans.rect[lo->second].op;
                apply(test,first);apply(test,second);
                if(wanted==test){a=first;b=second;return true;}
            }
          }
        return false;
    }
    void compress(vector<Op>& ops,Clock::time_point stop){
        for(int i=0;i+2<int(ops.size());++i){
            if((i%8)==0&&Clock::now()>=stop)return;
            ++tested;
            int r0=N,c0=N,r1=0,c1=0;
            for(int j=i;j<i+3;++j){
                const auto& x=ops[j];r0=min(r0,x.r);c0=min(c0,x.c);r1=max(r1,x.r+x.h);c1=max(c1,x.c+x.w);
            }
            if((r1-r0)*(c1-c0)>AHC068_TRIPLE_AREA)continue;
            Small p;iota(p.begin(),p.end(),0);
            for(int j=i;j<i+3;++j)apply(p,ops[j]);
            Op a{},b{};
            if(!find(p,r0,c0,r1,c1,a,b))continue;
            ops[i]=a;ops[i+1]=b;ops.erase(ops.begin()+i+2);++replacements;
            i=max(-1,i-3);
        }
    }
};
