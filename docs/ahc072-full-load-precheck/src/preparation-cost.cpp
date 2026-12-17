#pragma GCC optimize("O3")
#define main initial_tributaries_program
#include "initial.cpp"
#undef main
int main(int argc,char**argv){
    if(argc!=2)return 2;
    std::ifstream f(argv[1]);const auto b=readBoard(f);
    std::array<std::vector<int>,7> times;
    unsigned long long fingerprint=0;
    for(int rep=0;rep<5;++rep){
        auto before=clock();auto d=distance_floor(b);auto middle=clock();
        auto c=choose(b,d);auto picked=clock();
        auto key=boundary_target(b,c);vector<Tape> tape;
        if(c.color>=0)tape=branch_tape(c,d);auto taped=clock();
        auto fallback=separate_legal_prefix(b,d,c,key);auto prepared=clock();
        auto finish=complete(b,d,key);auto end=clock();
        times[0].push_back((middle-before)*1000000LL/CLOCKS_PER_SEC);
        times[1].push_back((picked-middle)*1000000LL/CLOCKS_PER_SEC);
        times[2].push_back((taped-picked)*1000000LL/CLOCKS_PER_SEC);
        times[3].push_back((prepared-taped)*1000000LL/CLOCKS_PER_SEC);
        times[4].push_back((end-prepared)*1000000LL/CLOCKS_PER_SEC);
        times[5].push_back((prepared-before)*1000000LL/CLOCKS_PER_SEC);
        times[6].push_back((end-before)*1000000LL/CLOCKS_PER_SEC);
        fingerprint=fingerprint*293+unsigned(c.point+1)+tape.size()+fallback.seq.size()+finish.size();
    }
    int open=std::count(b.open.begin(),b.open.end(),1);
    cout<<"grid_sources,distance_us,select_us,tape_us,fallback_us,simple_suffix_us,preparation_us,full_fixture_us,fingerprint\n";
    cout<<open;
    for(auto v:times){sort(v.begin(),v.end());cout<<','<<v[2];}
    cout<<','<<fingerprint<<'\n';
}
