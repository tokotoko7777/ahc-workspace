#pragma GCC optimize("O3")
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

constexpr int N=20, CELLS=N*N, NC=20;
using Mass=std::array<int,NC>;
using Color=std::array<int,3>;

void check(bool b,const char* s){if(!b)throw std::runtime_error(s);}
int decimal(const std::string& s){
    auto p=s.find('.');
    auto big=s.substr(0,p);
    auto small=(p==std::string::npos?std::string{}:s.substr(p+1));
    check(!big.empty()&&small.size()<=5&&big.find_first_not_of("0123456789")==std::string::npos&&
          small.find_first_not_of("0123456789")==std::string::npos,"decimal");
    while(small.size()<5)small.push_back('0');
    int v=std::stoi(big)*100000+std::stoi(small);
    check(0<=v&&v<=100000,"color");
    return v;
}
int node(int i,int j){
    check(0<=i&&i<N&&0<=j&&j<N,"coord");
    return i*N+j;
}
struct State {
    std::array<std::array<int,4>,CELLS> nei{};
    std::array<std::array<bool,4>,CELLS> open{};
    struct C {
        std::array<int,CELLS> id{},size{},head{},link{};
        int n=0;
    } now,next;
    std::array<Mass,CELLS> paint{},np{};
    std::array<int,CELLS> vol{},nv{};
    int q,k;
    State(int q_,int k_):q(q_),k(k_){
        for(int i=0;i<N;++i)for(int j=0;j<N;++j){
            const int a=i*N+j;
            nei[a]={j+1<N?a+1:-1,i+1<N?a+N:-1,j>0?a-1:-1,i>0?a-N:-1};
        }
    }
    int dir(int a,int b){
        for(int d=0;d<4;++d)if(nei[a][d]==b)return d;
        throw std::runtime_error("wall adjacency");
    }
    void put(int a,int b,bool val){
        int d=dir(a,b);
        open[a][d]=open[b][(d+2)%4]=val;
    }
    void components(C& c){
        c.id.fill(-1);c.n=0;
        std::array<int,CELLS> que{};
        for(int a=0;a<CELLS;++a)if(c.id[a]<0){
            int tail=1;que[0]=a;int z=c.n++;c.id[a]=z;
            for(int head=0;head<tail;++head){
                int u=que[head];
                for(int d=0;d<4;++d)if(open[u][d]){
                    int v=nei[u][d];
                    if(c.id[v]<0)c.id[v]=z,que[tail++]=v;
                }
            }
            c.size[z]=tail;c.head[z]=a;
            for(int j=0;j<tail;++j)c.link[que[j]]=j+1<tail?que[j+1]:-1;
        }
    }
    void wall(int a,int b){
        bool newopen=!open[a][dir(a,b)];
        put(a,b,newopen);components(next);
        for(int i=0;i<next.n;++i)np[i].fill(0),nv[i]=0;
        std::array<int,CELLS> seen{},hit{},list;
        seen.fill(-1);
        for(int u=0;u<now.n;++u)if(vol[u]){
            int m=0;
            for(int j=now.head[u];j>=0;j=now.link[j]){
                int v=next.id[j];
                if(seen[v]!=u)seen[v]=u,list[m++]=v,hit[v]=0;
                ++hit[v];
            }
            for(int i=0;i<m;++i){
                const int v=list[i],h=hit[v],n=now.size[u];
                for(int c=0;c<k;++c)if(paint[u][c]){
                    int a=paint[u][c]*h;
                    check(a%n==0,"noninteger moment in exact q unit split");
                    int g=a/n;
                    np[v][c]+=g;nv[v]+=g;
                }
            }
        }
        for(int i=0;i<next.n;++i)check(nv[i]<=next.size[i]*q,"capacity after toggle");
        std::swap(now,next);std::swap(paint,np);std::swap(vol,nv);
    }
};

int main(int argc,char** argv){
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    check(argc==4,"usage: replay INPUT TAPE OUTPUT");
    std::ifstream in(argv[1]),tape(argv[2]),out(argv[3]);check(in&&tape&&out,"open");
    int n,k,h,T,D,q,k2,h2,T2,D2;
    check(bool(in>>n>>k>>h>>T>>D),"input header");
    check(bool(tape>>q>>k2>>h2>>T2>>D2)&&k==k2&&h==h2&&T==T2&&D==D2,"tape header");
    check(n==N&&1<=k&&k<=NC&&1<=h&&h<=1000&&1<=q&&q<=400,"scope");
    std::vector<Color> color(k),target(h);
    for(auto* vec:{&color,&target})for(auto& a:*vec)for(int&x:a){
        std::string v;check(bool(in>>v),"input coordinates");x=decimal(v);
    }
    std::vector<Mass> recipe(h);
    for(Mass& r:recipe){
        char kind;check(bool(tape>>kind),"step tag");
        if(kind=='P'){
            int c;check(bool(tape>>c)&&0<=c&&c<k,"pure");r[c]=q;
        }else{
            check(kind=='M',"mix");int s=0;
            for(int c=0;c<k;++c){check(bool(tape>>r[c])&&0<=r[c]&&r[c]<=q,"qty");s+=r[c];}
            check(s==q,"mix volume");
        }
    }
    std::string extra;check(!(tape>>extra),"extra tape");
    State s(q,k);
    for(bool side:{false,true})for(int i=0;i<N-int(side);++i)for(int j=0;j<N-int(!side);++j){
        int w;check(bool(out>>w)&&(w==0||w==1),"wall bin");
        s.put(node(i,j),node(i+side,j+!side),w==0);
    }
    s.components(s.now);
    int ops=0,del=0,adds=0;
    long double err=0;
    for(int typ;out>>typ;){
        int i,j;check(bool(out>>i>>j),"operation");
        const int a=node(i,j),b=s.now.id[a];
        ++ops;check(ops<=T,"T");
        if(typ==1){
            int c;check(bool(out>>c)&&0<=c&&c<k,"tube");
            ++adds;s.paint[b][c]+=q;s.vol[b]+=q;
            check(s.vol[b]<=q*s.now.size[b],"injection would overflow");
        }else if(typ==2){
            check(del<h&&s.vol[b]==q&&s.paint[b]==recipe[del],"exact tape delivery");
            long long ds=0;
            for(int i=0;i<3;++i){
                long long v=-1LL*q*target[del][i];
                for(int c=0;c<k;++c)v+=1LL*s.paint[b][c]*color[c][i];
                ds+=v*v;
            }
            err+=std::sqrt(static_cast<long double>(ds))/(100000.L*q);
            ++del;s.paint[b].fill(0);s.vol[b]=0;
        }else if(typ==4){
            int y,x;check(bool(out>>y>>x),"wall op");
            s.wall(a,node(y,x));
        }else throw std::runtime_error("unapproved output operation");
    }
    check(out.eof(),"trailing output");
    check(del==h,"delivery count");
    int rem=0;for(int i=0;i<s.now.n;++i)rem+=s.vol[i];
    check(rem==q*(adds-h),"mass accounting");
    long long score=1+1LL*D*(adds-h)+std::llround(10000.L*err);
    std::cout<<"{\"V\":"<<adds<<",\"H\":"<<del<<",\"O\":"<<ops<<",\"ending_q_units\":"<<rem
             <<",\"score_math_estimate\":"<<score<<",\"error_sum\":"<<std::setprecision(20)<<err<<"}\n";
}
