from pathlib import Path
p=Path("study.cpp")
s=p.read_text()
a='int main(){'
b='''vector<E> downstream(const Geometry& g,const Result& r){
    const int n=g.n,ps=int(r.x.size())/n;assert(ps*n==int(r.x.size()));
    vector<array<int,2>> integer;integer.reserve(r.x.size());
    for(auto x:r.x)integer.push_back({int(lround(x[0]*2000.f)),int(lround(x[1]*2000.f))});
    vector<E> all;
    for(int from=0;from<n;from+=17){
        const int after=min(n,from+17),n0=after-from;
        vector<float> w(n0*n0);
        for(int u=from;u<after;++u)for(int v=u+1;v<after;++v){
            float e=0;
            for(int i=0;i<ps;++i){
                const auto a=integer[i*n+u],b=integer[i*n+v];
                const int x=a[0]-b[0],y=a[1]-b[1];
                e+=__builtin_sqrtf(float(x*x+y*y));
            }
            w[(u-from)*n0+v-from]=w[(v-from)*n0+u-from]=e/ps;
        }
        vector<char> seen(n0);
        vector<float> key(n0,1e30f);key[0]=0;
        vector<int> parent(n0,-1);
        for(int k=0;k<n0;++k){
            int j=-1;
            for(int u=0;u<n0;++u)if(!seen[u]&&(j<0||key[u]<key[j]))j=u;
            seen[j]=1;
            if(parent[j]>=0){int a=from+j,b=from+parent[j];all.emplace_back(min(a,b),max(a,b));}
            for(int q=0;q<n0;++q)if(!seen[q]&&w[j*n0+q]<key[q])key[q]=w[j*n0+q],parent[q]=j;
        }
    }
    return all;
}
'''
assert s.count(a)==1
s=s.replace(a,b+a).replace('qa();constexpr int R=8,S=60,Nsc=16;','constexpr int R=8,S=60,Nsc=16;')
a='''            check_vec(v[0].x,v[j].x);
        }'''
b='''            check_vec(v[0].x,v[j].x);
            const auto t0=downstream(g,v[0]),t1=downstream(g,v[j]);
            assert(t0==t1);
        }'''
assert s.count(a)==1
s=s.replace(a,b)
Path('downstream.cpp').write_text(s)
