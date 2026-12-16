from pathlib import Path
import sys
src,out=map(Path,sys.argv[1:3]);s=src.read_text()
def put(old,new):
    global s
    assert s.count(old)==1,old;s=s.replace(old,new)
put('''    SearchRng rng{0x6317052f841a96d3ULL};''','''    SearchRng rng{0x6317052f841a96d3ULL};
    Sites secondary;
    bool sample_confirm(const bundle17::Set& p,const Packing& pool,TP stop,I64 primary){
        I64 delta=0;
        for(int j=0;j<secondary.count;++j){
            if(SearchClock::now()>=stop)return false;
            const int u=secondary.source[j];
            I64 old=0,ne=0;
            for(int day:pool.day)old+=system.full_sum(u,day);
            p.apply(x);
            for(int day:pool.day)ne+=system.full_sum(u,day);
            p.undo(x);
            delta+=(ne-old)*secondary.weight[j];
        }
        return primary+delta<0;
    }''')
put('''bundle17::Bucket& bucket,const sparse17::Price& gp,Metrics& log)''','''bundle17::Bucket& bucket,const sparse17::Price& gp,Metrics& log,const std::vector<std::pair<int,int>>& xy)''')
put('''        for(int d=0;d<g.d;++d)for(int j=0;j<s.count;++j)day_total[d]+=I64(s.weight[j])*trees[d*s.count+j].sum;
    }''','''        for(int d=0;d<g.d;++d)for(int j=0;j<s.count;++j)day_total[d]+=I64(s.weight[j])*trees[d*s.count+j].sum;
        std::vector<std::pair<unsigned,int>> pts;
        for(int u=0;u<g.n;++u)if(!s.taken[u]){
            const auto [x,y]=xy[u];
            unsigned v=0;
            for(int b=0;b<10;++b){v|=((x>>b)&1u)<<(2*b);v|=((y>>b)&1u)<<(2*b+1);}
            pts.emplace_back(v,u);
        }
        std::sort(pts.begin(),pts.end());
        SearchRng map{0x4161138a3db43de5ULL};
        const int cap=12,points=pts.size();
        for(int j=0;j<cap;++j){
            int L=j*points/cap,R=(j+1)*points/cap;
            secondary.add(pts[L+map.next()%(R-L)].second);
            secondary.weight[j]=(j+1)*g.n/cap-j*g.n/cap;
        }
    }''')
put('''    int calls=0,eligible=0,evals=0,disconnected=0,guesses=0,certified=0,''','''    int tried_confirmation=0,no_confirmation=0;
    int calls=0,eligible=0,evals=0,disconnected=0,guesses=0,certified=0,''')
put('''            p.apply(x);slots.move(p);''','''            ++stats.tried_confirmation;
            if(!sample_confirm(p,pool,stop,best.delta)){
                stats.nanoseconds+=(SearchClock::now()-began).count();
                ++stats.no_confirmation;
                return false;
            }
            p.apply(x);slots.move(p);''')
put('cut_screen17::Profile& proof,eligibility17::More& extra,compound17::Metrics& compound){',
    'cut_screen17::Profile& proof,eligibility17::More& extra,compound17::Metrics& compound,const std::vector<std::pair<int,int>>& xy){')
put('compound17::Work batch(g,sites,x,cache,sys,index,guide,compound);','compound17::Work batch(g,sites,x,cache,sys,index,guide,compound,xy);')
put('floor17::search(r,g,sources,start,cutoff,stats,ped,screen,eligibility,compound)',
    'floor17::search(r,g,sources,start,cutoff,stats,ped,screen,eligibility,compound,xy)')
put('''             <<" ehit="<<eligibility.hit''','''             <<" confirm_3day="<<compound.tried_confirmation<<" filter_3day="<<compound.no_confirmation
             <<" ehit="<<eligibility.hit''')
out.write_text(s)
