// Compile with -I pointing to the folder containing the generated variant.cpp.
#define main ahc059_solver_entry
#include "variant.cpp"
#undef main
int main() {
    RNG rng; rng.x=0x20261214;
    const auto d=[](int x,int y) {
        return y==401 ? 0 : std::abs(x/20-y/20)+std::abs(x%20-y%20);
    };
    const std::vector<int> witness{110,180,11,239,134,186,231,35,341,252,19,392,54,153,345,401};
    const std::array<int,9> starts{1,5,9,15};
    const auto trap=make_blocks(3,starts,witness,d);
    assert(trap.cost(trap.exact())==15);
    assert(trap.cost(trap.pair())==20);
    int bsum=0,dsum=0,better=0,tied=0,brute_cases=0;
    for(int t=0;t<300;++t) {
        std::vector<int> cells(400);
        std::iota(cells.begin(),cells.end(),0);
        for(int i=399;i>0;--i)std::swap(cells[i],cells[rng.get()%(i+1)]);
        auto pop=[&]{int x=cells.back();cells.pop_back();return x;};
        const int k=2+t%7;
        std::array<int,9> ranges{};
        std::vector<int> route{pop()};
        const int successor=t%2 ? pop() : 401;
        for(int i=0;i<k;++i) {
            ranges[i]=route.size();
            const int n=2*(1+rng.get()%4);
            for(int j=0;j<n;++j) route.push_back(pop());
        }
        ranges[k]=route.size();
        route.push_back(successor);
        const auto b=make_blocks(k,ranges,route,d);
        const auto q=b.exact();
        const int opt=b.cost(q), bcost=b.cost(b.pair());
        assert(opt<=bcost);
        better+=opt<bcost;tied+=opt==bcost;bsum+=bcost;dsum+=opt;
        int visited=0;
        for(int i=0;i<k;++i) {
            assert(q[i]>=0 && q[i]<2*k);
            visited|=1<<(q[i]/2);
        }
        assert(visited==(1<<k)-1);
        if(k<=6) {
            ++brute_cases;
            int ref=1000000;
            AHC059Blocks::Order a{};
            std::iota(a.begin(),a.end(),0);
            do {
                for(int mask=0;mask<(1<<k);++mask) {
                    int prev=route[0], score=0;
                    for(int i=0;i<k;++i) {
                        const int j=a[i],l=ranges[j],r=ranges[j+1]-1;
                        int first=route[mask>>i&1?r:l],last=route[mask>>i&1?l:r];
                        score+=d(prev,first);prev=last;
                    }
                    ref=std::min(ref,score+d(prev,successor));
                }
            }while(std::next_permutation(a.begin(),a.begin()+k));
            assert(ref==opt);
        }
    }
    std::cout<<bsum<<' '<<dsum<<' '<<better<<' '<<tied<<' '<<brute_cases<<'\n';
}
