// Exact conditional coordinate law of the public official generator. At fixed
// original width, the unclipped end determines x+dx. Every x in the observed
// interval then has exactly one admissible dx, including clipped boxes.
struct PublicPanel {
    static constexpr int S=8;
    const Model& m;
    const std::vector<float>& w;
    std::vector<std::array<std::pair<int,int>,S>> xy;
    std::vector<std::array<uint16_t,S>> d;
    std::vector<unsigned char> seen;
    int trees=0,edges=0;
    static uint64_t hash(uint64_t x){
        x=(x^(x>>30))*0xbf58476d1ce4e5b9ULL;x=(x^(x>>27))*0x94d049bb133111ebULL;return x^(x>>31);
    }
    PublicPanel(const Model& a,const std::vector<float>& weights)
        :m(a),w(weights),xy(m.n),d(m.n*m.n),seen(m.n*m.n){
        for(int u=0;u<m.n;++u){
            const auto b=m.pos[u];
            std::array<int,S> a,c;
            std::iota(a.begin(),a.end(),0);std::iota(c.begin(),c.end(),0);
            for(int j=S;j>1;--j){
                std::swap(a[j-1],a[hash(1+uint64_t(u)*1981+j)%j]);
                std::swap(c[j-1],c[hash(2+uint64_t(u)*7349+j)%j]);
            }
            for(int i=0;i<S;++i){
                const auto x=hash(1+uint64_t(u)*1439+i),y=hash(2+uint64_t(u)*4337+i);
                // Randomized strata, same draws shared across all candidate groups.
                auto count=[](int lo,int hi,int i,uint64_t h){
                    const uint64_t j=(uint64_t(i)<<24)|(h&((1u<<24)-1));
                    return lo+int(uint64_t(hi-lo+1)*j/(uint64_t(S)<<24));
                };
                xy[u][i]={count(b.lx,b.rx,a[i],x),count(b.ly,b.ry,c[i],y)};
            }
        }
    }
    const auto& dist(int a,int b){
        if(a>b)std::swap(a,b);
        int i=a*m.n+b;
        if(!seen[i]){
            seen[i]=1;++edges;
            for(int s=0;s<S;++s){
                auto [x,y]=xy[a][s];auto [u,v]=xy[b][s];
                int dx=x-u,dy=y-v;
                d[i][s]=uint16_t(std::sqrt(double(dx*dx+dy*dy)));
            }
        }
        return d[i];
    }
    double small_group(const std::vector<int>& g){
        const int n=g.size();
        if(n<2)return 0;
        if(n>m.limit)return dense_mst(w,m.n,g);
        ++trees;
        if(n<=3){
            const auto& a=dist(g[0],g[1]);
            int sum=0;
            if(n==2){for(int x:a)sum+=x;}
            else{
                const auto& b=dist(g[0],g[2]);
                const auto& c=dist(g[1],g[2]);
                for(int i=0;i<S;++i)sum+=a[i]+b[i]+c[i]-std::max({a[i],b[i],c[i]});
            }
            return double(sum)/S;
        }
        assert(n<=15);
        const std::array<uint16_t,S>* weight[15*15]{};
        for(int i=0;i<n;++i)for(int j=0;j<i;++j)
            weight[i*15+j]=weight[j*15+i]=&dist(g[i],g[j]);
        int cost=0;
        for(int s=0;s<S;++s){
            int d[15];std::fill_n(d,n,50000);d[0]=0;
            unsigned mark=0;
            for(int j=0;j<n;++j){
                int at=-1;
                for(int k=0;k<n;++k)if(!(mark>>k&1)&&(at<0||d[k]<d[at]))at=k;
                cost+=d[at];mark|=1u<<at;
                for(int k=0;k<n;++k)if(!(mark>>k&1))d[k]=std::min(d[k],int((*weight[at*15+k])[s]));
            }
        }
        return double(cost)/S;
    }
    double expectation(const G& g){double s=0;for(auto& a:g)s+=small_group(a);return s;}
};
