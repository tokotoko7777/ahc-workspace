#define AHC_ROTATION_KICK
#define main solver_main
#include "rotation-kick.cpp"
#undef main
int main(){
    Maze m;
    assert(m.read());
    std::vector<double> init(Maze::cells);
    init[m.start]=1;
    auto tr=m.transitions();
    ForwardBackwardDP<int> dp(Maze::cells);
    auto a=m.greedy(3.0,std::array<int,4>{0,1,2,3});
    std::mt19937 rng(6670);
    for(int k=0;k<240;++k) {
        int w=6+rng()%17,lo=rng()%(201-w);
        auto b=a;
        std::rotate(b.begin()+lo,b.begin()+lo+1+rng()%(w-1),b.begin()+lo+w);
        RotationKick eval(m,a,lo,lo+w);
        dp.build(init,b,tr);
        assert(std::abs(eval.score(b)-dp.score())<1e-9);
    }
    for(int i=0;i<160;++i) {
        std::vector<int> b;
        if(!rotate_kick(m,a,b,rng))continue;
        assert(b.size()==a.size());
        assert(std::is_permutation(a.begin(),a.end(),b.begin(),b.end()));
    }
}
