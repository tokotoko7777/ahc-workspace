#ifndef AHC030_COMPRESSED_JOIN
#define AHC030_COMPRESSED_JOIN 0
#endif
namespace compress30 {
using signatures30::Exact;
using terminal::Assignment;
struct Part {array<uint8_t,Limit> cv{};Assignment at{};Mask support;int multiplicity=0;};
struct Counts{int call=0,eligible=0,done=0;long long raw=0,kept=0,global=0,micros=0;};
Counts ct;
posterior30::Belief join(const Solver& s,const vector<shared_ptr<const Exact>>& zs,int cap,Clock::time_point stop){
    ++ct.call;
    if(Clock::now()>=stop)return {};
    double product=1.;int work=0;bool sym=false;
    for(const auto& z:zs){
        if(!z||!z->complete||z->count>3500)return {};
        product*=z->count;work+=int(z->count);
        for(int x:z->vars)for(int y:z->vars)if(x<y&&s.shapes[x].pos[0].mask==s.shapes[y].pos[0].mask)sym=true;
    }
    if(!sym||product<=cap||work>9000)return {};
    ++ct.eligible;
    const auto a0=Clock::now();
    vector<vector<Part>> rows(zs.size());
    uint64_t combinations=1;
    for(int k=0;k<int(zs.size());++k){
        const auto& z=*zs[k];
        unordered_map<string,int> exact;exact.reserve(size_t(z.count));
        int passed=0;
        const bool ok=signatures30::placements(z,[&](const Assignment& at){
            if((++passed&255)==0&&Clock::now()>=stop)return false;
            Part p;
            p.at=at;
            for(int i=0;i<int(z.vars.size());++i){
                const auto& q=s.shapes[z.vars[i]].pos[at[i]];
                p.support|=q.mask;for(int c:q.cells)++p.cv[c];
            }
            string key(reinterpret_cast<const char*>(p.cv.data()),s.L);
            auto [it,add]=exact.try_emplace(std::move(key),rows[k].size());
            if(add)rows[k].push_back(std::move(p));
            ++rows[k][it->second].multiplicity;
            return true;
        },stop);
        if(!ok||rows[k].empty())return {};
        assert(passed==int(z.count));
        ct.raw+=passed;ct.kept+=rows[k].size();
        if(combinations>uint64_t(cap)/rows[k].size())return {};
        combinations*=rows[k].size();
    }
    if(Clock::now()>=stop||combinations<=1)return {};
    posterior30::Belief b;b.L=s.L;b.w.reserve(combinations);
    vector<double> multiplicity;multiplicity.reserve(combinations);
    int steps=0;
    posterior30::Hidden h;
    auto go=[&](auto&& self,int k,Mask m,double z)->bool{
        if((++steps&255)==0&&Clock::now()>=stop)return false;
        if(k==int(rows.size())){
            h.w.support=m;b.w.push_back(h);multiplicity.push_back(z);return true;
        }
        const auto& comp=*zs[k];
        for(const auto& p:rows[k]){
            // All worlds collapsed into p have exactly the same count grid.
            // One actual placement representative suffices for count queries.
            for(int i=0;i<int(comp.vars.size());++i){
                const int f=comp.vars[i];h.at[f]=p.at[i];
                for(int c:s.shapes[f].pos[p.at[i]].cells)++h.w.counts[c];
            }
            if(!self(self,k+1,m|p.support,z+log(double(p.multiplicity))))return false;
            for(int i=0;i<int(comp.vars.size());++i){
                const int f=comp.vars[i];for(int c:s.shapes[f].pos[p.at[i]].cells)--h.w.counts[c];
            }
        }
        return true;
    };
    if(!go(go,0,{},0.)||Clock::now()>=stop)return {};
    b.finish();b.logw=move(multiplicity);
    ++ct.done;ct.global+=b.w.size();
    ct.micros+=chrono::duration_cast<chrono::microseconds>(Clock::now()-a0).count();
    return b;
}
void print(){if constexpr(AHC030_EARLY_DIAG)cout<<"#COMPACT "<<ct.call<<' '<<ct.eligible<<' '<<ct.done<<' '<<ct.raw<<' '<<ct.kept<<' '<<ct.global<<' '<<ct.micros<<'\n';}
}
