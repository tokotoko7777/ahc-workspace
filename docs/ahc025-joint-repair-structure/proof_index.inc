struct LowProofIndex {
    // Only a missing bit skips StdBook; neither guard returns a sign.
    std::array<std::array<uint64_t,2>,101> sizes{};
    std::array<uint64_t,128> seen{};
    bool active=false;
    struct Slot {Edge key{}; size_t hash=0; int value=2;};
    std::vector<Slot> table;
    size_t size=0;
    static unsigned bit(Edge k){
        const auto &a=k.l,&b=k.r;
        uint64_t z=(a.low^std::rotl(a.high,17))+(std::rotl(b.low,29)^std::rotl(b.high,43));
        z^=z>>31; z*=UINT64_C(0x9e3779b97f4a7c15); return z>>51;
    }
    void init(size_t n){
        active=true;
        if constexpr(J25_PROOFINDEX==4)table.resize(std::bit_ceil(std::max<size_t>(32,4*n)));
    }
    void mark(Edge k,int v){
        if(!active)return;
        if constexpr(J25_PROOFINDEX==4){
            if(size*2>=table.size()){
                auto old=std::move(table);
                table.assign(old.size()*2,{});
                size=0;
                for(auto& s:old)if(s.value!=2)insert(s.key,s.hash,s.value);
            }
            insert(k,EdgeHash{}(k),v);
        }else{
            if constexpr(J25_PROOFINDEX&1){unsigned n=bit(k);seen[n>>6]|=UINT64_C(1)<<(n&63);}
            if constexpr(J25_PROOFINDEX&2){unsigned a=k.l.size(),b=k.r.size();sizes[a][b>>6]|=UINT64_C(1)<<(b&63);}
        }
    }
    void insert(Edge k,size_t hash,int v){
        const size_t m=table.size()-1;
        size_t j=hash&m;
        while(table[j].value!=2){
            if(table[j].hash==hash&&table[j].key==k){assert(table[j].value==v);return;}
            j=(j+1)&m;
        }
        table[j]={k,hash,v};++size;
    }
    bool maybe(Edge k,int a,int b)const{
        if(!active)return true;
        if constexpr(J25_PROOFINDEX&2)if(!(sizes[a][b>>6]>>(b&63)&1u))return false;
        if constexpr(J25_PROOFINDEX&1){unsigned n=bit(k);if(!(seen[n>>6]>>(n&63)&1u))return false;}
        return true;
    }
    int direct(Edge k)const{
        assert(active&&!table.empty());
        const size_t h=EdgeHash{}(k),m=table.size()-1;
        for(size_t j=h&m;table[j].value!=2;j=(j+1)&m)
            if(table[j].hash==h&&table[j].key==k)return table[j].value;
        return 2;
    }
};
