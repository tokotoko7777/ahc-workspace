
// Counterfactual reverse suffix extension. All bindings, rows, and board
// requirements are local; a trial never changes the caller's suffix.
struct AliasProjection { int rows=0,peak=0;bool fail=false; };
static AliasProjection project056(const Problem& p,const Program& x,const vector<int>& load,
                  const FlatCompile& map,const vector<int>& any,const vector<int>& open,
                  const vector<int>& groupLink,const vector<int>& exactLink,int i,int reuse,int forceQ,
                  int depth,int cap) {
    assert(1<=depth&&depth<=12);
    constexpr int K=13;
    const int Q=x.Q, end=max(0,i-depth);
    array<int,K> moved{},colors{},openBound{},newBound{};
    array<Rule,K> fresh{};
    int nm=0,nb=0,nf=0;
    AliasProjection out{0,*max_element(load.begin(),load.end()),false};
    auto get=[&](int v){for(int z=nm;z--;)if(moved[z]==v)return colors[z];return x.initial[v];};
    auto get_rule=[&](int id)->const Rule&{return id>=0?x.rules[id]:fresh[-2-id];};
    auto get_A=[&](int id){
        const int a=get_rule(id).a;
        if(a>=0)return a;
        for(int z=nb;z--;)if(openBound[z]==id)return newBound[z];
        return -1;
    };
    auto used=[&](int q){int cur=load[q];for(int z=0;z<nf;++z)cur+=(fresh[z].q==q);return cur;};
    auto contains=[&](int a,int s,int d) {
        const int f=s*4+d;
        if(a<0&&any[f]>=0)return true;
        if(a>=0){
            const int z=map.find((uint64_t(a)*Q+s)*4+d);
            if(map.stamp[z]==map.epoch)return true;
            if(open[f]>=0){const int v=get_A(open[f]);if(v<0||v==a)return true;}
        }
        for(int z=0;z<nf;++z)if(fresh[z].s==s&&fresh[z].d==d){
            const int v=get_A(-2-z);
            if(a<0||v<0||a==v)return true;
        }
        return false;
    };
    auto create=[&](int q,int a,int s,int d){
        const int c=used(q);
        if(c>=cap){out.fail=true;return -1;}
        assert(nf<K);
        fresh[nf]={c,q,a,s,d};
        ++nf;out.rows=nf;out.peak=max(out.peak,c+1);
        return -1-nf;
    };
    int chosen=forceQ<0?reuse:create(forceQ,get(p.positions[i]),get_rule(reuse).s,p.dirs[i]);
    if(out.fail)return out;
    auto extend=[&](int v,int a,int id){
        if(a>=0&&get_A(id)<0){assert(nb<K);openBound[nb]=id;newBound[nb++]=a;}
        assert(nm<K);moved[nm]=v;colors[nm++]=get_rule(id).c;
        return get_rule(id).q;
    };
    int ns=extend(p.positions[i],get(p.positions[i]),chosen);
    for(int t=i-1;t>=end;--t){
        const int v=p.positions[t],d=p.dirs[t],a=get(v),f=ns*4+d;
        const int pv=t?p.positions[t-1]:-1,pd=t?p.dirs[t-1]:0,pa=pv>=0?get(pv):-1;
        auto quality=[&](int c,int q) {
            return t&&contains(pv==v?c:pa,q,pd);
        };
        int id=-1,value=INT_MIN;
        auto visit=[&](int j){
            const int w=get_A(j);
            if(a>=0&&w>=0&&a!=w)return;
            const auto r=get_rule(j);
            const int rank=128*quality(r.c,r.q)-int(w<0);
            if(rank>value)id=j,value=rank;
        };
        if(a<0){
            for(int j=any[f],ct=0;j>=0&&ct++<8;j=groupLink[j])visit(j);
        } else {
            const int z=map.find((uint64_t(a)*Q+ns)*4+d);
            if(map.stamp[z]==map.epoch)
                for(int j=map.symbol[z],ct=0;j>=0&&ct++<6;j=exactLink[j])visit(j);
            if(open[f]>=0)visit(open[f]);
        }
        for(int z=0;z<nf;++z)if(fresh[z].s==ns&&fresh[z].d==d)visit(-2-z);
        if(id==-1){
            int q=-1,s=INT_MIN;
            for(int q0=0;q0<Q;++q0){
                const int c=used(q0);
                if(c>=cap)continue;
                const int e=8*quality(c,q0)-3*c+(q0==ns);
                if(e>s)s=e,q=q0;
            }
            if(q<0){out.fail=true;return out;}
            id=create(q,a,ns,d);
        }
        ns=extend(v,a,id);
    }
    return out;
}
