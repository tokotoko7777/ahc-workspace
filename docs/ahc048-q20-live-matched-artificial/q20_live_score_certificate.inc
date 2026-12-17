// A conservative enclosure of the official floating-point replay operations.
// May refuse when a denominator or half-integer cannot be certified.
namespace q20cert {
using namespace q20pool;
struct R {double l=0,h=0;};
using RGB=std::array<R,3>;
struct Proof {I64 lo=-1,hi=-1;int O=0,V=0;};
inline bool zero(R x){return x.l==0&&x.h==0;}
inline R pt(double x){return {x,x};}
inline R outer(double a,double b){
    need(std::isfinite(a)&&std::isfinite(b)&&a<=b,"score interval finite");
    using L=std::numeric_limits<double>;
    return {std::nextafter(a,-L::infinity()),std::nextafter(b,L::infinity())};
}
inline R plus(R a,R b){
    if(zero(a))return b;
    if(zero(b))return a;
    return outer(a.l+b.l,a.h+b.h);
}
inline R minus(R a,R b){
    if(zero(b))return a;
    if(a.l==a.h&&b.l==b.h&&a.l==b.l)return {};
    return outer(a.l-b.h,a.h-b.l);
}
inline R mul(R a,R b){
    if(zero(a)||zero(b))return {};
    if(a.l==1&&a.h==1)return b;
    if(b.l==1&&b.h==1)return a;
    const std::array<double,4> x={a.l*b.l,a.l*b.h,a.h*b.l,a.h*b.h};
    return outer(*std::min_element(x.begin(),x.end()),*std::max_element(x.begin(),x.end()));
}
inline R div(R a,R b){
    need(b.l>0,"score division not certified");
    if(zero(a))return {};
    if(b.l==1&&b.h==1)return a;
    const std::array<double,4> x={a.l/b.l,a.l/b.h,a.h/b.l,a.h/b.h};
    return outer(*std::min_element(x.begin(),x.end()),*std::max_element(x.begin(),x.end()));
}
inline R unite(R a,R b){return {std::min(a.l,b.l),std::max(a.h,b.h)};}
inline R floor_zero(R a){return {std::max(0.,a.l),std::max(0.,a.h)};}
inline R sq(R a){
    if(zero(a))return {};
    const double l=a.l<=0&&a.h>=0?0:std::min(a.l*a.l,a.h*a.h);
    return floor_zero(outer(l,std::max(a.l*a.l,a.h*a.h)));
}
inline R sqrt_r(R a){
    if(zero(a))return {};
    a=floor_zero(a);
    return floor_zero(outer(std::sqrt(a.l),std::sqrt(a.h)));
}
inline R pigment(I64 x){
    need(0<=x&&x<=100000,"official pigment domain");
    return x==0?pt(0):x==100000?pt(1):outer(double(x)/100000.,double(x)/100000.);
}
inline RGB color(V x){return {pigment(x.x),pigment(x.y),pigment(x.z)};}
inline RGB blend(R a,const RGB& x,R b,const RGB& y){
    const auto v=plus(a,b);
    if(v.h<=0)return {};
    need(v.l>0,"score tiny-volume mix undecided");
    RGB z;
    for(int k=0;k<3;++k)z[k]=div(plus(mul(a,x[k]),mul(b,y[k])),v);
    return z;
}
struct Well {int cap=0;R vol;RGB raw={};};
class Board {
    static constexpr int NN=N*N;
    std::array<Well,NN> pool={};
    std::array<int,NN> tag={};
    std::array<std::array<int,4>,NN> to={},edge0={};
    std::bitset<Edges> open;
    TimeGate& watch;

    std::vector<int> group(int cell){
        std::vector<int> fifo={cell};
        std::bitset<NN> seen;seen.set(cell);
        for(std::size_t i=0;i<fifo.size();++i){
            if(i&&!(i&63))watch.poll();
            const int u=fifo[i];
            for(int j=0;j<4;++j){
                const int v=to[u][j];
                if(v>=0&&open.test(edge0[u][j])&&!seen.test(v)){
                    seen.set(v);fifo.push_back(v);
                }
            }
        }
        return fifo;
    }
    static int pos(int i,int j){
        need(0<=i&&i<N&&0<=j&&j<N,"score cell bounds");
        return i*N+j;
    }
    static int input(std::istream& in){int x=0;need(bool(in>>x),"score malformed board");return x;}

