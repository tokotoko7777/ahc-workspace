#include <bits/stdc++.h>
using namespace std;
struct Set {
    uint64_t low=0,high=0;
    auto operator<=>(const Set&)const=default;
    explicit operator bool()const{return low||high;}
    int size()const{return popcount(low)+popcount(high);}
    Set cut(Set x)const{return {low&~x.low,high&~x.high};}
    Set operator|(Set x)const{return {low|x.low,high|x.high};}
    bool contains(Set x)const{return x.cut(*this)==Set{};}
    void add(int i){if(i<64)low|=UINT64_C(1)<<i;else high|=UINT64_C(1)<<(i-64);}
    template<class F> void each(F f)const{
        for(auto m=low;m;m&=m-1)f(countr_zero(m));
        for(auto m=high;m;m&=m-1)f(64+countr_zero(m));
    }
    vector<int> items()const {
        vector<int> x;
        each([&](int i){x.push_back(i);});
        return x;
    }
    static Set one(int i){Set a;a.add(i);return a;}
    static Set from(span<const int> x){Set a;for(int i:x)a.add(i);return a;}
};

struct Edge {
    Set l,r;
    bool operator==(const Edge&)const=default;
};
struct EdgeHash {
    static uint64_t mix(uint64_t v) {
        v=(v^(v>>30))*UINT64_C(0xbf58476d1ce4e5b9);
        v=(v^(v>>27))*UINT64_C(0x94d049bb133111eb);
        return v^(v>>31);
    }
    size_t operator()(const Edge& z)const{
        return mix(z.l.low^rotl(z.l.high,21))^rotl(mix(z.r.low^rotl(z.r.high,21)),31);
    }
};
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

int main(){
 mt19937_64 r(7543193);
 uint64_t total=0,hits=0,skip=0;
 for(int i=0;i<700;++i){
    LowProofIndex p;
    unordered_map<Edge,int,EdgeHash> exact;
    vector<Edge> stored;
    const int planned=i%13;
    p.init(planned);
    for(int a=0;a<850;++a){
       auto generate=[&]{
            Set x,y,all;
            int n=1+r()%9,m=1+r()%11;
            for(int i=0;i<n;++i){int k;do{k=r()%100;}while(all.contains(Set::one(k)));all.add(k);x.add(k);}
            for(int i=0;i<m;++i){int k;do{k=r()%100;}while(all.contains(Set::one(k)));all.add(k);y.add(k);}
            return x<y?Edge{x,y}:Edge{y,x};
       };
       const Edge k=generate();
       const int v=int(r()%3)-1;
       const auto[it,newElement]=exact.try_emplace(k,v);
       if(newElement){stored.push_back(k);p.mark(k,v);}
       for(int z=0;z<5;++z){
          const Edge q=z==0?stored[r()%stored.size()]:generate();
          const auto it=exact.find(q);const int w=it==exact.end()?2:it->second;
          if constexpr(J25_PROOFINDEX==4) assert(p.direct(q)==w);
          else {
             const bool reply=p.maybe(q,q.l.size(),q.r.size());
             assert(reply||w==2); skip+=!reply;
          }
          hits+=w!=2;++total;
       }
    }
 }
 cout<<J25_PROOFINDEX<<' '<<total<<" exact membership checks, "<<hits<<" hits, "<<skip<<" safe skips\n";
}
