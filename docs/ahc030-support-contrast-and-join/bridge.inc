#ifndef AHC030_BRIDGE
#define AHC030_BRIDGE 0
#endif
namespace bridge30 {
struct Counts{int call=0,checked=0,changed=0,old_cross=0,new_cross=0,exact=0;} count;
int choose(const Solver& s,const vector<shared_ptr<const signatures30::Exact>>& zs,
           const vector<terminal::Component>& cs,const signatures30::Weight& w,const Mask& must,
           const Mask& may,int old,Clock::time_point stop){
    if(cs.size()<2||old<0)return old;
    ++count.call;
    vector<pair<double,int>> q;
    std::array<std::array<double,Limit>,20> p{};
    for(int f=0;f<s.m;++f){
        const auto& sh=s.shapes[f];
        for(int j=0;j<int(sh.pos.size());++j)if(sh.pos[j].active){
            const auto& o=sh.pos[j];
            const double a=w[f].empty()?1./sh.active_count:w[f][j];
            for(int c:o.cells)p[f][c]+=a;
        }
    }
    double bv=0.;
    for(int c=0;c<s.L;++c)if(s.observed[c]<0&&s.lower[c]!=s.upper[c]){
        double v=0.;
        for(int f=0;f<s.m;++f)v+=clamp(p[f][c],0.,1.)*(1.-clamp(p[f][c],0.,1.));
        v*=must[c]?.85:(may[c]?1.25:.70);
        if(c==old)bv=v;
        else q.emplace_back(-v,c);
    }
    if(q.empty())return old;
    int n=min<int>(q.size(),9);partial_sort(q.begin(),q.begin()+n,q.end());
    vector<pair<double,int>> probe{{bv,old}};
    for(int j=0;j<n;++j)if(-q[j].first>=.80*bv)probe.emplace_back(-q[j].first,q[j].second);
    int best=old,oldk=0,newk=0;double hi=-1.;
    for(auto [base,c]:probe){
        if(Clock::now()>=stop)return old;
        double prob0=1.,prob1=1.,bsize=0.;
        int parts=0;
        bool exactAll=true;
        for(int j=0;j<int(cs.size());++j){
            const auto& comp=cs[j];int lo=0,up=0;
            double local0=1.,local1=1.;
            for(int f:comp.var){
                const auto& a=s.shapes[f];
                lo+=a.cover[c]==a.active_count;up+=a.cover[c]>0;
                if(!a.cover[c]||a.cover[c]==a.active_count)continue;
                local0*=1.-clamp(p[f][c],0.,1.);
                local1*=clamp(p[f][c],0.,1.);
            }
            if(lo==up)continue;
            ++parts;bsize+=log1p(comp.var.size());
            const auto& e=zs[j];
            if(e&&e->complete&&comp.var.size()<=5&&e->nodes<=330){
                const auto D=project30::pairedDist(s,*e,c,-1);
                local0=D.all[lo];local1=D.all[up];
            }else exactAll=false;
            prob0*=local0;prob1*=local1;
        }
        ++count.checked;count.exact+=exactAll;
        // A far/interior reply can couple different components; at either
        // global lower or upper bound ordinary propagation fixes every
        // optional bit and the newly dug constraint cannot connect them.
        const double danger=parts<=1?0.:
            clamp(1.-prob0-prob1,0.,1.)*(parts-1)*bsize/max(1.,double(s.m));
        const double val=base/(1.+danger);
        if(c==old)oldk=parts;
        if(val>hi){hi=val;best=c;newk=parts;}
    }
    count.changed+=(best!=old);count.old_cross+=oldk;count.new_cross+=newk;
    return best;
}
void print(){if constexpr(AHC030_EARLY_DIAG)cout<<"#BRIDGE "<<count.call<<' '<<count.checked<<' '<<count.changed<<' '<<count.old_cross<<' '<<count.new_cross<<' '<<count.exact<<'\n';}
}
