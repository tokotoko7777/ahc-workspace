#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;
constexpr int SZ=400,N=20,EXIT=10,K=12,EMPTY=400,ACT=40;
using Pos=uint16_t;
using Act=uint8_t;
using Clock=chrono::steady_clock;
#ifndef AHC065_MS
#define AHC065_MS 1740
#endif
#ifndef AHC065_ARM
#define AHC065_ARM 10
#endif
#ifndef AHC065_PROFILE
#define AHC065_PROFILE 0
#endif
#ifndef AHC065_FIXED
#define AHC065_FIXED 0
#endif
struct RNG {
    uint32_t x=8398014;
    uint32_t next(){x^=x<<13;x^=x>>17;x^=x<<5;return x;}
};
struct State{
    array<Pos,SZ> board{},position{};
};
struct Plan{
    array<Act,64> a{};
    int len=0;
    void push(int op){assert(len<64);a[len++]=Act(op);}
};
using View=array<Pos,K>;
using Answer=vector<Act>;
struct Engine{
    array<array<int,SZ>,20> belts;
    array<int,20> lengths{};
    int belt_count=0,current_profile=-1;
    array<array<Pos,SZ+1>,ACT> f;
    array<uint8_t,SZ+1> dist{};
    array<array<Act,4>,SZ> toward;
    array<uint8_t,SZ> cnt{};
    State start; int first=0;
    bool init(){
        int n;if(!(cin>>n))return false;
        assert(n==N);
        for(int p=0;p<SZ;++p){int v;cin>>v;start.board[p]=v;start.position[v]=p;dist[p]=p/N+abs(p%N-EXIT);}
        if(start.board[EXIT]==0)start.board[EXIT]=EMPTY,start.position[0]=EMPTY,first=1;
        setup(0);
        return true;
    }
    void setup(int profile){
        current_profile=profile;
        auto spans=[&](int axis)->vector<int>{
            if(profile==7)
                return axis==0?vector<int>{2,2,4,4,4,4}:vector<int>{2,2,2,4,4,2,2,2};
            if(profile==8)
                return axis==0?vector<int>{2,6,6,6}:vector<int>{20};
            if(profile>=9)
                return axis==0?vector<int>{20}:
                       (profile==13?vector<int>{2,6,4,6,2}:
                       (profile==14?vector<int>{2,4,4,4,4,2}:vector<int>{4,4,4,4,4}));
            int k=2;
            if(profile==1+axis || profile==3)k=4;
            if(profile==4+axis || profile==6)k=20;
            return vector<int>(20/k,k);
        };
        belt_count=0;cnt.fill(0);
        for(int axis=0;axis<2;++axis) {
            int first=0;
            if(axis==0&&(profile==11||profile==12||profile==15)){
                // Full-height snakes in two panels with a central return edge.
                auto panel=[&](int lo,int hi,bool mirror){
                    vector<int> cy;
                    int w=hi-lo+1;
                    auto add=[&](int i,int j){cy.push_back(i*N+(mirror?hi-j:lo+j));};
                    for(int i=0;i<N;++i){
                        if(i%2==0)for(int j=i==0?0:1;j<w;++j)add(i,j);
                        else for(int j=w-1;j>=1;--j)add(i,j);
                    }
                    for(int i=N-1;i>0;--i)add(i,0);
                    return cy;
                };
                auto l=panel(0,9,false),r=panel(10,19,false);
                if(profile==15){
                    for(const auto& cy:{l,r}){
                        lengths[belt_count]=cy.size();
                        copy(cy.begin(),cy.end(),belts[belt_count++].begin());
                    }
                }else{
                    const int row=profile==11?0:12;
                    auto opened=[](const vector<int>& cy,int from,int to){
                        const int n=cy.size(),st=find(cy.begin(),cy.end(),from)-cy.begin();
                        const int d=cy[(st+1)%n]==to?-1:1;
                        vector<int> v;
                        for(int i=0;i<n;++i)v.push_back(cy[(st+d*i+n)%n]);
                        assert(v.back()==to);
                        return v;
                    };
                    auto u=opened(l,row*N+9,(row+1)*N+9);
                    auto v=opened(r,(row+1)*N+10,row*N+10);
                    u.insert(u.end(),v.begin(),v.end());
                    lengths[belt_count]=u.size();
                    copy(u.begin(),u.end(),belts[belt_count++].begin());
                }
                continue;
            }
            for(int h:spans(axis)){
                auto& c=belts[belt_count];
                int l=0;
                auto add=[&](int i,int j){
                    // Alternate the return edge on selected layouts.
                    if((profile>=7&&(belt_count&1))||(profile==10&&axis==0))j=N-1-j;
                    c[l++]=axis?j*N+i:i*N+j;
                };
                for(int i=0;i<h;++i){
                    if(i%2==0)for(int j=(i==0?0:1);j<N;++j)add(first+i,j);
                    else for(int j=N-1;j>=1;--j)add(first+i,j);
                }
                for(int i=h-1;i>=1;--i)add(first+i,0);
                assert(l==h*N);
                lengths[belt_count++]=l;
                first+=h;
            }
            assert(first==N);
        }
        array<array<Act,4>,SZ> edge{};
        array<uint8_t,SZ> ne{};
        for(int o=0;o<2*belt_count;++o)iota(f[o].begin(),f[o].end(),Pos(0));
        for(int b=0;b<belt_count;++b){
            const auto& ring=belts[b];const int l=lengths[b];
            for(int i=0;i<l;++i)for(int dir:{-1,1}){
              int o=2*b+(dir==1),now=ring[i],to=ring[(i+dir+l)%l];
              assert(ne[now]<4);
              f[o][now]=to;edge[now][ne[now]++]=Act(o);
            }
        }
        dist.fill(255);dist[SZ]=dist[EXIT]=0;
        array<int,SZ> q;int nr=1;q[0]=EXIT;
        for(int i=0;i<nr;++i)for(int j=0,p=q[i];j<ne[p];++j){
            int to=f[edge[p][j]][p];
            if(dist[to]==255)dist[to]=1+dist[p],q[nr++]=to;
        }
        assert(nr==SZ);
        for(int p=0;p<SZ;++p){
            assert(dist[p]<63);
            for(int j=0;j<ne[p];++j){
                int o=edge[p][j];
                if(dist[f[o][p]]+1==dist[p])toward[p][cnt[p]++]=Act(o);
            }
        }
    }
    View observe(const State& s,int target)const{
        View v;
        const int k=min(SZ-target,K);
        copy_n(s.position.begin()+target,k,v.begin());
        fill(v.begin()+k,v.end(),EMPTY);
        return v;
    }
    static void erase(State& s,int t){
        assert(s.board[EXIT]==t);s.board[EXIT]=EMPTY;s.position[t]=EMPTY;
    }
    void apply(State& s,int o)const{
        const auto& c=belts[o/2];
        const int dir=(o&1)?1:-1;
        const int z=lengths[o/2]-1;
        const int st=dir==1?z:0,en=dir==1?0:z;
        const Pos carry=s.board[c[st]];
        for(int t=st;t!=en;t-=dir){
            Pos v=s.board[c[t-dir]];s.board[c[t]]=v;
            if(v!=EMPTY)s.position[v]=c[t];
        }
        s.board[c[en]]=carry;if(carry!=EMPTY)s.position[carry]=c[en];
    }
    void repeat(State& s,int belt,int d)const{
        const int l=lengths[belt];d%=l;
        if(d==0)return;
        if(abs(d)==1){apply(s,2*belt+(d==1));return;}
        if(d<0)d+=l;
        array<Pos,SZ> old;
        const auto& c=belts[belt];
        for(int i=0;i<l;++i)old[i]=s.board[c[i]];
        for(int i=0;i<d;++i){
            Pos v=old[i+l-d];s.board[c[i]]=v;if(v!=EMPTY)s.position[v]=c[i];
        }
        for(int i=d;i<l;++i){
            Pos v=old[i-d];s.board[c[i]]=v;if(v!=EMPTY)s.position[v]=c[i];
        }
    }
    void lift(State& s,int t,const Plan& a)const {
        // All intermediate positions of target t are non-exit, since draw
        // stops on its first arrival. Removing t at the end therefore allows
        // same-belt runs to be applied as one permutation of the Board.
        for(int j=0;j<a.len;){
            int belt=a.a[j]/2,d=0;
            do{d+=(a.a[j++]&1)?1:-1;}while(j<a.len&&a.a[j]/2==belt);
            repeat(s,belt,d);
        }
        erase(s,t);
    }
    View shift(View v,int o)const{
        const auto& m=f[o];for(Pos& x:v)x=m[x];return v;
    }
    int value(const View& v,int which=0)const{
        // v[0] is the current requested box, now at exit.
        constexpr array<int,K-1> w{16,13,10,8,6,5,3,2,0,0,0};
        constexpr array<int,K-1> smooth{16,14,12,10,9,8,7,6,5,4,3};
        int sum=0;
        const auto& ww=which?smooth:w;
        for(int j=1;j<K;++j)sum+=ww[j-1]*dist[v[j]];
        return sum;
    }
    void draw(View& v,Plan& a,RNG& rng)const{
        while(v[0]!=EXIT){
            const int p=v[0];
            assert(cnt[p]);
            const int op=toward[p][rng.next()%cnt[p]];
            a.push(op);v=shift(v,op);
        }
    }
    Answer random_pass(RNG& rng,int count,int w,Clock::time_point stop)const{
        State s=start;Answer ans;ans.reserve(6200);
        for(int t=first;t<SZ;++t){
            if((t%16==0)&&Clock::now()>=stop)return {};
            const auto x=observe(s,t);
            int best=INT_MAX;Plan bp;
            for(int i=0;i<count;++i){
                View v=x;Plan a;draw(v,a,rng);
                int r=value(v,w);
                if(r<best)best=r,bp=a;
            }
            lift(s,t,bp);
            ans.insert(ans.end(),bp.a.begin(),bp.a.begin()+bp.len);
        }
        return ans;
    }
    struct Child{View v;Plan a;int src,g,score,order;};
    struct Node{int prev;Plan a;};
    struct BeamState{State s;int g,link;};
    int prep(const View& v,int variant)const{
        // Limit optional moves to operators suggested by upcoming labels.
        // Non-prep rights are kept in every parent as a separate arm.
        uint64_t hits=0;
        for(int j=1;j<=8;++j)if(v[j]!=EMPTY&&v[j]!=EXIT)
            for(int k=0;k<cnt[v[j]];++k)hits|=1ULL<<toward[v[j]][k];
        int op=-1,top=variant==2?30:18;
        for(;hits;hits&=hits-1){
            int o=countr_zero(hits);
            if(f[o][v[0]]!=v[0])continue;
            int val=value(v,variant==2)-value(shift(v,o),variant==2);
            if(val>top)top=val,op=o;
        }
        return op;
    }
    Answer delivery_beam(RNG& rng,int width,int count,int variant,Clock::time_point stop)const{
        vector<BeamState> live,after;
        live.reserve(width);after.reserve(width);
        live.push_back({start,0,-1});
        vector<Child> child;child.reserve(width*count);
        vector<Node> hist;hist.reserve(SZ*width);
        vector<View> projected;projected.reserve(width);
        for(int t=first;t<SZ;++t){
            if((t%8==0)&&Clock::now()>=stop)return {};
            child.clear();after.clear();projected.clear();
            for(int i=0;i<int(live.size());++i){
                const View x=observe(live[i].s,t);
                int o=(variant==1||variant==2)?prep(x,variant):-1;
                for(int j=0;j<count;++j){
                    View v=x;Plan a;
                    if(o>=0&&j%2){a.push(o);v=shift(v,o);}
                    draw(v,a,rng);
                    int g=live[i].g+a.len;
                    int score=16*g+value(v,variant==2);
                    child.push_back({v,a,i,g,score,int(child.size())});
                }
            }
            sort(child.begin(),child.end(),[](const Child& x,const Child& y){
                if(x.score!=y.score)return x.score<y.score;
                if(x.g!=y.g)return x.g<y.g;
                return x.order<y.order;
            });
            for(const auto& q:child){
                if(find(projected.begin(),projected.end(),q.v)!=projected.end())continue;
                projected.push_back(q.v);
                auto& par=live[q.src];
                hist.push_back({par.link,q.a});
                after.push_back({par.s,q.g,int(hist.size())-1});
                lift(after.back().s,t,q.a);
                if(int(after.size())>=width)break;
            }
            assert(!after.empty());
            swap(live,after);
        }
        Answer ans;
        for(int p=live.front().link;p>=0;p=hist[p].prev){
            const auto& a=hist[p].a;
            for(int j=a.len-1;j>=0;--j)ans.push_back(a.a[j]);
        }
        reverse(ans.begin(),ans.end());
        assert(int(ans.size())==live.front().g);
        return ans;
    }
    void emit(const Answer& answer)const{
        cout<<belt_count<<'\n';
        for(int k=0;k<belt_count;++k){
            auto& b=belts[k];
            cout<<lengths[k];
            for(int i=0;i<lengths[k];++i){int p=b[i];cout<<' '<<p/N<<' '<<p%N;}
            cout<<'\n';
        }
        cout<<answer.size()<<'\n';
        for(int o:answer)cout<<o/2<<' '<<((o&1)?1:-1)<<'\n';
    }
};
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    auto start=Clock::now();
    Engine e;if(!e.init())return 0;
    RNG r;
    Answer ans=e.random_pass(r,8,0,Clock::time_point::max());
    assert(!ans.empty());
    int initial=ans.size(),nRand=1,nBeam=0,selected=0,bestProfile=0;
    const auto stop=start+chrono::milliseconds(AHC065_MS);
    if constexpr(AHC065_FIXED==0){
        for(int i=0;Clock::now()<stop;++i){
            Answer a;
            int mode=AHC065_ARM;
            int profile=0;
            if(mode==4){
                constexpr int pp[]={2,4,6,1,5,8,3,9,7};
                profile=(i%3==0)?0:pp[(i-i/3-1)%9];
                mode=1+(i%2);
                if(i%3==0)mode=1+(i%3+i/3)%3;
            }else if(mode==5 || mode==6){
                constexpr int pp[]={9,9,9,9,9,10,9,9,13,14,9,9,4,7};
                profile=pp[i%14];
                mode=mode==5?1+i%3:0;
            }else if(mode==7){
                profile=9;
                mode=1+i%3;
            }else if(mode==8 || mode==9 || mode==10){
                profile=(mode==10||(i%4==1||i%4==2))?11:9;
                mode=mode==9?0:1+i%3;
            }else if(mode==11){
                profile=11;
                mode=0;
            }else if(mode==3){
                mode=1+i%3;
            }
            if(profile!=e.current_profile)e.setup(profile);
            if(i%7==6)mode=0;
            if(!mode){
                constexpr int budget[]={32,64,128,16,48,80,24};
                RNG rand{r.next()};++nRand;
                a=e.random_pass(rand,budget[i%7],i%3==2,stop);
            }else{
                constexpr int width[]={8,12,6,16,10,16,5};
                constexpr int rate[]={12,12,20,7,16,7,24};
                RNG rand{r.next()};++nBeam;
                a=e.delivery_beam(rand,width[i%7],rate[i%7],mode-1,stop);
            }
            if(!a.empty()&&a.size()<ans.size())ans=move(a),selected=mode,bestProfile=profile;
        }
    }else if constexpr(AHC065_FIXED>1){
        e.setup(AHC065_PROFILE);
        auto a=e.delivery_beam(r,AHC065_FIXED,12,AHC065_ARM-1,Clock::time_point::max());++nBeam;
        cerr<<"fixed_raw="<<a.size()<<" ";
        if(a.size()<ans.size())ans=move(a),selected=AHC065_ARM,bestProfile=AHC065_PROFILE;
    }
    cerr<<"common="<<initial<<" turns="<<ans.size()<<" random="<<nRand<<" beam="<<nBeam<<" method="<<selected<<" profile="<<bestProfile<<"\n";
    e.setup(bestProfile);
    e.emit(ans);
    return 0;
}
