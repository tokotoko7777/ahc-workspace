from pathlib import Path
import sys
src=Path(sys.argv[1]); result=Path(sys.argv[2]); s=src.read_text()
l=s.index('''        int ds[MAXV],group[MAXV];''',s.index('namespace ghost17'))
r=s.index('''        state.resize(g.d*roots.count);''',l)
s=s[:l]+'''        auto morton=[&](int u){
            const auto [x,y]=xy[u];
            unsigned z=0;
            for(int b=0;b<10;++b)z|=((x>>b)&1u)<<(2*b),z|=((y>>b)&1u)<<(2*b+1);
            return z;
        };
        std::vector<std::pair<unsigned,int>> free;
        for(int u=0;u<n;++u)if(!train.taken[u])free.emplace_back(morton(u),u);
        std::sort(free.begin(),free.end());
        const int size=free.size(),cap=std::min(size,CAP);
        if(cap<2)return false;
        SearchRng rng{0x4161138a3db43de5ULL};
        for(int j=0;j<cap;++j){
            int L=j*size/cap,R=(j+1)*size/cap;
            int k=L+rng.next()%(R-L);
            roots.add(free[k].second);
            roots.weight[j]=(j+1)*n/cap-j*n/cap;
        }
'''+s[r:]
result.write_text(s)
