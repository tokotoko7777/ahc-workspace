#ifndef AHC030_ACTIVE_PROJECTION
#define AHC030_ACTIVE_PROJECTION 0
#endif
namespace project30 {
using signatures30::Weight;
using signatures30::Exact;
struct Counter{int call=0,success=0,changed=0,truncated=0;int pool_tries=0;long long worlds=0,micros=0;} pc;
using P=array<double,21>;
struct Piece {vector<array<uint8_t,30>> vals; int q=-1;};
P times(const P& a,int n,const P& b,int m){
    P o{};
    for(int i=0;i<=n;++i) if(a[i]!=0)for(int j=0;j<=m;++j)o[i+j]+=a[i]*b[j];
    return o;
}
double gain(const P& all,const P& none,int n,int rule){
    double z=0.,sq=0.,resolved=0.;
    for(int i=0;i<=n;++i)if(all[i]>1.e-20){
        double p=clamp(none[i],0.,all[i]);z+=p;sq+=p*p/all[i];
        if(p<=1.e-10*all[i]||all[i]-p<=1.e-10*all[i])resolved+=all[i];
    }
    const double v=max(0.,sq-z*z);
    return rule==2?resolved*min(z,1.-z)+v*.35:v;
}
int query(const Solver& s,const vector<shared_ptr<const Exact>>& zs,const vector<terminal::Component>& comps,
          const Weight& weight,const Mask& must,const Mask& may,int old,Clock::time_point stop,int rule){
    const auto begin=Clock::now();
    auto ret=[&](int x){pc.micros+=chrono::duration_cast<chrono::microseconds>(Clock::now()-begin).count();return x;};
    ++pc.call;
    assert(zs.size()==comps.size());
    array<double,Limit> mean{},v{},zero;zero.fill(1.);
    Mask miss;
    int complete=0;
    for(int k=0;k<int(zs.size());++k){
        const auto& z=zs[k];
        const bool avail=z&&z->complete&&z->count<=550;
        complete+=avail;
        for(int f:comps[k].var){
            const auto& field=s.shapes[f];
            array<double,Limit> p{};
            for(int j=0;j<int(field.pos.size());++j)if(field.pos[j].active){
                double w=weight[f].empty()?1./field.active_count:weight[f][j];
                for(int c:field.pos[j].cells)p[c]+=w;
            }
            for(int c=0;c<s.L;++c){
                if(!avail&&field.cover[c]&&field.cover[c]<field.active_count)miss[c]=true;
                const double q=clamp(p[c],0.,1.);
                mean[c]+=q;v[c]+=q*(1.-q);zero[c]*=1.-q;
            }
        }
    }
    if(!complete||miss[old])return ret(old);
    vector<int> probes{old},targets;
    vector<pair<double,int>> q,t;
    for(int c=0;c<s.L;++c){
        if(miss[c]||s.observed[c]>=0)continue;
        if(c!=old&&s.lower[c]<s.upper[c])q.emplace_back(-v[c]*(must[c]?.85:(may[c]?1.25:.70)),c);
        if(may[c]&&!must[c])t.emplace_back(-zero[c]*(1.-zero[c]),c);
    }
    if(q.empty()||t.size()<2)return ret(old);
    sort(q.begin(),q.end());sort(t.begin(),t.end());
    for(int i=0;i<min(5,int(q.size()));++i)probes.push_back(q[i].second);
    for(int c:probes)if(may[c]&&!must[c])targets.push_back(c);
    for(auto [v0,c]:t){
        if(targets.size()>=17)break;
        if(find(targets.begin(),targets.end(),c)==targets.end())targets.push_back(c);
    }
    if(targets.empty())return ret(old);
    vector<int> unionCells=probes;
    for(int c:targets)if(find(unionCells.begin(),unionCells.end(),c)==unionCells.end())unionCells.push_back(c);
    array<int,Limit> idx;idx.fill(-1);
    for(int i=0;i<int(unionCells.size());++i)idx[unionCells[i]]=i;
    Mask area;
    for(int c:unionCells)area[c]=true;
    vector<Piece> parts;
    for(int k=0;k<int(zs.size());++k){
        const auto& z=zs[k];if(!z||!z->complete||z->count>550||!(z->possible&area).any())continue;
        if(Clock::now()>=stop){++pc.truncated;return ret(old);}
        Piece p;p.vals.reserve(size_t(z->count));
        int iter=0;
        bool ok=signatures30::placements(*z,[&](const terminal::Assignment& a){
            if((++iter&31)==0&&Clock::now()>=stop)return false;
            array<uint8_t,30> h{};
            for(int i=0;i<int(z->vars.size());++i){
                const auto& f=s.shapes[z->vars[i]].pos[a[i]];
                for(int c:f.cells)if(idx[c]>=0)++h[idx[c]];
            }
            p.vals.push_back(h);
            return true;
        },stop);
        if(!ok||p.vals.empty()){++pc.truncated;return ret(old);}
        assert(p.vals.size()==size_t(z->count));
        pc.worlds+=p.vals.size();parts.push_back(move(p));
    }
    if(parts.empty())return ret(old);
    double best=-1.;int answer=old;
    for(int c:probes){
        const int x=idx[c];
        if(Clock::now()>=stop){++pc.truncated;return ret(old);}
        double value=0.;
        for(int t:targets){
            const int y=idx[t];
            P all{},none{};all[0]=none[0]=1.;
            int len=0;
            for(const auto& p:parts){
                P a{},z{};int m=0;
                for(const auto& r:p.vals){
                    int r0=r[x];++a[r0];if(!r[y])++z[r0];m=max(m,r0);
                }
                const double inv=1./p.vals.size();
                for(int j=0;j<=m;++j){a[j]*=inv;z[j]*=inv;}
                assert(len+m<=s.m);
                all=times(all,len,a,m);none=times(none,len,z,m);len+=m;
            }
            value+=gain(all,none,len,rule);
        }
        ++pc.pool_tries;
        if(value>best*1.025 && value>1.e-10){best=value;answer=c;}
    }
    ++pc.success;pc.changed+=(answer!=old);
    return ret(answer);
}
void print(){if constexpr(AHC030_EARLY_DIAG)cout<<"#PROJECT "<<pc.call<<' '<<pc.success<<' '<<pc.changed<<' '<<pc.truncated<<' '<<pc.pool_tries<<' '<<pc.worlds<<' '<<pc.micros<<'\n';}
}
