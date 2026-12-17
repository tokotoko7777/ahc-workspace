#pragma GCC optimize("O3")
#define main local_calendar_probe_driver
#include "../src/probe.cpp"
#undef main
// Independent literal monthly execution with arbitrary operation order.
bool canReach(const Board& b,const vector<int>& occ,int dst,bool into){
    if(occ[b.root]!=-1&&b.root!=dst)return false;
    vector<int> q{b.root};vector<char> hit(b.n);hit[b.root]=1;
    for(size_t p=0;p<q.size();++p){
        int x=q[p];if(x==dst)return occ[x]==-1||into;
        for(int y:b.g[x])if(!hit[y]&&(occ[y]==-1||(into&&y==dst))){
            hit[y]=true;q.push_back(y);
        }
    }
    return false;
}
bool literal(const Board& b,const vector<Install>& a){
    vector<vector<Install>> starts(b.T+1),ends(b.T+1);
    vector<int> occ(b.n,-1);vector<char> used(b.c.size());
    for(auto s:a){
        if(used[s.k]||s.p<1||s.p>b.c[s.k].s)return false;
        used[s.k]=1;
        starts[s.p].push_back(s);ends[b.c[s.k].d].push_back(s);
    }
    auto work=[&](auto&& self,const vector<Install>& set,int done,bool harvest)->bool{
        if(done+1==(1<<set.size()))return true;
        for(int i=0;i<int(set.size());++i)if(!(done>>i&1)){
            auto x=set[i];int old=occ[x.v];
            if(old!=(harvest?x.k:-1)||!canReach(b,occ,x.v,harvest))continue;
            occ[x.v]=harvest?-1:x.k;
            if(self(self,set,done|(1<<i),harvest))return true;
            occ[x.v]=old;
        }
        return false;
    };
    for(int d=1;d<=b.T;++d)if(!work(work,starts[d],0,false)||!work(work,ends[d],0,true))return false;
    return true;
}
long long leaves=0;
int brute(const Board& b,const Common& q,int mask){
    vector<Install> fixed=q.fixed;
    for(int i=0;i<3;++i)if(!(mask>>i&1))for(auto x:q.released[i])fixed.push_back(x);
    vector<char> used(b.c.size());
    vector<vector<int>> occ(b.n,vector<int>(b.T+1));
    for(auto x:fixed){
        used[x.k]=1;
        for(int d=x.p;d<=b.c[x.k].d;++d)assert(occ[x.v][d]++==0);
    }
    vector<int> pool;vector<long long> left;
    for(auto k:q.stock)for(int z:k.ids)if(!used[z])pool.push_back(z);
    left.assign(pool.size()+1,0);
    for(int j=int(pool.size())-1;j>=0;--j)left[j]=left[j+1]+b.c[pool[j]].value();
    int value=-1;
    auto rec=[&](auto&& self,int at,int total)->void{
        if(total+left[at]<=value)return;
        if(at==int(pool.size())){++leaves;if(literal(b,fixed))value=max(value,total);return;}
        const int k=pool[at];
        for(int i=0;i<3;++i)if(mask>>i&1){
            int v=q.j.site[i],D=b.c[k].d;
            if(D>q.j.r)continue;
            for(int p=q.j.l;p<=b.c[k].s;++p){
                bool ok=true;for(int d=p;d<=D;++d)if(occ[v][d]){ok=false;break;}
                if(!ok)continue;
                for(int d=p;d<=D;++d)++occ[v][d];
                fixed.push_back({k,v,p});self(self,at+1,total+b.c[k].value());fixed.pop_back();
                for(int d=p;d<=D;++d)--occ[v][d];
            }
        }
        self(self,at+1,total);
    };
    rec(rec,0,merit(b,fixed));assert(value>=0);
    return value;
}
int main(){
    mt19937 rng(216811955u);
    int rounds=0,witness=0,duplicates=0,early=0,checks=0;
    for(int r=0;r<130;++r){
        const int T=4+r%2,K=4+r%3;
        string walls[3]={"00","0","0"};
        if(r%4){int side=r%4-1;walls[side].back()='1';}
        stringstream in;in<<T<<" 2 2 0\n"<<walls[0]<<'\n'<<walls[1]<<'\n'<<walls[2]<<'\n'<<K<<'\n';
        vector<pair<int,int>> types;
        for(int i=0;i<K;++i){
            const int D=2+int(rng()%(T-1)),S=1+int(rng()%(D-1));
            in<<S<<' '<<D<<'\n';duplicates+=count(types.begin(),types.end(),pair{S,D})>0;
            types.emplace_back(S,D);
        }
        Board b(in);vector<Install> v;
        for(int k=0;k<K;++k)for(int j=0;j<8;++j){
            if(rng()%3==0)continue;
            const int x=int(rng()%b.n),P=1+int(rng()%b.c[k].s);
            v.push_back({k,x,P});
            if(literal(b,v)){early+=P<b.c[k].s;break;}
            v.pop_back();
        }
        assert(literal(b,v));
        stringstream out;out<<v.size()<<'\n';
        for(auto z:v)out<<z.k+1<<' '<<z.v/b.W<<' '<<z.v%b.W<<' '<<z.p<<'\n';
        Schedule s(b,out);
        Job local{{1,2,3},1+r%2,T-(r%3==0),0,0,0};
        const auto c=assemble(s,local);
        int pair=0;
        for(int mask=1;mask<=7;++mask){
            auto a=solve(b,c,mask);assert(a.report.finished);
            const auto z=brute(b,c,mask);
            assert(z==merit(b,v)+a.gain);
            if(a.gain){assert(literal(b,a.out));assert(merit(b,a.out)==z);}
            if(popcount(unsigned(mask))==2)pair=max(pair,z);
            if(mask==7&&z>pair){
                if(witness==0){
                    cout<<"witness original "<<merit(b,v)<<" best_pair "<<pair<<" joint "<<z
                        <<" months "<<local.l<<' '<<local.r<<" seed_instance "<<r<<"\n";
                    cout<<"witness input\n"<<in.str()<<"witness old\n"<<out.str();
                    cout<<"witness repaired\n"<<a.out.size()<<'\n';
                    for(auto s:a.out)cout<<s.k+1<<' '<<s.v/b.W<<' '<<s.v%b.W<<' '<<s.p<<'\n';
                }
                ++witness;
            }
            ++checks;
        }
        ++rounds;
    }
    assert(witness>0);
    cs::Problem budget;budget.r=2;budget.allow.resize(2);budget.phase.resize(3);
    budget.kind.push_back({1,2,2,1});budget.allow[0][0].push_back(1);
    for(auto& z:budget.phase)z.fill(1);
    assert(!cs::optimize(budget,1).finished);
    cout<<rounds<<" games "<<checks<<" paired optimum checks, "<<leaves<<" literal schedule leaves, "
        <<duplicates<<" duplicate class instances "<<early<<" early baseline plants "<<witness<<" strict triad witnesses\n";
}
