#ifndef AHC030_COMPONENT_JOIN
#define AHC030_COMPONENT_JOIN 2
#endif
#ifndef AHC030_SIGNATURE_NODES
#define AHC030_SIGNATURE_NODES 16000
#endif
#ifndef AHC030_SIGNATURE_MS
#define AHC030_SIGNATURE_MS 5
#endif
#ifndef AHC030_JOIN_PREFER
#define AHC030_JOIN_PREFER 1
#endif
#ifndef AHC030_JOIN_CACHE
#define AHC030_JOIN_CACHE 0
#endif
#ifndef AHC030_JOIN_GLOBAL_START
#define AHC030_JOIN_GLOBAL_START 1920
#endif
#ifndef AHC030_SIGNATURE_MIN_M
#define AHC030_SIGNATURE_MIN_M 4
#endif
namespace signatures30{
using terminal::Assignment;
using terminal::Component;
using terminal::Constraint;
struct Sig{
    vector<int> sites,ones;
    Mask maybe,always;
};
struct Row{array<uint16_t,20> group{};double mass=1.;};
struct Bucket{vector<Row> r;double mass=0.;Mask maybe,always;};
using Banks=unordered_map<string,Bucket>;
struct Exact{
    vector<int> vars;
    vector<vector<Sig>> atoms;
    vector<vector<double>> mass;
    Banks lhs,rhs;
    vector<pair<const Bucket*,const Bucket*>> couples;
    Mask possible,certain;
    double count=0.;
    long long nodes=0;
    bool complete=false;
};
struct Stats{int asked=0,complete=0,shortfall=0,global=0,removed=0,exact=0,fast_proof=0,weighted=0,hit=0,failhit=0;long long nodes=0,products=0;};
Stats met;
Exact meet(const Solver&s,const Component& comp,Clock::time_point stop,int bound=AHC030_SIGNATURE_NODES){
    Exact q;const int m=comp.var.size(),d=comp.cons.size();
    q.vars=comp.var;
    q.atoms.resize(m);q.mass.resize(m);
    if(m==1&&!d){
        const auto& z=s.shapes[q.vars[0]];
        Sig a;
        for(int c=0;c<s.L;++c){a.maybe[c]=z.cover[c]>0;a.always[c]=z.cover[c]==z.active_count;}
        for(int j=0;j<int(z.pos.size());++j)if(z.pos[j].active)a.sites.push_back(j);
        q.possible=a.maybe;q.certain=a.always;q.count=a.sites.size();
        q.atoms[0].push_back(move(a));q.mass[0]={q.count};
        auto& l=q.lhs[""];auto& r=q.rhs[""];
        Row o;o.group.fill(UINT16_MAX);r.r.push_back(o);r.mass=1.;
        o.group[0]=0;o.mass=q.count;l.r.push_back(o);l.mass=q.count;
        q.couples.emplace_back(&l,&r);q.complete=true;
        return q;
    }
    vector<vector<uint8_t>> lo(m,vector<uint8_t>(d,1)),hi(m,vector<uint8_t>(d));
    vector<int> target;
    for(const auto& c:comp.cons)target.push_back(c.remaining);
    for(int i=0;i<m;++i){
        if(Clock::now()>=stop)return q;
        const int f=q.vars[i];const auto& v=s.shapes[f];
        unordered_map<string,int> keys;
        for(int j=0;j<int(v.pos.size());++j)if(v.pos[j].active){
            const auto&p=v.pos[j];
            string x(d,'\0');
            for(int k=0;k<d;++k)if((comp.cons[k].variables>>f)&1)x[k]=p.mask[comp.cons[k].cell];
            auto iter=keys.find(x);
            if(iter==keys.end()){
                const int at=q.atoms[i].size();
                Sig v;
                for(int k=0;k<d;++k){lo[i][k]&=x[k];hi[i][k]|=x[k];if(x[k])v.ones.push_back(k);}
                v.sites.push_back(j);v.maybe=p.mask;v.always=p.mask;
                q.atoms[i].push_back(move(v));keys.emplace(move(x),at);
            }else{
                auto& a=q.atoms[i][iter->second];a.maybe|=p.mask;a.always&=p.mask;a.sites.push_back(j);
            }
        }
        assert(!q.atoms[i].empty());q.mass[i].resize(q.atoms[i].size());
    }
    vector<int> order(m);iota(order.begin(),order.end(),0);
    stable_sort(order.begin(),order.end(),[&](int i,int j){return q.atoms[i].size()>q.atoms[j].size();});
    vector<int> h[2];double cost[2]{};
    for(int i:order){int g=(cost[1]<cost[0]);h[g].push_back(i);cost[g]+=log(q.atoms[i].size()+.5);}
    auto range=[&](const vector<int>&g,const vector<int>&other){
        vector<vector<int>> a(g.size()+1,vector<int>(d)),b=a;
        for(int v:other)for(int i=0;i<d;++i)a.back()[i]+=lo[v][i],b.back()[i]+=hi[v][i];
        for(int k=int(g.size())-1;k>=0;--k)for(int i=0;i<d;++i)
            a[k][i]=a[k+1][i]+lo[g[k]][i],b[k][i]=b[k+1][i]+hi[g[k]][i];
        return pair{move(a),move(b)};
    };
    bool abort=false;
    auto generate=[&](int side,Banks& bank){
        auto [lb,ub]=range(h[side],h[1-side]);const int n=h[side].size();
        Row row;string volume(d,char(0));
        auto search=[&](auto&& self,int i,double w,Mask maybe,Mask sure)->void{
            if(++q.nodes>bound||((q.nodes&255)==0&&Clock::now()>=stop)){abort=true;return;}
            for(int j=0;j<d;++j)if(int(volume[j])+lb[i][j]>target[j]||int(volume[j])+ub[i][j]<target[j])return;
            if(i==n){
                row.mass=w;
                auto &z=bank[volume];
                if(z.r.empty())z.always=sure;
                else z.always&=sure;
                z.maybe|=maybe;z.mass+=w;z.r.push_back(row);return;
            }
            int f=h[side][i];
            for(int j=0;j<int(q.atoms[f].size());++j){
                const auto& a=q.atoms[f][j];
                for(int c:a.ones)++volume[c];
                row.group[f]=j;
                self(self,i+1,w*a.sites.size(),maybe|a.maybe,sure|a.always);
                for(int c:a.ones)--volume[c];
                if(abort)return;
            }
        };
        search(search,0,1.,{},{});
    };
    generate(0,q.lhs);
    if(abort)return q;
    generate(1,q.rhs);
    if(abort)return q;
    q.certain.set();q.count=0.;
    for(const auto& [x,a]:q.lhs){
        if(Clock::now()>=stop)return q;
        string y(d,'\0');
        for(int j=0;j<d;++j)y[j]=target[j]-int(x[j]);
        const auto b=q.rhs.find(y);
        if(b==q.rhs.end())continue;
        const Bucket& z=b->second;
        q.certain&=a.always|z.always;q.possible|=a.maybe|z.maybe;
        q.count+=a.mass*z.mass;
        q.couples.emplace_back(&a,&z);
        for(const auto& r:a.r)for(int j:h[0])q.mass[j][r.group[j]]+=r.mass*z.mass;
        for(const auto& r:z.r)for(int j:h[1])q.mass[j][r.group[j]]+=r.mass*a.mass;
    }
    assert(q.count>0.);
    // Record which half owns each group index without a sentinel collision.
    for(auto& [_,b]:q.lhs)for(auto& r:b.r)for(int j:h[1])r.group[j]=UINT16_MAX;
    for(auto& [_,b]:q.rhs)for(auto& r:b.r)for(int j:h[0])r.group[j]=UINT16_MAX;
    q.complete=true;
    return q;
}
string cache_key(const Solver& s,const Component& c){
    string q;
    auto add=[&](unsigned x,int n){for(int j=0;j<n;++j)q.push_back(char(x>>(8*j)));};
    add(c.var.size(),1);
    for(int f:c.var){add(f,1);add(s.shapes[f].active_count,2);}
    add(c.cons.size(),2);
    for(const auto& z:c.cons){add(z.cell,2);add(z.remaining,1);add(z.variables,3);}
    return q;
}
struct Memo{
    unordered_map<string,shared_ptr<const Exact>> table;
    shared_ptr<const Exact> get(const Solver&s,const Component& c,Clock::time_point stop,int nodes=AHC030_SIGNATURE_NODES){
        if(!AHC030_JOIN_CACHE||c.var.size()<=1)return make_shared<Exact>(meet(s,c,stop,nodes));
        // Domains only shrink. A field's active count is an exact version
        // number along one game; a count match implies the same active set.
        auto key=cache_key(s,c);
        auto p=table.find(key);
        if(p!=table.end()){
            if(p->second->complete)++met.hit;else ++met.failhit;
            return p->second;
        }
        auto ans=make_shared<Exact>(meet(s,c,stop,nodes));
        if(ans->complete||ans->nodes>nodes){
            if(table.size()>=44)table.clear();
            table.emplace(move(key),ans);
        }
        return ans;
    }
};
template<class F> bool placements(const Exact& t,F&& f,Clock::time_point stop){
    if(!t.complete)return false;
    Assignment a{};
    int steps=0;
    const int m=t.vars.size();
    for(auto [x,y]:t.couples)for(const auto &l:x->r)for(const auto &r:y->r){
        auto dfs=[&](auto&& self,int at)->bool{
            if((++steps&1023)==0&&Clock::now()>=stop)return false;
            if(at==m)return f(a);
            const int j=l.group[at]!=UINT16_MAX?l.group[at]:r.group[at];
            for(int v:t.atoms[at][j].sites){a[at]=v;if(!self(self,at+1))return false;}
            return true;
        };
        if(!dfs(dfs,0))return false;
    }
    return true;
}
void hydrate(Solver& s,Component& c,const Exact& q,terminal::Work& w,Clock::time_point stop,bool eliminate){
    if(!q.complete)return;
    c.var=q.vars;c.count=min(q.count,2.e9);c.possible=q.possible;c.certain=q.certain;c.complete=true;c.small.clear();
    if(q.count<=terminal::K){
        const bool ok=placements(q,[&](const Assignment& a){c.small.push_back(a);return true;},stop);
        if(!ok){c.small.clear();c.count=terminal::K+1;}
    }
    if(eliminate)for(int i=0;i<int(q.vars.size());++i){
        const int f=q.vars[i];auto& a=s.shapes[f];
        for(int j=0;j<int(q.atoms[i].size());++j)if(q.mass[i][j]==0.)
            for(int v:q.atoms[i][j].sites)if(a.pos[v].active){
                a.pos[v].active=false;--a.active_count;++w.eliminated;++met.removed;
                for(int j:a.pos[v].cells)--a.cover[j];
            }
        assert(a.active_count>0);
    }
}
using Weight=vector<vector<double>>;
void probabilities(const Solver& s,const Exact& q,Weight& prob){
    if(!q.complete)return;
    for(int i=0;i<int(q.vars.size());++i){
        const int f=q.vars[i];
        prob[f].assign(s.shapes[f].pos.size(),0.);
        for(int j=0;j<int(q.atoms[i].size());++j){
            double z=q.mass[i][j]/(q.count*q.atoms[i][j].sites.size());
            for(int v:q.atoms[i][j].sites)prob[f][v]=z;
        }
    }
}
int next(const Solver& s,const Weight& prob,const Mask& must,const Mask& may){
    double score[Limit]{},p0[Limit];fill_n(p0,s.L,1.);
    for(int i=0;i<s.m;++i){
        const auto& p=s.shapes[i];
        double a[Limit]{};
        for(int j=0;j<int(p.pos.size());++j)if(p.pos[j].active){
            double w=prob[i].empty()?1./p.active_count:prob[i][j];
            for(int c:p.pos[j].cells)a[c]+=w;
        }
        for(int c=0;c<s.L;++c){double x=clamp(a[c],0.,1.);score[c]+=x*(1.-x);p0[c]*=(1.-x);}
    }
    double value=-1.;int q=-1;
    for(int c=0;c<s.L;++c)if(s.observed[c]<0&&s.lower[c]!=s.upper[c]){
        double w=score[c]*(must[c]?.85:(may[c]?1.25:.70));
        if(AHC030_JOIN_PREFER==2)w+=.55*p0[c]*(1.-p0[c]);
        if(w>value)value=w,q=c;
    }
    return q;
}
posterior30::Belief expand(const Solver&s,const vector<shared_ptr<const Exact>>&z,int cap,Clock::time_point stop){
    posterior30::Belief out;out.L=s.L;
    double tot=1.;
    for(auto& x:z){
        if(!x||!x->complete)return {};
        tot*=x->count;if(tot>cap)return {};
    }
    if(tot<=1)return {};
    vector<vector<Assignment>> r(z.size());
    for(int i=0;i<int(z.size());++i){
        if(!placements(*z[i],[&](const Assignment& x){r[i].push_back(x);return true;},stop))return {};
    }
    out.w.reserve(int(tot));
    posterior30::Hidden w;
    int work=0;
    auto rec=[&](auto&& self,int i,Mask support)->bool{
        if((++work&255)==0&&Clock::now()>=stop)return false;
        if(i==int(z.size())){
            w.w.support=support;out.w.push_back(w);return true;
        }
        const auto& comp=*z[i];
        for(const auto& a:r[i]){
            Mask p=support;
            for(int j=0;j<int(comp.vars.size());++j){
                int k=comp.vars[j];w.at[k]=a[j];const auto& v=s.shapes[k].pos[a[j]];
                p|=v.mask;for(int c:v.cells)++w.w.counts[c];
            }
            if(!self(self,i+1,p))return false;
            for(int j=0;j<int(comp.vars.size());++j){
                int k=comp.vars[j];for(int c:s.shapes[k].pos[a[j]].cells)--w.w.counts[c];
            }
        }
        return true;
    };
    if(!rec(rec,0,{}))return {};
    assert(out.w.size()==size_t(tot));
    out.finish();return out;
}
void print(){if constexpr(AHC030_EARLY_DIAG)cout<<"#JOIN "<<met.asked<<' '<<met.complete<<' '<<met.shortfall<<' '<<met.global<<' '
    <<met.removed<<' '<<met.exact<<' '<<met.weighted<<' '<<met.nodes<<' '<<met.products<<' '<<met.hit<<' '<<met.failhit<<'\n';}
}
