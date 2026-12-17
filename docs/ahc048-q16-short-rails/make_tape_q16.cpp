#pragma GCC optimize("O3")
#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

using P=std::array<int,3>;
using I=std::int64_t;
constexpr int q=16;

void require(bool x,const char* msg){if(!x)throw std::runtime_error(msg);}
int coord(const std::string& s){
    // Read non-negative decimal input as exact 10^5-scaled integer.
    auto a=s.find('.');
    auto head=s.substr(0,a);
    auto tail=a==std::string::npos?std::string{}:s.substr(a+1);
    auto digits=[](const std::string& x){return x.find_first_not_of("0123456789")==std::string::npos;};
    require(!head.empty()&&digits(head)&&digits(tail)&&tail.size()<=5,"decimal");
    while(tail.size()<5)tail.push_back('0');
    int v=std::stoi(head)*100000+std::stoi(tail);
    require(0<=v&&v<=100000,"color");
    return v;
}
struct Recipe {
    P p{};
    std::array<int,6> terms{}; // (color,w) pairs, sorted by color; unused zero
    int n=0;
};
bool secondary(const Recipe&a,const Recipe&b){
    if(a.n!=b.n)return a.n<b.n;
    return a.terms<b.terms;
}
struct Node {
    int l=0,r=0,left=-1,right=-1;
    P mn{},mx{};
};
struct KD {
    std::vector<Recipe> d;
    std::vector<Node> node;
    int root;
    std::size_t mesh=0;
    explicit KD(const std::vector<P>& raw) {
        int k=raw.size();
        auto add=[&](std::initializer_list<std::pair<int,int>> ts){
            Recipe r; int k=0,sum=0;
            for(auto [c,a]:ts){
                r.terms[k++]=c;r.terms[k++]=a;sum+=a;
                for(int j=0;j<3;++j)r.p[j]+=a*raw[c][j];
            }
            r.n=k/2;require(sum==q,"code");d.push_back(r);
        };
        d.reserve(180000);
        for(int i=0;i<k;++i)add({{i,q}});
        for(int i=0;i<k;++i)for(int j=i+1;j<k;++j)
            for(int a=1;a<q;++a)add({{i,a},{j,q-a}});
        for(int i=0;i<k;++i)for(int j=i+1;j<k;++j)for(int z=j+1;z<k;++z)
            for(int a=1;a+1<q;++a)for(int b=1;a+b<q;++b)add({{i,a},{j,b},{z,q-a-b}});
        mesh=d.size();
        std::sort(d.begin(),d.end(),[](const Recipe& a,const Recipe& b){
            return a.p!=b.p?a.p<b.p:secondary(a,b);
        });
        d.erase(std::unique(d.begin(),d.end(),[](const Recipe& a,const Recipe& b){return a.p==b.p;}),d.end());
        node.reserve(d.size());
        root=build(0,d.size());
    }
    int build(int l,int r){
        require(r>l,"empty");
        Node n{l,r,-1,-1,d[l].p,d[l].p};
        for(int x=l+1;x<r;++x)for(int j=0;j<3;++j){
            n.mn[j]=std::min(n.mn[j],d[x].p[j]);n.mx[j]=std::max(n.mx[j],d[x].p[j]);
        }
        int id=node.size();node.push_back(n);
        if(r-l<=24)return id;
        int axis=0;
        for(int j=1;j<3;++j)if(n.mx[j]-n.mn[j]>n.mx[axis]-n.mn[axis])axis=j;
        int mid=l+(r-l)/2;
        std::nth_element(d.begin()+l,d.begin()+mid,d.begin()+r,[&](const Recipe& a,const Recipe& b){
            if(a.p[axis]!=b.p[axis])return a.p[axis]<b.p[axis];
            return a.p<b.p;
        });
        int a=build(l,mid),b=build(mid,r);
        node[id].left=a;node[id].right=b;return id;
    }
    static I key(const P& a,const P& b){
        I s=0;for(int j=0;j<3;++j){I z=a[j]-b[j];s+=z*z;}return s;
    }
    I box(int id,const P& a)const{
        const Node& b=node[id]; I s=0;
        for(int j=0;j<3;++j){I z=a[j]-std::clamp(a[j],b.mn[j],b.mx[j]);s+=z*z;}return s;
    }
    void update(int i,int& best,I& dist,const P& x)const{
        I w=key(x,d[i].p);
        if(w<dist||(w==dist&&(best<0||secondary(d[i],d[best]))))dist=w,best=i;
    }
    void search(int id,I lower,const P& x,int& best,I& dist)const{
        if(lower>dist)return; // equality CAN improve the deterministic tie
        const Node& n=node[id];
        if(n.left<0){for(int i=n.l;i<n.r;++i)update(i,best,dist,x);return;}
        int a=n.left,b=n.right;
        I aa=box(a,x),bb=box(b,x);
        if(aa>bb)std::swap(aa,bb),std::swap(a,b);
        search(a,aa,x,best,dist);search(b,bb,x,best,dist);
    }
    const Recipe& choose(const P& x)const{
        int best=-1;I w=std::numeric_limits<I>::max();
        search(root,box(root,x),x,best,w);require(best>=0,"search");
        return d[best];
    }
    void check(const P& x,const Recipe& r)const{
        int best=-1;I w=std::numeric_limits<I>::max();
        for(int i=0;i<int(d.size());++i)update(i,best,w,x);
        require(d[best].p==r.p&&d[best].n==r.n&&d[best].terms==r.terms,"KD versus scan");
    }
};
int unit(){
    // Analytic q16 shapes; no H=1000 calls and no generated inputs.
    std::vector<P> tube={
        P{0,0,0},P{16000,0,0},P{0,16000,0},P{0,0,16000},
        P{12000,12000,12000},P{0,0,0}
    };
    KD kd(tube);
    require(kd.mesh==2331,"all support<=3 mesh at K=6");
    for(unsigned t=0;t<48;++t){
        P z{int((4001u*t)%16001),int((8783u*t)%17000),int((6661u*t)%15727)};
        for(int& a:z)a*=q;
        const Recipe& a=kd.choose(z);kd.check(z,a);
        require(a.n>=1&&a.n<=3,"support");
    }
    P zero{0,0,0};const auto& a=kd.choose(zero);
    require(a.n==1&&a.terms[0]==0&&a.terms[1]==16,"pure tie");
    P z{3*16000,5*16000,0};const auto& b=kd.choose(z);
    require(KD::key(z,b.p)==0,"exact three-tube example");
    std::cout<<"{\"K\":6,\"q\":16,\"points\":2331,\"brute_queries\":48,\"pure_tie\":true,\"exact_3_tube\":true}\n";
    return 0;
}

