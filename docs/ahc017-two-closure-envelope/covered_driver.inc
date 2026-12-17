
namespace covered_driver17 {
template<int B>
static void run_exact(Distances& work,std::vector<int>& x,const std::array<int,B>& days,
    const std::array<int,2*B>& e,const std::array<int,B>& sample,
    TP stop,envelope17::Kernel& engine,bool use_cover){
    using P=ahc::pair_partition<B>;
    typename P::Table c;
    for(int a=0;a<B;a++)for(int i=0;i<2;i++)if(x[e[2*a+i]]!=days[a])return;
    auto& perf=repair17::perf;++perf.tried;
    if(!cover17::score<2*B,B>(work,x,days,e,stop,engine,P::masks,c,P::impossible,1,use_cover)){
        ++perf.timed_out;return;
    }
    std::array<int,B> original{};
    for(int i=0;i<B;i++)original[i]=3<<(2*i);
    const auto now=P::value(c,original);
    assert(now<P::impossible);
    ++perf.done;perf.roots+=B*work.g.n;
    auto best=P::solve(c);
    auto approx=P::value(c,sample);
    perf.sample_winner+=sample==best.masks;
    perf.sample_miss+=now>best.value&&sample!=best.masks;
    perf.sample_regress+=approx!=P::impossible&&approx>now;
    if(approx<P::impossible)perf.sample_gain+=now-approx;
    perf.potential_gain+=now-best.value;
    if(best.value>=now){++perf.no_improve;return;}
    perf.actual_gain+=now-best.value;
    ++perf.adopted;
    for(int d=0;d<B;++d){
        perf.double_moved+=std::popcount(unsigned(best.masks[d]&original[d]))==0;
        for(unsigned mask=best.masks[d];mask;mask&=mask-1)x[e[std::countr_zero(mask)]]=days[d];
    }
}
static std::vector<int> solve(const Graph& g,const Roads& r,const std::vector<std::pair<int,int>>& xy,
        const std::vector<int>& origin,TP stop,int arm){
    auto x=origin;
    const auto now=SearchClock::now();
    const auto sites=sparse17::balanced(xy);
    auto q=repair17::plan(g,r,sites,x,std::min(stop,now+std::chrono::milliseconds(115)));
    auto& p=repair17::perf;
    p.offered=q.size();
    if(q.empty())return origin;
    Distances work(g,x);
    envelope17::Kernel k;
    if(arm==11||arm==12||arm==15){
        for(auto j:q){
            if(p.tried>=10||SearchClock::now()+std::chrono::milliseconds(25)>=stop)break;
            const auto m=repair17::masks[j.sample_pick];
            run_exact<2>(work,x,{j.day[0],j.day[1]},{j.edge[0],j.edge[1],j.edge[2],j.edge[3]},
                         {m,15^m},stop,k,arm!=15);
            if(p.timed_out)break;
        }
    }else{
        std::array<int,4> sources{},weights{};
        for(int i=0;i<4;i++){
            const int at=(i*sites.count)/4;
            sources[i]=sites.source[at];weights[i]=sites.weight[at];
        }
        std::vector<triangle17::Job> jobs;
        std::vector<std::array<int,3>> tried;
        const auto scout=std::min(stop,now+std::chrono::milliseconds(175));
        envelope17::Kernel kernel_placeholder;
        for(auto a:q){
            if(jobs.size()>=16||SearchClock::now()>=scout)break;
            for(auto b:q){
                if(jobs.size()>=16||SearchClock::now()>=scout)break;
                int k=-1,seen=0;
                for(int h=0;h<2;h++){
                    if(b.day[h]==a.day[0]||b.day[h]==a.day[1])++seen;
                    else k=h;
                }
                if(k<0||seen!=1)continue;
                triangle17::Job j{{a.day[0],a.day[1],b.day[k]},
                    {a.edge[0],a.edge[1],a.edge[2],a.edge[3],b.edge[2*k],b.edge[2*k+1]},{}};
                auto days=j.d;std::sort(days.begin(),days.end());
                if(std::find(tried.begin(),tried.end(),days)!=tried.end())continue;
                tried.push_back(days);
                triangle17::P::Table c;
                if(!triangle17::price(work,x,j,sources,weights,scout,kernel_placeholder,c,1))break;
                j.sample=triangle17::P::solve(c);
                j.priority=triangle17::P::value(c,triangle17::origin)-j.sample.value;
                jobs.push_back(j);
            }
        }
        std::stable_sort(jobs.begin(),jobs.end(),[](const auto& a,const auto& b){return a.priority>b.priority;});
        p.offered=jobs.size();
        for(auto j:jobs){
            if(p.tried>=7||SearchClock::now()+std::chrono::milliseconds(25)>=stop)break;
            run_exact<3>(work,x,j.d,j.e,j.sample.masks,stop,k,true);
            if(p.timed_out)break;
        }
    }
    repair17::detail=k.stats;
    p.run_us=repair17::micros(now);
    // In shadow even later proposed boards are identical to those in the
    // active arm, but the unchanged starting board is returned.
    return arm==12||arm==14?origin:x;
}
}
