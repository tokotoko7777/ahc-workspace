#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;
constexpr int HAND=4, INV=25, INFT=1000000000;
const string ops="FRLPS"; // A fixed P has only FRL, never S or M.

struct World{
    int n=0,m=0,T=0,V=0;
    vector<array<int,3>> nav;
    bool read(istream& in){
        if(!(in>>n>>m>>T))return false;
        assert(2<=n&&n<=20&&m>=0);
        V=4*n*n;
        vector<string> v(n),h(n-1);
        for(auto& s:v)in>>s;
        for(auto& s:h)in>>s;
        nav.resize(V);
        for(int u=0;u<n*n;++u){
            int y=u/n,x=u%n;
            int dst[4]={x+1<n&&v[y][x]=='0'?u+1:u,y+1<n&&h[y][x]=='0'?u+n:u,
                        x&&v[y][x-1]=='0'?u-1:u,y&&h[y-1][x]=='0'?u-n:u};
            for(int d=0;d<4;++d)
                nav[4*u+d]={4*dst[d]+d,4*u+((d+1)&3),4*u+((d+3)&3)};
        }
        int x;
        for(int i=0;i<4*m;++i)if(!(in>>x))return false;
        return true;
    }
};
struct Window{
    int start=0,end=0;
    array<int,4> cell{}; // A origin, B origin, A basket, B basket.
    int buttons=0,expanded=0;
    string word;
    bool read(istream& in){
        if(!(in>>start>>end))return false;
        for(int& x:cell)in>>x;
        if(!(in>>buttons>>expanded>>word))return false;
        if(word=="-")word.clear();
        return true;
    }
};
constexpr int encode(int a,int b){return a*5+b;}
constexpr int initial=encode(0,1), goal=encode(2,3);
struct Cost{int keys=-1,expanded=-1;string cmd;};
struct Result{
    Cost val;
    int visited=0,transitions=0,dominated=0,frontier_max=0;
};

struct Fixed{
    const World& w;
    const Window& q;
    array<int,INV> via{};
    vector<int> at,move_bound;
    vector<array<int,4>> target;
    Fixed(const World& world,const Window& window):w(world),q(window),at(w.n*w.n,-1),
         move_bound(w.V,INFT),target(w.V){
        assert(0<=q.start&&q.start<w.V&&0<=q.end&&q.end<w.V);
        assert(0<=q.buttons&&q.buttons<=w.T&&0<=q.expanded&&q.expanded<=w.T);
        for(int s=0;s<4;++s){
            const int a=q.cell[s];
            assert(a>=0&&a<w.n*w.n&&at[a]<0);at[a]=s;
        }
        vector<vector<int>> rev(w.V);
        for(int v=0;v<w.V;++v){
            int p=v;
            for(char c:q.word){
                int a=c=='F'?0:c=='R'?1:c=='L'?2:-1;
                assert(a>=0);p=w.nav[p][a];
            }
            target[v]={w.nav[v][0],w.nav[v][1],w.nav[v][2],p};
            for(int a:target[v])if(a!=v)rev[a].push_back(v);
        }
        vector<int> todo{q.end};move_bound[q.end]=0;
        for(size_t i=0;i<todo.size();++i)for(int u:rev[todo[i]])if(move_bound[u]==INFT){
            move_bound[u]=move_bound[todo[i]]+1;todo.push_back(u);
        }
    }
};
struct Exchange{
    array<array<int8_t,4>,INV> next{};
    array<int,INV> remaining{};
    explicit Exchange(int first){ // first -1 unrestricted; otherwise exact direction A-first or B-first.
        vector<vector<int>> rev(INV);
        for(auto& r:next)r.fill(-1);
        for(int i=0;i<INV;++i){
            const int A=i/5,B=i%5;
            if(A==B)continue;
            array<int,2> xy{A,B};
            int hold=A==HAND?0:B==HAND?1:-1;
            for(int s=0;s<4;++s){
                int floor=A==s?0:B==s?1:-1;
                if(hold<0&&floor<0)continue;
                if(first>=0){
                    if(hold>=0){
                        if(floor>=0||s!=2+hold)continue;
                    }else{
                        if(floor!=s)continue;                 // Not at that ball's original pickup.
                        if(floor!=first&&xy[first]!=2+first)continue;
                    }
                }
                auto tmp=xy;
                if(floor>=0)tmp[floor]=HAND;
                if(hold>=0)tmp[hold]=s;
                const int j=encode(tmp[0],tmp[1]);
                assert(j!=i);
                next[i][s]=int8_t(j);rev[j].push_back(i);
            }
        }
        remaining.fill(INFT);remaining[goal]=0;
        vector<int> todo{goal};
        for(size_t i=0;i<todo.size();++i)for(int z:rev[todo[i]])if(remaining[z]==INFT){
            remaining[z]=remaining[todo[i]]+1;todo.push_back(z);
        }
    }
};