int main(int argc,char** argv){
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    if(argc==2&&std::string(argv[1])=="--unit")return unit();
    int checks=0;
    if(argc==3&&std::string(argv[1])=="--check-first")checks=std::stoi(argv[2]);
    else require(argc==1,"usage: make_tape_q16 [--check-first N | --unit]");
    require(0<=checks&&checks<=1000,"checks");
    int n,k,h,T,D;
    require(bool(std::cin>>n>>k>>h>>T>>D),"header");
    require(n==20&&6<=k&&k<=20&&h==1000&&6000<T&&T<=64000&&10<=D&&D<=10000,"scope");
    auto poses=[&]{
        P p;std::string v;
        for(int& x:p){require(bool(std::cin>>v),"colors");x=coord(v);}
        return p;
    };
    std::vector<P> c(k);for(P& p:c)p=poses();
    KD kd(c);
    std::cout<<q<<' '<<k<<' '<<h<<' '<<T<<' '<<D<<'\n';
    for(int t=0;t<h;++t){
        P p=poses();for(int& x:p)x*=q;
        auto& r=kd.choose(p);
        if(t<checks)kd.check(p,r);
        if(r.n==1)std::cout<<"P "<<r.terms[0]<<'\n';
        else{
            std::array<int,20> w{};
            for(int i=0;i<r.n;++i)w[r.terms[2*i]]=r.terms[2*i+1];
            std::cout<<"M";
            for(int i=0;i<k;++i)std::cout<<' '<<w[i];
            std::cout<<'\n';
        }
    }
    std::string more;require(!(std::cin>>more),"extra input");
    std::cerr<<"mesh="<<kd.mesh<<" unique="<<kd.d.size()<<" brute_checks="<<checks<<'\n';
}
