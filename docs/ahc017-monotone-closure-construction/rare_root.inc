#ifndef AHC017_RARE_ROOT
#define AHC017_RARE_ROOT 0
#endif
#ifndef AHC017_RARE_PERIOD
#define AHC017_RARE_PERIOD 5
#endif
namespace rare17 {
struct Log{int eligible=0,runs=0,veto=0,hit=0,miss=0;I64 cancelled=0;} log;
struct Saved {unsigned epoch=0; I64 value=0;};
struct Probe{
    std::vector<std::array<Saved,12>> previous;
    std::array<std::vector<int>,4> extra;
    std::array<int,12> ids{};
    int count=0;
    void begin(const Sites& s,const std::vector<std::pair<int,int>>& xy,int days){
        previous.resize(days);
        const int n=xy.size();
        for(int g=0;g<4;++g){
            std::vector<std::pair<int,int>> choose;
            for(int i=0;i<n;++i){
                const auto [x,y]=xy[i];
                if(s.taken[i]||2*(x>=500)+(y>=500)!=g)continue;
                int closest=1'000'000'000;
                for(int k=0;k<s.count;++k){
                    const auto [u,v]=xy[s.source[k]];
                    closest=std::min(closest,(x-u)*(x-u)+(y-v)*(y-v));
                }
                choose.emplace_back(closest,i);
            }
            std::sort(choose.begin(),choose.end());
            // Enough distinct fixed roots for a proper control with equal area.
            for(int i=0;i<3&&i<int(choose.size());++i){
                const int j=choose[choose.size()-1-i].second;
                extra[g].push_back(count);ids[count++]=j;
            }
        }
    }
    bool reject(Distances& dist,std::vector<int>& labels,const Proposal& p,std::vector<unsigned>& epoch,
        const Sites& s,I64 delta,int area,SearchRng& rng,TP stop){
        ++log.eligible;
        if(rng.next()%AHC017_RARE_PERIOD!=0||
           !AHC017_FIXED_PROPOSALS&&SearchClock::now()+std::chrono::milliseconds(12)>=stop||!count)return false;
        int k=0;
        if(AHC017_RARE_ROOT==1||extra[area].empty())k=rng.next()%count;
        else k=extra[area][rng.next()%extra[area].size()];
        const int day[2]{p.da,p.db};
        ++log.runs;
        I64 old=0,now=0;
        for(int d:day)now+=dist.full_sum(ids[k],d);
        undo_move(labels,p);
        for(int d:day){
            auto& a=previous[d][k];
            if(a.epoch!=epoch[d]){
                a.epoch=epoch[d];a.value=dist.full_sum(ids[k],d);++log.miss;
            }else ++log.hit;
            old+=a.value;
        }
        apply_move(labels,p);
        const I64 weight=std::max(1,dist.g.n/std::max(1,s.count));
        const I64 estimate=delta+weight*(now-old);
        if(estimate>0){++log.veto;log.cancelled-=delta;return true;}
        return false;
    }
};
}
