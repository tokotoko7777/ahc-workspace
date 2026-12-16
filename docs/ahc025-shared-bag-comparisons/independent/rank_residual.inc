// Passive AHC025 rank residual diagnostic. No RNG or solver state updates.
struct ResidualShadow {
    struct Bits { uint64_t a[2]{}; };
    struct E {Bits p,n; bool strict;};
    array<int,100> perm{}, ordered{};
    array<vector<int>,2> ranks;
    vector<int> r;
    vector<E> hist;
    long long calls=0, hits=0, both=0, mismatches=0, ns=0, attempts=0, refns=0;
    explicit ResidualShadow(const vector<int>& rank):r(rank) {
        iota(ordered.begin(),ordered.begin()+r.size(),0);
        stable_sort(ordered.begin(),ordered.begin()+r.size(),[&](int x,int y){return r[x]>r[y];});
        for(int i=0;i<int(r.size());++i){perm[ordered[i]]=i;ranks[i/64].push_back(r[ordered[i]]);}
        hist.reserve(64);
    }
    Bits bits(Set z) const {
        Bits b;z.each([&](int j){int i=perm[j];b.a[i/64]|=uint64_t(1)<<(i%64);});return b;
    }
    bool proves(Bits a,Bits b,const E& u) const {
        int prev=0, pos=0, neg=0, available=0;
        bool nonzero=false;
        for(int w=0;w<2;++w){
            uint64_t P=a.a[w], Q=u.n.a[w], M=b.a[w], N=u.p.a[w];
            uint64_t pp=(P&Q)&~(M|N), nn=(M&N)&~(P|Q);
            uint64_t p=((P^Q)&~(M|N))|((P&Q)&(M^N));
            uint64_t n=((M^N)&~(P|Q))|((M&N)&(P^Q));
            for(auto z=p|n|pp|nn;z;z&=z-1){
                int bit=countr_zero(z), rr=ranks[w][bit];auto k=uint64_t(1)<<bit;
                if(nonzero&&rr!=prev){if(neg>available)return false;available+=pos-neg;pos=neg=0;}
                nonzero=true;prev=rr;
                pos+=int(bool(p&k))+2*int(bool(pp&k));neg+=int(bool(n&k))+2*int(bool(nn&k));
            }
        }
        return neg<=available&&(nonzero||u.strict);
    }
    bool ref(Bits a,Bits b,const E& u) const {
        int surplus=0; bool nonzero=false;
        for(int i=0;i<int(r.size());){
            int p=0,n=0,j=i;
            for(;j<int(r.size())&&r[ordered[i]]==r[ordered[j]];++j){
                int w=j/64,k=j%64;
                int d=int(a.a[w]>>k&1)+int(u.n.a[w]>>k&1)-int(b.a[w]>>k&1)-int(u.p.a[w]>>k&1);
                p+=max(0,d);n+=max(0,-d);nonzero|=d!=0;
            }
            if(n>surplus)return false;surplus+=p-n;i=j;
        }
        return nonzero||u.strict;
    }
    void observe(Set a,Set b,int actual) {
        if(!a||!b)return; // Scale answers empty-side comparisons locally.
        ++calls;auto start=cert::Clock::now();
        auto p=bits(a),n=bits(b);
        bool plus=false,minus=false;
        for(auto it=hist.rbegin();it!=hist.rend()&&!(plus&&minus);++it){
            if(!plus){++attempts;plus=proves(p,n,*it);}
            if(!minus){++attempts;minus=proves(n,p,*it);}
        }
        ns+=chrono::duration_cast<chrono::nanoseconds>(cert::Clock::now()-start).count();
#ifdef RESIDUAL_REFERENCE
        start=cert::Clock::now();bool P=false,N=false;
        for(auto it=hist.rbegin();it!=hist.rend()&&!(P&&N);++it){
            if(!P)P=ref(p,n,*it);
            if(!N)N=ref(n,p,*it);
        }
        refns+=chrono::duration_cast<chrono::nanoseconds>(cert::Clock::now()-start).count();
        assert(P==plus&&N==minus);
#endif
        hits+=plus||minus;both+=plus&&minus;mismatches+=(plus&&actual!=1)||(minus&&actual!=-1);
        assert(!mismatches);
        auto push=[&](E e){if(hist.size()==64)hist.erase(hist.begin());hist.push_back(e);};
        if(actual>=0)push({p,n,actual>0});if(actual<=0)push({n,p,actual<0});
    }
    ~ResidualShadow(){
        cerr<<"RESIDUAL "<<calls<<' '<<hits<<' '<<both<<' '<<mismatches<<' '<<ns<<' '<<attempts<<' '<<refns<<'\n';
    }
};
