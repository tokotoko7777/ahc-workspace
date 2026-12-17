int morton_unit(){
    std::vector<P> line;
    for(int i=0;i<20;++i)line.push_back({i*5000,100000-i*5000,33333});
    std::vector<std::vector<P>> suite{
        std::vector<P>(20,P{55555,55555,55555}),line,
        {{0,0,0},{100000,0,0},{0,100000,0},{0,0,100000},{0,0,0},{100000,0,0}},
        {{50000,50000,50000},{50001,50004,50028},{50005,50002,50017},
         {50015,50001,50005},{50011,50014,50002},{49995,50018,50003}}
    };
    U tile_prune=0,tile_offered=0,tie_prune=0,visited=0,total=0;
    for(std::size_t i=0;i<suite.size();++i){
        const auto& tube=suite[i];
        Watch g{Clock::time_point::max(),false},w{Clock::time_point::max(),false};
        GridStats s;
        CountedGrid grid(tube,g,s);KD old(tube,w);
        need(grid.mesh==old.mesh,"qa-grid-mesh");
        for(int j=0;j<24;++j){
            P x{};
            if(i==1){const int u=345+j*4777%100000;x={u,100000-u,33333+j%4};}
            else if(i==3)x={49990+j*37%50,49990+j*41%50,49990+j*17%50};
            else x={j*17383%100001,j*13309%100001,j*3329%100001};
            if(j==0)x=tube[0];
            if(j==1&&i!=1&&i!=3)x={25000,25000,25000};
            const auto a=grid.closest(x),b=old.closest(x),c=grid.scan(x);
            need(a.p==b.p&&a.n==b.n&&a.term==b.term&&a.p==c.p&&a.n==c.n&&a.term==c.term,
                 "qa-morton-versus-KD-and-scan");
            ++total;
        }
        if(i==0)need(s.occupied==1&&s.max_leaf==122570&&s.tiles==0&&s.point_offers==24*20,
                     "qa-all-coincident-skip-leaf");
        if(i==1)need(s.max_leaf>BLOCK_POINTS&&s.tiles>0&&s.tiles_tested>0&&s.tiles_pruned>0,
                     "qa-collinear-heavy-leaf-prune");
        tile_prune+=s.tiles_pruned;tile_offered+=s.tiles_tested;tie_prune+=s.equal_prunes;visited+=s.tree_visits;
    }
    need(total==96&&tile_prune>0&&tie_prune>0,"qa-morton-total");
    std::cout<<"{\"synthetic_exact\":"<<total<<",\"tile_tested\":"<<tile_offered
             <<",\"tile_pruned\":"<<tile_prune<<",\"equal_pruned\":"<<tie_prune
             <<",\"nodes_visited\":"<<visited<<",\"time_measured\":false}\n";
    return 0;
}

int abort_demo(std::string_view mode,const char* file){
    const auto a=input(std::cin);
    need(a.K==20&&a.H==31&&a.T==14000,"qa-abort-fixture");
    std::ifstream f(file);need(bool(f),"qa-abort-tape-file");
    const auto t=read_tape(f,a);
    Watch base{Clock::time_point::max(),false};Pick old;
    finish(old,a.K,a.T,a.D,a.goal,t,base);
    need(old.ready&&old.cost==445,"qa-abort-old-fallback");
    Watch stop{Clock::time_point::max(),false};
    if(mode=="build"){stop.qa_phase="deadline-grid-count";stop.qa_skip=1;}
    else if(mode=="query"){stop.qa_phase="qa-grid-descend";stop.qa_skip=3;}
    else if(mode=="draw"){stop.qa_phase="deadline-render";stop.qa_skip=1;}
    else throw Stop{"qa-abort-stage"};
    const auto z=solve(a.K,a.T,a.D,a.tube,a.goal,stop);
    need(z.stop==stop.qa_phase&&!z.ready&&z.board.ops.empty()&&z.cost==INF,"qa-abort-not-ready");
    if(mode=="build")need(z.grid.recipes>0&&z.grid.recipes<points(a.K)&&z.done==0,"qa-abort-partial-build");
    if(mode=="query")need(z.grid.recipes==points(a.K)&&z.grid.tree_visits>0&&z.done<a.H,"qa-abort-partial-search");
    if(mode=="draw")need(z.done==a.H&&z.stock.O>0,"qa-abort-partial-draw");
    std::ostringstream rejected;
    const bool taken=select(z,2,old.cost,rejected,std::cerr);
    need(!taken&&rejected.str().empty(),"qa-accept-partial-candidate");
    old.board.print(std::cout);
    return 0;
}
