#define AHC045_UNIT
#include "source.cpp"
int main(int argc,char** argv) {
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    assert(argc==3);
    gradient_grouped045=std::string_view(argv[1])=="1";
    gradient_audit045=std::string_view(argv[2])=="audit";
    gradient_profile045=!gradient_audit045;
    // Read only public boxes/dimensions and the recorded replies the solver trained on.
    Model model;
    assert(std::cin>>model.n>>model.m>>model.budget>>model.limit>>model.width);
    model.sizes.resize(model.m);model.pos.resize(model.n);
    for(int& s:model.sizes)assert(std::cin>>s);
    for(auto& p:model.pos)assert(std::cin>>p.lx>>p.rx>>p.ly>>p.ry);
    int count;assert(std::cin>>count);
    for(int i=0;i<count;++i){
        int a,b;assert(std::cin>>a>>b);
        assert(0<=a&&a<model.n*model.n&&0<=b&&b<model.n*model.n);
        model.inequalities.emplace_back(a,b);
    }
    assert(std::is_sorted(model.inequalities.begin(),model.inequalities.end())&&
           std::adjacent_find(model.inequalities.begin(),model.inequalities.end())==model.inequalities.end());
    model.measure();
    std::vector<std::vector<std::array<int,2>>> particles;
    const auto t=std::clock();
    latent(model,nullptr,certified_mst::Clock::time_point::max(),&particles);
    const auto elapsed=std::clock()-t;
    std::cerr<<"ISOLATED_CPU "<<elapsed<<' '<<CLOCKS_PER_SEC<<'\n';
    assert(particles.size()==32);
    // Canonical explicit bit words; external Python trial hashes across processes.
    for(auto& x:particles)
        for(auto p:x)std::cout<<p[0]<<':'<<p[1]<<' ';
    std::cout<<'\n'<<std::hex;
    for(float x:model.cost)std::cout<<std::bit_cast<uint32_t>(x)<<' ';
    std::cout<<'\n';
}
