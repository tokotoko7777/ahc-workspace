
from pathlib import Path
import sys
p=Path(__file__).resolve().parent
s=(p/(sys.argv[1] if len(sys.argv)>1 else 'cached.cpp')).read_text()
s='#ifndef A23_STEINER\n#define A23_STEINER 1\n#endif\n'+s
k='''            if(!off[root])for(int i=0;i<sz;++i)neighbors(q[i],[&](int w){'''
assert s.count(k)==1
x='''            // Join required work by the shortest gap into the already
            // connected work forest, not by independently shortest root paths.
            // Growth through closed cells is disallowed throughout this phase.
            // Geometry-only cleanup later extends to vertices with no jobs.
            if(A23_STEINER&&!off[root]&&(A23_STEINER!=2||(key&1))){
                int dist[400],pred[400],need[400],nNeed=0;
                fill_n(dist,n,401);fill_n(pred,n,-1);
                for(int v=0;v<n;++v)if(v!=root&&((a&&(*a)[v])||(b&&(*b)[v])))need[nNeed++]=v;
                int work[400],pending=1;
                work[0]=root;dist[root]=0;
                auto propagate=[&](int count){
                    for(int i=0;i<count;++i){
                        const int u=work[i],next=dist[u]+1;
                        neighbors(u,[&](int v){
                            if(!off[v]&&next<dist[v]){
                                assert(count<n);dist[v]=next;pred[v]=u;work[count++]=v;
                            }
                        });
                    }
                };
                propagate(pending);
                for(int round=0;round<nNeed;++round){
                    int v=-1;// Previous paths can already have added later required vertices.
                    for(int j=0;j<nNeed;++j)if(par[need[j]]<0&&dist[need[j]]<=400)
                        if(v<0||dist[need[j]]<dist[v])v=need[j];
                    if(v<0)break;
                    int route[400],nr=0;
                    for(int w=v;par[w]<0&&w!=root;w=pred[w]){
                        assert(w>=0&&pred[w]>=0&&nr<n);
                        route[nr++]=w;
                    }
                    int count=0;
                    for(int i=nr-1;i>=0;--i){
                        int w=route[i];assert(dist[w]>0);
                        par[w]=pred[w];q[sz++]=w;dist[w]=0;
                        work[count++]=w;
                    }
                    propagate(count);
                }
            }
'''
s=s.replace(k,x+k)
(p/(sys.argv[2] if len(sys.argv)>2 else 'steiner.cpp')).write_text(s)