  public:
    Board(std::istream& in,TimeGate& w):watch(w){
        for(int i=0;i<N;++i)for(int j=0;j<N-1;++j){
            const int v=input(in);need(v==0||v==1,"score wall bit");
            if(!v)open.set(edge_index(make_edge(pos(i,j),pos(i,j+1))));
        }
        for(int i=0;i<N-1;++i)for(int j=0;j<N;++j){
            const int v=input(in);need(v==0||v==1,"score wall bit");
            if(!v)open.set(edge_index(make_edge(pos(i,j),pos(i+1,j))));
        }
        tag.fill(-1);
        for(int u=0;u<NN;++u){
            const int i=u/N,j=u%N;
            to[u]={i?u-N:-1,i+1<N?u+N:-1,j?u-1:-1,j+1<N?u+1:-1};
            for(int k=0;k<4;++k)if(to[u][k]>=0)edge0[u][k]=edge_index(make_edge(u,to[u][k]));
        }
        for(int u=0;u<NN;++u)if(tag[u]<0){
            const auto z=group(u);
            pool[u].cap=int(z.size());
            for(int x:z)tag[x]=u;
        }
    }
    void toggle(int u,int v){
        const int w=edge_index(make_edge(u,v));
        const int a=tag[u],b=tag[v];
        if(!open.test(w)){
            open.set(w);
            if(a==b)return;
            auto& x=pool[a];auto& y=pool[b];
            x.raw=blend(x.vol,x.raw,y.vol,y.raw);
            x.vol=plus(x.vol,y.vol);x.cap+=y.cap;
            y={};
            for(int& i:tag)if(i==b)i=a;
            return;
        }
        need(a==b,"open edge must share component");
        open.reset(w);
        const auto z=group(u);
        auto& x=pool[a];
        if(int(z.size())==x.cap)return;
        int fresh=0;
        while(fresh<NN&&pool[fresh].cap)++fresh;
        need(fresh<NN&&!z.empty()&&int(z.size())<x.cap,"score split allocation");
        auto& y=pool[fresh];
        y=x;y.cap=int(z.size());x.cap-=y.cap;
        for(int j:z)tag[j]=fresh;
        const auto vtotal=pt(x.cap+y.cap);
        x.vol=div(mul(x.vol,pt(x.cap)),vtotal);
        y.vol=div(mul(y.vol,pt(y.cap)),vtotal);
    }

    Proof score(std::istream& in,const std::vector<V>& own,const std::vector<V>& target,int T,int D){
        Proof proof;R total;
        std::vector<RGB> tubes,goals;
        for(V v:own)tubes.push_back(color(v));
        for(V v:target)goals.push_back(color(v));
        int op,served=0;
        while(in>>op){
            if(!(proof.O&15))watch.poll();
            const int i=input(in),j=input(in);
            const int u=pos(i,j);
            auto& w=pool[tag[u]];
            need(++proof.O<=T,"score O legality");
            if(op==1){
                const int k=input(in);need(0<=k&&k<int(tubes.size()),"score tube index");
                ++proof.V;
                const auto cap=pt(w.cap),room=minus(cap,w.vol);
                const auto gain=room.h<=1?room:room.l>1?pt(1):R{room.l,1};
                w.raw=blend(w.vol,w.raw,gain,tubes[k]);
                w.vol=room.h<=1?cap:room.l>1?plus(w.vol,pt(1)):unite(cap,plus(w.vol,pt(1)));
            }else if(op==2||op==3){
                if(op==2){
                    need(served<int(goals.size())&&w.vol.l>=1.-1e-6,"score serve volume or count");
                    R e;
                    for(int k=0;k<3;++k)e=plus(e,sq(minus(w.raw[k],goals[served][k])));
                    total=plus(total,sqrt_r(e));
                    ++served;
                }
                w.vol=floor_zero(minus(w.vol,pt(1)));
                // The referee keeps density/colour unchanged when drawing/discarding.
            }else if(op==4){
                const int x=input(in),y=input(in);
                toggle(u,pos(x,y));
            }else need(false,"score opcode");
        }
        need(in.eof()&&served==int(target.size())&&proof.V>=served,"score completed exact H");
        const auto scaled=floor_zero(mul(total,pt(10000)));
        need(0<=scaled.l&&scaled.h<1e15,"score rounding interval range");
        const I64 mat=1+I64(D)*(proof.V-served);
        proof.lo=mat+std::llround(scaled.l);
        proof.hi=mat+std::llround(scaled.h);
        watch.poll();
        return proof;
    }
};

inline Proof certify(const std::string& raw,const std::vector<V>& p,const std::vector<V>& y,
                     int T,int D,TimeGate& gate){
    std::istringstream in(raw);
    Board b(in,gate);
    return b.score(in,p,y,T,D);
}
} // namespace q20cert
