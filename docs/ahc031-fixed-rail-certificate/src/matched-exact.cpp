#pragma GCC optimize("O3")
#define main certificate_diagnostic_main
#include "diagnostic.cpp"
#undef main
namespace match31 {
using namespace fs31;
struct Mask{unsigned bits;int n0,n1,minimum;};
struct Tape{
    Job j;V id,want,award[2];int degree,old;vector<Mask> candidate;
};
Tape pack(const Solver& s,const View&v,const Job&j,long long& masks){
    const auto&a=j.a;const auto&b=j.b;
    const int d=j.day,H=a.h;
    Tape t{j,{}, {},{},(d>0)+(d+1<s.d),j.old_penalty,{}};
    t.id=a.ids;t.id.insert(t.id.end(),b.ids.begin(),b.ids.end());
    sort(t.id.begin(),t.id.end(),[&](int x,int y){
        const auto l=v.boxes[d][x],r=v.boxes[d][y];
        return pair{l.a+l.c,x}<pair{r.a+r.c,y};
    });
    t.want=rails31::values(s.area[d],t.id);
    int idx=0;
    for(auto r:{&a,&b}){
        auto& w=t.award[idx++];
        w.assign(H+1,0);
        for(int h:{d-1,d+1})if(0<=h&&h<s.d)for(auto e:v.walls[h][0])
            if(r->y<e.c&&e.c<r->y+H)
                w[e.c-r->y]+=2*max(0,min(r->r,e.r)-max(r->x,e.l));
        t.old+=t.degree*r->w()*int(r->cuts.size());
        for(int y:r->cuts)t.old-=w[y];
    }
    rail_subset::Strip f(t.want,a.w()),g(t.want,b.w());
    const unsigned all=(1u<<t.id.size())-1;
    for(unsigned mask=1;mask<all;++mask){
        int n0=popcount(mask),n1=popcount(all^mask);
        if(n0>H||n1>H)continue;
        ++masks;
        int pen=100*(f.loss(mask,H)+g.loss(all^mask,H));
        if(pen<j.old_penalty)t.candidate.push_back({mask,n0,n1,pen});
    }
    // Same order across both exact arms; no data-dependent reseeding.
    sort(t.candidate.begin(),t.candidate.end(),[](auto a,auto b){
        return tie(a.minimum,a.bits)<tie(b.minimum,b.bits);
    });
    return t;
}
struct Eval {
    Sol output;
    long long gains=0,tested=0,skipped=0,fits=0,cells=0,change=0,us=0;
};
Eval choose(const Solver& s,const Sol& input,const vector<Tape>& a,bool prune){
    auto start=clock();
    vector<Replace> best(s.d);
    Eval ans{input};
    for(const auto&t:a)if(!t.candidate.empty()){
        const auto& j=t.j;
        const int d=j.day,H=j.a.h,L=j.a.w(),R=j.b.w();
        optional<fe::CreditLimit> u,z;
        if(prune){u.emplace(t.award[0]);z.emplace(t.award[1]);}
        for(const auto&p:t.candidate){
            ++ans.tested;
            if(prune&&fe::cost(p.minimum,t.degree,L,p.n0-1,*u,R,p.n1-1,*z)
                        .excludes_strict_win(t.old-best[d].gain)){
                ++ans.skipped;continue;
            }
            V ids[2],w[2],cuts[2];
            for(int i=0;i<int(t.id.size());++i){
                int side=!(p.bits>>i&1u);
                ids[side].push_back(t.id[i]);w[side].push_back(t.want[i]);
            }
            int cost=0,area=0,k=0;
            for(int wd:{L,R}){
                auto [one,c]=rails31::exact(w[k],wd,H,t.award[k],t.degree);
                ++ans.fits;
                long long n=w[k].size();
                if(n>1)ans.cells+=n*H-n*(n-1)/2;
                cost+=one;area+=rails31::penalty(w[k],c,wd,H);cuts[k++]=std::move(c);
            }
            const int gain=t.old-cost;
            if(area>j.old_penalty||gain<=best[d].gain)continue;
            Replace r{j.dir,d,gain,{}};
            for(int side=0;side<2;++side){
                auto* rail=side?&j.b:&j.a;
                int y=0;
                for(int q=0;q<int(ids[side].size());++q){
                    int e=q<int(cuts[side].size())?cuts[side][q]:H;
                    Box b{rail->y+y,rail->x,rail->y+e,rail->r};
                    if(j.dir){swap(b.a,b.b);swap(b.c,b.d);}
                    r.output.emplace_back(ids[side][q],b);
                    y=e;
                }
            }
            best[d]=std::move(r);
        }
    }
    long long g[2]={};
    for(int d=0;d<s.d;++d)g[d%2]+=best[d].gain;
    int parity=g[1]>g[0];ans.gains=g[parity];
    for(int d=parity;d<s.d;d+=2)if(best[d].gain){
        ++ans.change;
        const auto before=railspatch31::score_day(s,d,ans.output[d]);
        for(auto [id,b]:best[d].output)ans.output[d][id]=b;
        assert(railspatch31::score_day(s,d,ans.output[d])<=before);
    }
    ans.us=(clock()-start)*1000000LL/CLOCKS_PER_SEC;
    return ans;
}
vector<int> bytes(const Sol& b){
    vector<int> ans;
    for(auto&v:b)for(auto[a,b,c,d]:v)for(int x:{a,b,c,d})ans.push_back(x);
    return ans;
}
}
int main(int argc,char**argv){
    using namespace match31;
    ios::sync_with_stdio(false);cin.tie(nullptr);
    if(argc!=4)return 1;
    ifstream f(argv[1]),g(argv[2]);
    Solver s;f>>s.w>>s.d>>s.n;assert(s.w==1000&&s.d>=5&&s.n>=5);
    s.area.assign(s.d,V(s.n));
    Sol old(s.d,vector<Box>(s.n));
    for(auto&x:s.area)for(int&y:x)f>>y;
    for(auto&d:old)for(auto&[a,b,c,e]:d)g>>a>>b>>c>>e;
    assert(f&&g);
    const auto initial=railpath31::score(s,old);
    auto start=clock();
    array<View,2> vv{View{old,{}},View{old,{}}};
    railspatch31::transpose(vv[1].boxes);
    for(auto& v:vv)for(const auto& b:v.boxes)v.walls.push_back(templates31::walls(b,s.w,s.w));
    auto work=jobs(s,vv);const int avail=work.size();
    work.resize(min(32,avail));
    vector<Tape> tape;long long masks=0;
    for(const auto&j:work)tape.push_back(pack(s,vv[j.dir],j,masks));
    auto common=(clock()-start)*1000000LL/CLOCKS_PER_SEC;
    array<Eval,2> result;
    array<V,2> times;
    for(int r=0;r<6;++r)for(int h=0;h<2;++h){
        int z=h^(r%2);
        auto a=choose(s,old,tape,z);
        times[z].push_back(a.us);
        if(r)assert(bytes(a.output)==bytes(result[z].output));
        result[z]=std::move(a);
    }
    assert(bytes(result[0].output)==bytes(result[1].output));
    assert(result[0].tested==result[1].tested);
    const auto final=railpath31::score(s,result[0].output);
    for(auto& a:result)assert(a.gains==initial-final);
    ofstream out(argv[3]);
    for(auto& row:result[0].output)for(auto [a,b,c,d]:row)out<<a<<' '<<b<<' '<<c<<' '<<d<<'\n';
    std::cout<<initial<<','<<final<<','<<avail<<','<<work.size()<<','<<masks<<','<<result[0].tested<<','
        <<result[1].skipped<<','<<result[0].fits<<','<<result[1].fits<<','<<result[0].cells<<','<<result[1].cells<<','
        <<result[0].change<<','<<common;
    for(auto v:times){sort(v.begin(),v.end());std::cout<<','<<(v[2]+v[3])/2;}
    std::cout<<'\n';
}
