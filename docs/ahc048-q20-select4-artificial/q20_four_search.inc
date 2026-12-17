// Insert inside q20pool after read_recipe/good_name. Artificial-only.
using U128=__uint128_t;
using Quad=std::array<int,4>;
struct FourCounts {
    U64 quads=0,abands=0,a_reject=0,as=0,b_reject=0,lines=0,points=0;
};
V cross4(V a,V b){
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
I128 len4(V a){return I128(a.x)*a.x+I128(a.y)*a.y+I128(a.z)*a.z;}
Interval proj4(V w,V v,V u,int lo,int hi,I64 cut,Counts& c,Budget& b){
    const I64 uu=dot(u,u),vv=dot(v,v),wv=dot(w,v),ww=dot(w,w);
    const I64 vu=dot(v,u),wu=dot(w,u);
    if(!uu)return interval(vv,wv,ww,lo,hi,cut,c,b);
    return interval(I128(vv)*uu-I128(vu)*vu,I128(wv)*uu-I128(vu)*wu,
                    I128(ww)*uu-I128(wu)*wu,lo,hi,I128(cut)*uu,c,b);
}

std::vector<Quad> full4(int K){
    std::vector<Quad> qv;
    for(int a=0;a<K;++a)for(int b=a+1;b<K;++b)
        for(int c=b+1;c<K;++c)for(int d=c+1;d<K;++d)qv.push_back({a,b,c,d});
    return qv;
}
std::vector<Quad> local4(const std::vector<V>& p,V y,const Recipe& seed){
    const int K=int(p.size());
    if(K<4)return {};
    std::vector<int> ids(K);
    std::iota(ids.begin(),ids.end(),0);
    std::sort(ids.begin(),ids.end(),[&](int i,int j){
        return std::pair{dot(p[i]-y,p[i]-y),i}<std::pair{dot(p[j]-y,p[j]-y),j};
    });
    std::array<int,3> anchor={-1,-1,-1};
    int n=seed.n;
    need(1<=n&&n<=3,"old recipe arity");
    std::copy_n(seed.k.begin(),n,anchor.begin());
    for(int i:ids){
        if(n==3)break;
        if(std::find(anchor.begin(),anchor.end(),i)==anchor.end())anchor[n++]=i;
    }
    std::vector<Quad> out;
    for(int i=0;i<K;++i)if(std::find(anchor.begin(),anchor.end(),i)==anchor.end()){
        Quad z={anchor[0],anchor[1],anchor[2],i};
        std::sort(z.begin(),z.end());out.push_back(z);
    }
    const int m=std::min(K,6);
    for(int a=0;a<m;++a)for(int b=a+1;b<m;++b)
        for(int c=b+1;c<m;++c)for(int d=c+1;d<m;++d){
            Quad z={ids[a],ids[b],ids[c],ids[d]};
            std::sort(z.begin(),z.end());out.push_back(z);
        }
    std::sort(out.begin(),out.end());
    out.erase(std::unique(out.begin(),out.end()),out.end());
    need(out.size()<=32,"fixed local catalogue");
    return out;
}

Pick nearest4(const std::vector<V>& p,V y,Pick best,const std::vector<Quad>& supports,
              Budget& lim,Counts& work,FourCounts& c){
    // Equal-distance four never replaces the complete three-colour reference.
    // Inside the strict-improvement four class use the old index/weight tie key.
    if(!best.d)return best;
    for(const auto& ids:supports){
        ++c.quads;lim.work(Mix);
        const auto [i,j,k,l]=ids;
        const V base=(p[l]-y)*Q,A=p[i]-p[l],B=p[j]-p[l],C=p[k]-p[l];
        const V normal=cross4(B,C);
        const I128 norm=len4(normal);
        Interval ar;
        if(norm){
            const I128 u=dot(normal,A),w=dot(normal,base);
            ar=interval(u*u,u*w,w*w,1,Q-3,I128(best.d)*norm,work,lim);
        }else{
            const V span=dot(B,B)?B:C;
            ar=proj4(base,A,span,1,Q-3,best.d,work,lim);
        }
        ++c.abands;
        if(ar.lo>ar.hi){++c.a_reject;continue;}
        const auto cc=dot(C,C);
        for(int a=ar.lo;a<=ar.hi;++a){
            const V wa=base+A*a;
            ++c.as;
            const auto br=proj4(wa,B,C,1,Q-a-2,best.d,work,lim);
            if(br.lo>br.hi){++c.b_reject;continue;}
            for(int b=br.lo;b<=br.hi;++b){
                ++c.lines;lim.work(Mix);
                const V wab=wa+B*b;
                const auto nearest=line(wab,C,cc,1,Q-a-b-1);
                const auto try_c=[&](int z){
                    ++c.points;lim.work(Mix);
                    const V t=wab+C*z;
                    const auto square=dot(t,t);
                    const Recipe cand={4,ids,{a,b,z,Q-a-b-z}};
                    if(square<best.d||(square==best.d&&best.rec.n==4&&before(cand,best.rec))){
                        best={square,cand};
                    }
                };
                if(nearest.n)try_c(nearest.a);
                if(nearest.n==2)try_c(nearest.b);
            }
        }
    }
    valid(best.rec,int(p.size()),Q);
    return best;
}
void write4pick(const Pick& z){
    std::cout<<' '<<z.d<<' '<<z.rec.n;
    for(int i=0;i<z.rec.n;++i)std::cout<<' '<<z.rec.k[i]<<' '<<z.rec.w[i];
}
void four_find(const std::string& name,int K,int H){
    int exact=-1;
    need(bool(std::cin>>exact)&&(exact==0||(exact==1&&K<=8)),"artificial exact catalogue");
    std::vector<V> colors(K);
    for(auto& v:colors)v=read_v();
    Budget work;Counts count3,count4;
    const Search old_index(colors,Q,work,count3);
    std::array<int,20> cap={};cap.fill(Q);
    for(int j=0;j<H;++j){
        const auto y=read_v();
        const auto base=old_index.one(y,cap,work,count3);
        const auto cat=exact?full4(K):local4(colors,y,base.rec);
        FourCounts f;
        const auto next=nearest4(colors,y,base,cat,work,count4,f);
        std::cout<<"P4 "<<name<<' '<<j;
        write4pick(base);write4pick(next);
        std::cout<<' '<<cat.size()<<' '<<f.quads<<' '<<f.as<<' '<<f.lines<<' '<<f.points<<'\n';
    }
}

U64 root_floor4(U128 n){
    U64 l=0,h=U64(1)<<50;
    need(U128(h)*h>n,"score integer root domain");
    while(h-l>1){
        const U64 m=l+(h-l)/2;
        if(U128(m)*m<=n)l=m;else h=m;
    }
    return l;
}
std::pair<I64,I64> score4(const std::vector<V>& p,const std::vector<V>& targets,
                         const std::vector<Recipe>& tape,const Finished& f,I64 D){
    constexpr I64 scale=100000000;
    constexpr I64 den=200*scale; // 1e4 * sqrt(d) / (20 * 1e5) = sqrt(d) / 200.
    I64 low=0,high=0;
    for(int i=0;i<f.H;++i){
        const auto& z=tape[i];
        V m=targets[i]*(-Q);
        for(int j=0;j<z.n;++j)m=m+p[z.k[j]]*z.w[j];
        const U128 n=U128(dot(m,m))*scale*scale;
        const U64 s=root_floor4(n);
        low+=I64(s);high+=I64(s+(U128(s)*s!=n));
    }
    const I64 mat=1+D*(f.V-f.H);
    return {mat+(low+den/2)/den,mat+(high+den/2)/den};
}

// Explicit tapes only: no real input, timing, or production policy in this TU.
void four_choose(const std::string& name,int K,int H,int T){
    const int cap=MaxLanes;
    int D=0,pad=0;
    need(bool(std::cin>>D>>pad)&&1<=D&&D<=1000000000&&0<=pad&&pad<=T+1,"artificial cost header");
    std::vector<V> colors(K),targets(H);
    for(auto& v:colors)v=read_v();
    for(auto& v:targets)v=read_v();
    std::vector<Recipe> a,b;a.reserve(H);b.reserve(H);
    for(int i=0;i<H;++i)a.push_back(read_recipe(K,3));
    for(int i=0;i<H;++i)b.push_back(read_recipe(K,4));
    Budget old_work,new_work;
    const auto old=render(a,K,T,cap,old_work);
    const auto old_cost=score4(colors,targets,a,old,D);
    try{
        const auto next=render(b,K,T,cap,new_work,pad);
        const auto new_cost=score4(colors,targets,b,next,D);
        if(new_cost.second<old_cost.first){report(name,"strict_four",next);return;}
        report(name,"old_non_strict",old);
    }catch(const Unavailable& e){report(name,"old_"+e.reason,old);}
    catch(const std::runtime_error&){report(name,"old_candidate_invalid",old);}
}
