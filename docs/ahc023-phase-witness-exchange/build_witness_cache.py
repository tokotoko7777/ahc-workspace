
from pathlib import Path
import sys
p=Path(__file__).resolve().parent
base=(sys.argv[1] if len(sys.argv)>1 else 'engine.cpp')
s=(p/base).read_text()
for k,v in [('A23_WCACHE',1),('A23_CROPMASK',1)]:
 s=f'#ifndef {k}\n#define {k} {v}\n#endif\n'+s
def put(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
put('    vector<Witness> witness;', '''    vector<Witness> witness;
    vector<Mask> blockedWitness,neededWitness;
    void setFlag(Mask& m,int d,bool on) {
        auto& q=d<64?m.a:m.b;
        uint64_t key=uint64_t(1)<<(d<64?d:d-64);
        if(on)q|=key;else q&=~key;
    }
    bool witPass(int v,int d)const{
        if constexpr(A23_WCACHE)return !blockedWitness[v].has(d);
        else return witness[d].reachable(v);
    }
    bool witSafe(int v,int d)const{
        if constexpr(A23_WCACHE)return !neededWitness[v].has(d);
        else return witness[d].canBlock(v);
    }
    void witBlock(int v,int d,int sign){
        auto& w=witness[d];
        if constexpr(A23_WCACHE)for(int i=w.start[v];i<w.end[v];++i){
            const int u=w.tour[i],before=w.cover[u];
            w.cover[u]+=sign;
            if((before==0)!=(w.cover[u]==0))setFlag(blockedWitness[u],d,w.cover[u]!=0);
        }
        else w.block(v,sign);
    }
    void witRequire(int v,int d,int kind,int sign){
        auto& w=witness[d];
        if constexpr(A23_WCACHE)for(;v>=0;v=w.par[v]){
            const bool before=w.canBlock(v);
            w.posDemand[kind][v]+=sign;
            assert(w.posDemand[kind][v]>=0);
            if(before!=w.canBlock(v))setFlag(neededWitness[v],d,!w.canBlock(v));
        }
        else w.require(v,kind,sign);
    }''')
put('''        const unsigned z=rng.next();
        for(int d=0;d<=t;++d) {''','''        const unsigned z=rng.next();
        if constexpr(A23_WCACHE){blockedWitness.assign(n,{});neededWitness.assign(n,{});}
        for(int d=0;d<=t;++d) {''')
put('''            witness[d].rebuild(graph,root,blocked[1][d],a,b,key);
        }''','''            witness[d].rebuild(graph,root,blocked[1][d],a,b,key);
            if constexpr(A23_WCACHE)for(int v=0;v<n;++v){
                if(!witness[d].reachable(v))blockedWitness[v].set(d);
                if(!witness[d].canBlock(v))neededWitness[v].set(d);
            }
        }''')
put('''        for(int d=x.p;d<e;++d)witness[d].block(v,sign);
        witness[x.p-1].require(v,0,sign);
        witness[e].require(v,1,sign);''','''        for(int d=x.p;d<e;++d)witBlock(v,d,sign);
        witRequire(v,x.p-1,0,sign);
        witRequire(v,e,1,sign);''')
assert s.count('witness[d-1].reachable(v)')==2
assert s.count('witness[e-1].canBlock(v)')==2
assert s.count('witness[e].reachable(v)')==2
s=s.replace('witness[d-1].reachable(v)','witPass(v,d-1)').replace('witness[e-1].canBlock(v)','witSafe(v,e-1)').replace('witness[e].reachable(v)','witPass(v,e)')
put('''    int stamp=0;
    void initializeTypeIndex()''','''    int stamp=0;
    vector<int> typeGroup,typeIndex;
    vector<vector<uint64_t>> cropFlags;
    vector<int> freeCount;
    void indexCropMask() {
        if constexpr(!A23_CROPMASK)return;
        typeGroup.resize(crops.size());typeIndex.resize(crops.size());
        for(auto& q:types)for(auto& [date,g]:q){
             const int h=cropFlags.size(),cnt=g.size();
             cropFlags.emplace_back((cnt+63)/64,~uint64_t(0));
             if(cnt%64)cropFlags.back().back()>>=64-cnt%64;
             freeCount.push_back(cnt);
             for(int i=0;i<cnt;++i){typeGroup[g[i]]=h;typeIndex[g[i]]=i;}
        }
    }
    void flipUsed(int id,int set){
        if constexpr(A23_CROPMASK){
            auto& word=cropFlags[typeGroup[id]][typeIndex[id]/64];
            const uint64_t bit=uint64_t(1)<<(typeIndex[id]%64);
            assert(bool(word&bit)==bool(set));
            word^=bit; freeCount[typeGroup[id]]+=set?-1:1;
        }
    }
    int bestUnused(const vector<int>& g,int forbid=-1) const {
        if constexpr(!A23_CROPMASK){
            auto it=find_if(g.begin(),g.end(),[&](int z){return z!=forbid&&!used[z];});
            return it==g.end()?-1:*it;
        }else{
            const int k=typeGroup[g[0]];
            if(!freeCount[k])return -1;
            const auto& mask=cropFlags[k];
            const int f=forbid>=0&&typeGroup[forbid]==k?typeIndex[forbid]:-1;
            for(int j=0;j<int(mask.size());++j){
                 uint64_t x=mask[j];
                 if(f>=0&&f/64==j)x&=~(uint64_t(1)<<(f%64));
                 if(x)return g[64*j+std::countr_zero(x)];
            }
            return -1;
        }
    }
    void initializeTypeIndex()''')
put('''        initializeTypeIndex();
        if constexpr(A23_FLAT)''','''        initializeTypeIndex();
        indexCropMask();
        if constexpr(A23_FLAT)''')
put('''        used[x.id]=set;
        recordPathLayer(v,x,set);''','''        flipUsed(x.id,set);
        used[x.id]=set;
        recordPathLayer(v,x,set);''')
put('''auto id=find_if(g.begin(),g.end(),[&](int z){return z!=forbid&&!used[z];});
                    if(id!=g.end())dp[e]=a,take[e]=*id,at[e]=p;''','''int id=bestUnused(g,forbid);
                    if(id>=0)dp[e]=a,take[e]=id,at[e]=p;''')
put('''auto q=find_if(g.begin(),g.end(),[&](int i){return !used[i];});
                if(q!=g.end())dp[e]=value,job[e]=*q,when[e]=d;''','''int q=bestUnused(g);
                if(q>=0)dp[e]=value,job[e]=q,when[e]=d;''')
put('''                int taken=0;
                for(int id:g)if(!used[id]){
                    candidates[e-lo+1].push_back({id,p});
                    if(++taken==2)break;
                }''','''                int id=bestUnused(g);
                if(id>=0){
                    candidates[e-lo+1].push_back({id,p});
                    int second=bestUnused(g,id);
                    if(second>=0)candidates[e-lo+1].push_back({second,p});
                }''')
put('''            int w=0;
            for(auto q:g)w+=!used[q];''','''            int w=0;
            if constexpr(A23_CROPMASK)w=freeCount[typeGroup[g[0]]];
            else for(auto q:g)w+=!used[q];''')
if base=='anneal.cpp':
 put('''        fill(used.begin(),used.end(),0);''','''        std::fill(used.begin(),used.end(),0);
        if constexpr(A23_CROPMASK){cropFlags.clear();freeCount.clear();indexCropMask();}''')
(p/sys.argv[2] if len(sys.argv)>2 else p/'cached.cpp').write_text(s)
