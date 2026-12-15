#define AHC054_SPLICE_STATS 0
#define main reused_main054
#include "candidate.cpp"
#undef main
int main(int argc,char**argv){
    int compare=0,accepted=0;long long ns[2]{},counter=0;
    for(int i=1;i<argc;++i){
        ifstream f(argv[i]);assert(f);auto x=cin.rdbuf(f.rdbuf());Problem p;p.read();cin.rdbuf(x);
        const auto end=Clock::now()+chrono::seconds(40);
        vector<vector<int>> alt;auto start=flat_trail(p,end,30,&alt);
        for(int rep=0;rep<2;++rep){
            const auto& rd=rep&&alt.size()>6?alt[rep*5]:start;
            vector<char> b(p.n*p.n);
            for(int v:rd)b[v]=1;
            fold54::fill_board(p,rd,b,2+i+rep,rep==0);assert(fold54::tree(p,b,rd.size()-1));
            vector<char> result[2];
            for(int j=0;j<2;++j){
                int arm=(i+j+rep)&1;splice54::st={};auto t=Clock::now();
                result[arm]=mature54::improve(p,b,end,arm);
                ns[arm]+=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-t).count();
                if(arm)counter+=splice54::st.stand;
            }
            assert(result[0]==result[1]);++compare;accepted+=result[0]!=b;
        }
    }
    cout<<compare<<" equal chosen layouts; "<<accepted<<" improved fictional incumbent; "<<counter
       <<" checked splice-free edits. Full "<<ns[0]/1e6<<" -> prefix "<<ns[1]/1e6<<" ms.\n";
}
