#define DIFFERENTIAL
#include "solver.cpp"
// Study-only postprocessor. After the board: 400 original cell IDs in Z order.
int main(int argc,char** argv) {
    epoch=Clock::now(); std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    if(!read_input()||argc!=2)return 2;
    Path p;p.a[0]=S;p.a[C+1]=E;
    for(int i=1;i<=C;++i)if(!(std::cin>>p.a[i]))return 2;
    Relay relay;relay.reset(p);
    int t0=micros();relay.polish(std::atoi(argv[1]),100000);
    assert(objective(p.a)-relay.saved==relay.cost());
    int stop=micros();relay.emit();
    std::cerr<<"Moves = "<<relay.cost()<<" path_hash="<<p.hash()<<" path="<<objective(p.a)
     <<" transfers="<<relay.count<<" nested="<<relay.distant<<" nested_saved="<<relay.distant_saved
     <<" relay_us="<<stop-t0<<" eval="<<relay.examined<<'\n';
}
