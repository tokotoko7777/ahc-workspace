from pathlib import Path
s=Path('grid-score-gather.cpp').read_text()
p=Path('grid-score-pointer.cpp').read_text()
b=p.index('    double score_only(');e=p.index('    auto transitions()',b)
old=p[b:e].replace('double score_only(', 'double score_pointer(').replace('    double score_pointer(', '    __attribute__((noinline)) double score_pointer(')
s=s.replace('    double score_only(', '    __attribute__((noinline)) double score_only(',1)
i=s.index('    auto transitions()')
s=s[:i]+old+s[i:]
s=s[:s.index('int main()')]+'''
int main(int argc,char** argv) {
    if(argc!=2) return 2;
    Maze m;
    if(!m.read()) return 1;
    std::string input;std::cin>>input;
    if(input.size()!=200) return 2;
    std::vector<int> original;
    for(char c:input) {
        const auto* at=std::find(Maze::labels,Maze::labels+4,c);
        if(at==Maze::labels+4) return 2;
        original.push_back(int(at-Maze::labels));
    }
    std::vector<std::vector<int>> batch(384,original);
    std::mt19937 rng(47265);
    for(int i=1;i<(int)batch.size();++i) {
        const int pivot=rng()%180;
        for(int j=pivot;j<pivot+1+i%18;++j) batch[i][j]=rng()%4;
    }
    std::vector<double> score[2];
    for(auto& a:score) a.resize(batch.size());
    double ms[2]{};
    using Clock=std::chrono::steady_clock;
    const int first=std::atoi(argv[1])&1;
    for(int rep=0;rep<4;++rep) {
        int arm=first^(rep&1);
        const auto begin=Clock::now();
        for(size_t i=0;i<batch.size();++i) score[arm][i]=arm?m.score_only(batch[i]):m.score_pointer(batch[i]);
        ms[arm]+=std::chrono::duration<double,std::milli>(Clock::now()-begin).count();
    }
    if(score[0]!=score[1]) return 3;
    std::cout<<ms[0]<<' '<<ms[1]<<' '<<batch.size()<<'\\n';
}
'''
Path('grid-score-gather-kernel.cpp').write_text(s)
