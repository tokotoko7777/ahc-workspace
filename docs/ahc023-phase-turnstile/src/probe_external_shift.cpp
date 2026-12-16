#define AHC023_GATE_TEST_ONLY
#include "engine-quotient.cpp"
#include <fstream>
int main(int argc,char** argv){
    if(argc!=2)return 2;
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    int t,h,w,i;if(!(std::cin>>t>>h>>w>>i))return 3;
    int n=h*w,root=i*w;std::vector<std::vector<int>> adj(n);
    auto add=[&](int a,int b){adj[a].push_back(b);adj[b].push_back(a);};
    std::string s;
    for(int r=0;r+1<h;++r){std::cin>>s;for(int c=0;c<w;++c)if(s[c]=='0')add(r*w+c,(r+1)*w+c);}
    for(int r=0;r<h;++r){std::cin>>s;for(int c=0;c+1<w;++c)if(s[c]=='0')add(r*w+c,r*w+c+1);}
    int k;std::cin>>k;std::vector<Crop> c(k);for(auto& x:c)std::cin>>x.start>>x.end;
    std::ifstream input(argv[1]);unsigned m;input>>m;
    std::vector<Task> plan;plan.reserve(m);
    for(unsigned j=0;j<m;++j){int a,r,v,p;input>>a>>r>>v>>p;plan.push_back({a-1,r*w+v,p});}
    assert(input.good()&&gate_lns::exact_valid(root,t,c,adj,plan));
    turn23::Board board(root,t,c,adj);board.load(plan);
    auto rings=turn23::make_rings(adj,h,w);auto tape=turn23::tape(board,rings,plan,42);
    const auto finish=turn23::Clock::now()+std::chrono::seconds(5);
    std::vector<Task> best=plan;
    int slack=0,windows=0,dep=0,decisive=0,check=0,legal=0,new_room=0,bestdelta=0,baseImprove=0;
    for(auto x:plan)slack+=c[x.crop].start>x.start;
    turn23::Stats report;
    for(auto key:tape){
        if(turn23::Clock::now()>=finish)break;
        const auto& ring=rings[key.ring];
        std::vector<int> port(n);
        for(int j=0;j<int(ring.lane.size());++j)port[ring.lane[j]]=ring.side[j];
        auto reached=[&](int day,int v,int own,int mode){
            const auto& busy=board.busy[2*(day-1)];
            auto pass=[&](int a){return (busy[a]<0||busy[a]==own)&&(!port[a]||(port[a]&mode));};
            if(!pass(root))return false;
            std::array<int,turn23::nmax> q{};
            std::array<char,turn23::nmax> seen{};
            int end=1;q[0]=root;seen[root]=1;
            for(int j=0;j<end;++j)for(int u:adj[q[j]])if(!seen[u]&&pass(u)){
                q[end++]=u;seen[u]=1;
            }
            return bool(seen[v]);
        };
        std::vector<std::pair<int,int>> offer;
        for(int j=0;j<int(plan.size());++j){
            auto x=plan[j];
            if(port[x.cell]||x.start<key.l||x.start>key.r||x.start>=c[x.crop].start)continue;
            if(reached(x.start,x.cell,x.crop,0))continue;
            int oldMask=0;
            for(int mode=1;mode<=2;++mode)if(reached(x.start,x.cell,x.crop,mode))oldMask|=1<<mode;
            if(oldMask==6)continue;
            ++dep;
            for(int p=c[x.crop].start;p>x.start;--p){
                int mask=0;
                for(int mode=0;mode<=2;++mode)if(!(oldMask>>mode&1)&&reached(p,x.cell,x.crop,mode))mask|=1<<mode;
                if(mask){offer.emplace_back(j,p);++decisive;break;}
            }
        }
        if(offer.empty())continue;
        ++windows;
        turn23::State orig;turn23::Patch p0;
        if(turn23::atlas(board,ring,key.l,key.r,plan,orig,p0,report,finish)){
            turn23::preserve(board,ring,orig,p0,plan,report,turn23::ALL|turn23::OLD,false);
        }
        for(int j=0;j<std::min<int>(4,offer.size())&&turn23::Clock::now()<finish;++j){
            ++check;
            auto [q,p]=offer[j];auto moved=plan;moved[q].start=p;
            // Later planting reduces occupancy. Nevertheless the new visit is
            // not free, so always check the actual plan independently.
            if(!gate_lns::exact_valid(root,t,c,adj,moved))continue;
            ++legal;
            turn23::Board shifted(root,t,c,adj);shifted.load(moved);
            turn23::State atlas;turn23::Patch p1;
            if(!turn23::atlas(shifted,ring,key.l,key.r,moved,atlas,p1,report,finish))continue;
            turn23::preserve(shifted,ring,atlas,p1,moved,report,turn23::ALL|turn23::OLD,false);
            if(p1.gain()>std::max(0,p0.gain())){
                ++new_room;
                int delta=p1.gain();
                if(delta>bestdelta){
                    auto next=turn23::apply(moved,p1);
                    assert(gate_lns::exact_valid(root,t,c,adj,next));
                    best=std::move(next);bestdelta=delta;baseImprove=p0.gain();
                }
            }
        }
    }
    std::cerr<<"dep_windows="<<windows<<" early_jobs="<<slack<<" dependent_jobs="<<dep
        <<" alt_jobs="<<decisive<<" shift_checked="<<check<<" shift_legal="<<legal
        <<" new_room="<<new_room<<" shift_gain="<<bestdelta<<" no_shift_gain="<<baseImprove<<'\n';
    std::cout<<best.size()<<'\n';for(auto x:best)std::cout<<x.crop+1<<' '<<x.cell/w<<' '<<x.cell%w<<' '<<x.start<<'\n';
}
