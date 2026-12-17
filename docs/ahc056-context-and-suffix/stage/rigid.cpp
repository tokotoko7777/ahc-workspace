#define CONTEXT56_EXTERNAL_MAIN
#include "engine.cpp"
#include "load_program.inc"
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    assert(argc==2);Problem p;p.read();
    const Program x=load_program(p,argv[1]);
    const auto t=context56::capture(p,x);assert(t.ok);
    for(int d=0;d<2;++d){
        context56::Model m(p,x,t,d);
        context56::Counts cc;
        context56::Closure a(m,cc);
        const int pressure=a.lower();
        int fullCols=0,rigidCols=0,allPairs=0,cheap=0,fail=0,ok=0;
        for(int c=0;c<m.cols;++c){
            if(a.load[c]!=m.palette)continue;
            ++fullCols;
            vector<int> root;
            for(int z=0;z<a.n;++z)if(a.par[z]==z&&a.at(z,c).dir>=0)root.push_back(z);
            assert(int(root.size())==m.palette);
            bool any=false;
            for(int i=0;i<int(root.size());++i)for(int j=0;j<i;++j){
                const int u=root[i],v=root[j];++allPairs;
                const auto su=a.at(u,c),sv=a.at(v,c);
                if(!context56::compatible(su,sv)){++cheap;continue;}
                assert(a.checkpoint()==0);
                if(a.unite(u,v)){++ok;any=true;}
                else ++fail;
                a.restore(0);
            }
            rigidCols+=!any;
        }
        cout<<(d?"state":"color")<<'\t'<<m.palette<<'\t'<<context56::static_lower(m)<<'\t'<<pressure
            <<'\t'<<fullCols<<'\t'<<rigidCols<<'\t'<<allPairs<<'\t'<<cheap<<'\t'<<fail<<'\t'<<ok<<'\n';
    }
}
