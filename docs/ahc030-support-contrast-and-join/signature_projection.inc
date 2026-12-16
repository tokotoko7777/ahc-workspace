namespace project30{
struct PairDist{P all{},none{};int len=0;};
PairDist pairedDist(const Solver& s,const Exact& z,int qb,int t){
    PairDist out; const int m=z.vars.size();
    vector<vector<array<int,4>>> atom(m);
    for(int i=0;i<m;++i){
        const auto& field=s.shapes[z.vars[i]];
        for(const auto& g:z.atoms[i]){
            array<int,4> qty{};
            for(int k:g.sites)++qty[2*(qb>=0&&field.pos[k].mask[qb])+(t>=0&&field.pos[k].mask[t])];
            atom[i].push_back(qty);
        }
    }
    auto part=[&](const signatures30::Bucket& b){
        PairDist p;
        for(const auto& x:b.r){
            P a{},no{};a[0]=no[0]=1.;int n=0;
            for(int i=0;i<m;++i)if(x.group[i]!=UINT16_MAX){
                const auto A=atom[i][x.group[i]];
                P v{},vn{};v[0]=A[0]+A[1];v[1]=A[2]+A[3];vn[0]=A[0];vn[1]=A[2];
                int k=(v[1]>0);
                a=times(a,n,v,k);no=times(no,n,vn,k);n+=k;
            }
            for(int i=0;i<=n;++i){p.all[i]+=a[i];p.none[i]+=no[i];}
            p.len=max(p.len,n);
        }
        return p;
    };
    for(const auto& [l,r]:z.couples){
        const auto a=part(*l),b=part(*r);
        P va=times(a.all,a.len,b.all,b.len),vn=times(a.none,a.len,b.none,b.len);
        const int m0=a.len+b.len;
        out.len=max(out.len,m0);
        for(int i=0;i<=m0;++i){out.all[i]+=va[i];out.none[i]+=vn[i];}
    }
    for(int i=0;i<=out.len;++i){out.all[i]/=z.count;out.none[i]/=z.count;}
    return out;
}
int compressed_query(const Solver& s,const vector<shared_ptr<const Exact>>& zs,const vector<terminal::Component>& comps,
          const Weight& weight,const Mask& must,const Mask& may,int old,Clock::time_point stop,int rule){
    const auto begin=Clock::now();
    auto ret=[&](int x){pc.micros+=chrono::duration_cast<chrono::microseconds>(Clock::now()-begin).count();return x;};
    ++pc.call;
    struct Slot{const Exact* z;Mask variable;};
    vector<Slot> good;
    Mask missing;
    array<double,Limit> score{},zero;zero.fill(1.);
    for(int k=0;k<int(zs.size());++k){
        const auto& z=zs[k];
        int rows=0,sites=0;
        if(z&&z->complete){
            for(const auto& [a,b]:z->couples)rows+=a->r.size()+b->r.size();
            for(const auto& own:z->atoms)for(const auto& sig:own)sites+=sig.sites.size();
        }
        const bool avail=z&&z->complete&&rows<=300&&sites<=1750;
        Mask var;
        for(int f:comps[k].var){
            const auto& field=s.shapes[f];
            array<double,Limit> p{};
            for(int j=0;j<int(field.pos.size());++j)if(field.pos[j].active){
                const double v=weight[f].empty()?1./field.active_count:weight[f][j];
                for(int c:field.pos[j].cells)p[c]+=v;
            }
            for(int c=0;c<s.L;++c){
                var[c]=var[c]||(field.cover[c]&&field.cover[c]<field.active_count);
                const double a=clamp(p[c],0.,1.);
                score[c]+=a*(1.-a);zero[c]*=1.-a;
            }
        }
        if(avail)good.push_back({z.get(),var});
        else missing|=var;
    }
    if(good.empty())return ret(old);
    vector<pair<double,int>> qs,ts;
    for(int c=0;c<s.L;++c) if(!missing[c]&&s.observed[c]<0){
        if(c!=old&&s.lower[c]<s.upper[c])qs.emplace_back(-score[c]*(must[c]?.85:(may[c]?1.25:.70)),c);
        if(may[c]&&!must[c])ts.emplace_back(-zero[c]*(1.-zero[c]),c);
    }
    if(ts.size()<2||qs.empty())return ret(old);
    sort(qs.begin(),qs.end());sort(ts.begin(),ts.end());
    vector<int> probes,targets;
    const bool old_modeled=!missing[old];
    if(old_modeled)probes.push_back(old);
    if(!old_modeled&&rule==3)return ret(old);
    for(int i=0;i<min(4,int(qs.size()));++i)probes.push_back(qs[i].second);
    for(int q:probes)if(!must[q]&&may[q])targets.push_back(q);
    for(auto [v,t]:ts){if(targets.size()>=9)break;if(find(targets.begin(),targets.end(),t)==targets.end())targets.push_back(t);}
    double best=-1.;int answer=old;
    for(int c:probes){
        double v=0.;
        for(int t:targets){
            if(Clock::now()>=stop){++pc.truncated;return ret(old);}
            P all{},none{};all[0]=none[0]=1.;int len=0;
            for(const auto& u:good){
                if(!u.z->possible[c]&&!u.z->possible[t])continue;
                const int qb=u.variable[c]?c:-1;
                const int target=u.z->possible[t]?t:-1;
                if(qb<0&&target<0)continue;
                const auto a=pairedDist(s,*u.z,qb,target);
                assert(len+a.len<=s.m);
                all=times(all,len,a.all,a.len);none=times(none,len,a.none,a.len);len+=a.len;
            }
            v+=gain(all,none,len,1);
        }
        ++pc.pool_tries;
        // If the incumbent query is not modelable, a conservative eligibility
        // floor avoids claiming an exact preference for two incomparable values.
        if((old_modeled||v>.34)&&v>best*1.025&&v>1.e-10){best=v;answer=c;}
    }
    ++pc.success;pc.changed+=(answer!=old);
    return ret(answer);
}
}
