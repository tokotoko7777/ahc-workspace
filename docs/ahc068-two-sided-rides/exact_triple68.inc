// Direction 0 is horizontal; the transition key is undirected because every
// legal operation is an involution.
struct ExactTriple68 : Triple68 {
    array<vector<uint16_t>,V> by_cell;
    vector<vector<uint16_t>> by_transition;
    long long pivot_trials=0,pivot_reject=0,outside=0;
    static constexpr int stride=N*N*N;
    static int edge(int a,int b){
        if(a/N==b/N)return (a/N)*N*N+(a%N)*N+b%N;
        if(a%N==b%N)return stride+(a%N)*N*N+(a/N)*N+b/N;
        return -1;
    }
    static int point(const Op& o,int x) {
        const int r=x/N,c=x%N;
        if(r<o.r||r>=o.r+o.h||c<o.c||c>=o.c+o.w)return x;
        if(o.d=='V'){const int k=o.h/2;return r<o.r+k?x+k*N:x-k*N;}
        const int k=o.w/2;return c<o.c+k?x+k:x-k;
    }
    explicit ExactTriple68(const Plans& sr):Triple68(sr,Clock::time_point::max()),by_transition(2*stride){
        assert(sr.rect.size()<65536);
        for(int i=0;i<int(sr.rect.size());++i){
            Fusion::pairs(sr.rect[i].op,[&](int a,int b){
                by_cell[a].push_back(i);by_cell[b].push_back(i);
                by_transition[edge(a,b)].push_back(i);by_transition[edge(b,a)].push_back(i);
            });
        }
    }
    bool exact(const Small& p,Op& x,Op& y){
        Small inv{};
        int pivot=-1;
        size_t choice=~size_t(0);
        Hash root=0;
        unsigned mask[2]{};
        for(int i=0;i<V;++i){
            const int q=p[i];
            inv[q]=i;
            if(q==i)continue;
            root^=term(i,i)^term(i,q);
            if(int d=abs(i%N-q%N))mask[0]|=1u<<d;
            if(int d=abs(i/N-q/N))mask[1]|=1u<<d;
            const int t=edge(i,q);
            const size_t size=by_cell[i].size()+(t<0?0:by_transition[t].size());
            if(size<choice){choice=size;pivot=i;}
        }
        if(pivot<0)return false;
        unsigned shifts[2]{};
        if(mask[0]&&mask[1]){
            if(__builtin_popcount(mask[0])!=1||__builtin_popcount(mask[1])!=1)return false;
            shifts[0]=mask[0];shifts[1]=mask[1];
        }else{
            const int axis=mask[1]!=0;
            for(int a=1;a<=N/2;++a)for(int b=1;b<=N/2;++b){
                unsigned pss=(1u<<a)|(1u<<b)|(1u<<(a+b))|(1u<<abs(a-b));
                if(!(mask[axis]&~pss)){shifts[axis]|=1u<<a;break;}
            }
        }
        if(!shifts[0]&&!shifts[1])return false;
        ++eligible;
        auto find=[&](const vector<uint16_t>& choices,bool second_first){
            for(const int i:choices){
                const auto& t=plans.rect[i].op;
                const int d=t.d=='V',delta=(d?t.h:t.w)/2;
                if(!(shifts[d]&(1u<<delta)))continue;
                ++pivot_trials;
                auto residual=[&](int u){
                    return second_first?p[point(t,u)]:point(t,p[u]);
                };
                if(residual(residual(pivot))!=pivot){
                   ++pivot_reject;continue;
                }
                Hash query=root;
                Fusion::pairs(t,[&](int u,int v){
                    if(second_first)query^=term(u,p[u])^term(v,p[v])^term(u,p[v])^term(v,p[u]);
                    else{
                        const int a=inv[u],b=inv[v];
                        query^=term(a,u)^term(b,v)^term(a,v)^term(b,u);
                    }
                });
                auto [a,b]=catalogue.equal_range(query);
                for(;a!=b;++a){
                    Op partner=plans.rect[a->second].op;
                    x=second_first?partner:t;y=second_first?t:partner;
                    Small witness;iota(witness.begin(),witness.end(),0);
                    apply(witness,x);apply(witness,y);++checks;
                    if(witness==p)return true;
                }
            }
            return false;
        };
        if(find(by_cell[pivot],true))return true; // second Y moves pivot
        const int t=edge(pivot,p[pivot]); // if Y fixes pivot, first X takes pivot here
        return t>=0&&find(by_transition[t],false);
    }
    void compact_indexed(vector<Op>& ops,Clock::time_point deadline){
        for(int i=0;i+2<int(ops.size());++i){
            if((i&7)==0&&Clock::now()>=deadline)return;
            ++tested;
            Small p;iota(p.begin(),p.end(),0);
            int r0=N,c0=N,r1=0,c1=0;
            for(int j=i;j<i+3;++j){
                const auto& o=ops[j];apply(p,o);
                r0=min(r0,o.r);c0=min(c0,o.c);r1=max(r1,o.r+o.h);c1=max(c1,o.c+o.w);
            }
            Op x{},y{};
            if(!exact(p,x,y))continue;
            auto wide=[&](const Op& z){return z.r<r0||z.c<c0||z.r+z.h>r1||z.c+z.w>c1;};
            outside+=wide(x)||wide(y);
            ops[i]=x;ops[i+1]=y;ops.erase(ops.begin()+i+2);++replacements;
            i=max(-1,i-3);
        }
    }
};