Result solve(const Fixed& f,int mode){
    const auto& w=f.w;const auto& q=f.q;
    Exchange x(mode);
    const int nstate=INV*w.V;
    const int start=q.start*INV+initial, end=q.end*INV+goal;
    Result out;
    if(f.move_bound[q.start]+x.remaining[initial]>q.buttons)return out;
    vector<int> best(nstate,INFT),now{start},lp,layer(nstate,INFT);
    vector<int> prev((size_t(q.buttons)+1)*nstate,-1);
    best[start]=0;
    for(int k=1;k<=q.buttons && !now.empty();++k){
        lp.clear();
        for(int v:now){
            ++out.visited;
            int pos=v/INV,a=v%INV;
            int b=best[v];
            if(k-1+f.move_bound[pos]+x.remaining[a]>q.buttons)continue;
            auto try_edge=[&](int p2,int a2,int op,int eu){
                ++out.transitions;
                const int state=p2*INV+a2;
                const int ex=b+eu;
                if(ex>q.expanded||k+f.move_bound[p2]+x.remaining[a2]>q.buttons)return;
                if(ex>=best[state]||ex>=layer[state]){++out.dominated;return;}
                if(layer[state]==INFT)lp.push_back(state);
                layer[state]=ex;prev[size_t(k)*nstate+state]=v*8+op;
            };
            for(int i=0;i<4;++i){
                int p2=f.target[pos][i];if(p2==pos)continue;
                try_edge(p2,a,i,i==3?int(q.word.size()):1);
            }
            int s=f.at[pos/4];
            if(s>=0&&x.next[a][s]>=0)try_edge(pos,x.next[a][s],4,1);
        }
        out.frontier_max=max(out.frontier_max,int(lp.size()));
        if(layer[end]<INFT){
            string path;int v=end;
            for(int j=k;j>0;--j){
                int s=prev[size_t(j)*nstate+v];assert(s>=0);
                path.push_back(ops[s&7]);v=s>>3;
            }
            assert(v==start);reverse(path.begin(),path.end());
            out.val={k,layer[end],move(path)};return out;
        }
        for(int z:lp){best[z]=layer[z];layer[z]=INFT;}
        now.swap(lp);
    }
    return out;
}
void row(const Result& r){
    cout<<"{\"keys\":"<<r.val.keys<<",\"expanded\":"<<r.val.expanded
        <<",\"visited\":"<<r.visited<<",\"transitions\":"<<r.transitions<<",\"dominated\":"<<r.dominated
        <<",\"frontier_max\":"<<r.frontier_max<<",\"cmd\":\""<<r.val.cmd<<"\"}";
}

void unit(){
    World w;
    string txt="10 0 100\n";
    for(int i=0;i<10;++i)txt+="000000000\n";
    for(int i=0;i<9;++i)txt+="0000000000\n";
    istringstream in(txt);assert(w.read(in));
    Window a{0,36,{0,6,9,3},29,29,""};
    auto ra=solve(Fixed(w,a),0), rb=solve(Fixed(w,a),1), rs=solve(Fixed(w,a),-1);
    assert(ra.val.keys==29&&rb.val.keys==29&&rs.val.keys==24);
    a.expanded=24;
    assert(solve(Fixed(w,a),0).val.keys==-1&&solve(Fixed(w,a),1).val.keys==-1&&solve(Fixed(w,a),-1).val.keys==24);
    a.buttons=23;
    assert(solve(Fixed(w,a),-1).val.keys==-1);
    cout<<"{\"direct\":[";
    row(ra);cout<<',';row(rb);
    cout<<"],\"swap\":";row(rs);cout<<"}\n";
}
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    if(argc==2&&string(argv[1])=="unit"){unit();return 0;}
    if(argc!=1)return 1;
    World w;if(!w.read(cin))return 2;
    int z;if(!(cin>>z)||z<0)return 2;
    for(int i=0;i<z;++i){
        Window q;if(!q.read(cin))return 2;
        Fixed f(w,q);
        auto a=solve(f,0),b=solve(f,1),all=solve(f,-1);
        for(const auto& r:{&a,&b})if(r->val.keys>=0){
            assert(all.val.keys>=0&&pair(all.val.keys,all.val.expanded)<=pair(r->val.keys,r->val.expanded));
        }
        cout<<"{\"window\":"<<i<<",\"direct\":[";
        row(a);cout<<',';row(b);
        cout<<"],\"swap\":";row(all);cout<<"}\n";
    }
    string extra;if(cin>>extra)return 3;
}
