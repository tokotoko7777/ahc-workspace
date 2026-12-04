#define AHC_PREFIX_RUN_BEAM
#define main solver_main
#include "prefix-run-beam.cpp"
#undef main
int main(){
    Maze m;if(!m.read())return 1;
    std::string seq;std::vector<int>a;
    if(std::cin>>seq) for(char c:seq)a.push_back(int(std::find(Maze::labels,Maze::labels+4,c)-Maze::labels));
    else a=m.geometric({0,1,2,3},1./(1.-m.forget));
    if(a.size()!=200)return 2;
    PrefixRunBeam e(m,a);
    std::vector<double> init(Maze::cells);init[m.start]=1.;
    ForwardBackwardDP<int> dp(Maze::cells);
    auto tr=m.transitions();
    auto score=[&](const auto& v){dp.build(init,v,tr);return dp.score();};
    std::mt19937 rng(4726);
    for(int k=0;k<100;++k){
        PrefixRunBeam::Node z;
        z.mass[m.start]=1.;
        PrefixRunBeam::F tmp{};
        int orig=30+int(rng()%120);
        z.shift=int(rng()%25)-12;
        std::vector<int> trial;
        for(int t=0;t<orig+z.shift;++t)trial.push_back(rng()%4);
        for(int t=0;t<int(trial.size());++t)z.earned+=e.step(z.mass,tmp,trial[t],t);
        trial.insert(trial.end(),a.begin()+orig,a.end());trial.resize(200,a.back());
        if(std::abs(e.key(z,orig)-score(trial))>1e-9)return 3;
    }
    const auto start=std::chrono::steady_clock::now();
    auto b=PrefixRunBeam(m,a).solve();
    auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    const double before=score(a),after=score(b);
    if(after<before-1e-9)return 4;
    std::cout<<std::llround(before*250000.)<<'\t'<<std::llround(after*250000.)<<'\t'<<ms<<'\t';
    for(int v:b)std::cout<<Maze::labels[v];
    std::cout<<'\n';
}
