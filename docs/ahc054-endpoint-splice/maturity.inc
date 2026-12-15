#ifndef AHC054_MATURE
#define AHC054_MATURE 1
#endif
#ifndef AHC054_MATURE_MS
#define AHC054_MATURE_MS 140
#endif
namespace mature54{
struct Mark{int value=0,u=-1,type=0;vector<int> edit;};
using MarkSet=vector<Mark>;
int suffix(Fictional& sim,const vector<char>& cells,const vector<int>& tape,const Fictional::MotionTrace&t,
           const vector<int>& changes,int before,Clock::time_point end) {
    int s=INT_MAX;
    for(int v:changes)s=min(s,t.seen_at[sim.pad[v]]);
    if(s==INT_MAX)return before;
    ++splice54::st.early;splice54::st.late+=s;
    vector<char> known(cells.size());
    for(int i=0;i<int(cells.size());++i)if(t.seen_at[sim.pad[i]]<s)known[i]=1+!cells[i];
    const auto unpad=[&](int v){return v<0?-1:(v/sim.w-1)*sim.p.n+(v%sim.w-1);};
    auto rem=sim.evaluate(cells,tape,end,&known,unpad(t.position[s]),unpad(t.target[s]),nullptr,-1,true,nullptr,t.cursor[s]);
    return rem<0?rem:s+rem;
}
vector<char> improve(const Problem& p,const vector<char>& base,Clock::time_point end,bool prefix=true){
    if(Clock::now()+chrono::milliseconds(18)>=end)return base;
    const int n=p.n*p.n;
    vector<int> ord(n,-1),par(n,-1),root(n,-1),depth(n),vis(n,-1),q{p.goal};
    ord[p.goal]=0;par[p.goal]=p.goal;
    for(int k=0;k<int(q.size());++k){
        int v=q[k];for(int u:p.adj[v])if(base[u]&&ord[u]<0)ord[u]=ord[v]+1,par[u]=v,q.push_back(u);
    }
    vector<int> spine{p.start};
    while(spine.back()!=p.goal)spine.push_back(par[spine.back()]);
    for(int i=0;i<int(spine.size());++i)root[spine[i]]=i;
    for(int v:q)if(root[v]<0){root[v]=root[par[v]];depth[v]=depth[par[v]]+1;}
    for(int v:spine)if(v!=p.goal&&v!=p.start){
        for(int u:p.adj[v])if(base[u]&&depth[u]==1)
            for(int a:p.adj[u])if(depth[a]>=2)vis[a]=v;
    }
    constexpr int T=9;
    vector<vector<int>> orders(T,vector<int>(n));vector<Fictional::MotionTrace> tr(T);vector<int> steps(T,-1);
    mt19937 rng(1439818);
    for(auto& a:orders){iota(a.begin(),a.end(),0);a.erase(a.begin()+p.start);shuffle(a.begin(),a.end(),rng);}
    Fictional sim(p);
    auto prepare=[&](int upto){
        int at=0;for(;at<upto&&Clock::now()+chrono::milliseconds(3)<end;++at)if(steps[at]<0){
            steps[at]=sim.evaluate(base,orders[at],end,nullptr,-1,-1,nullptr,-1,true,&tr[at]);
            if(steps[at]<0)break;
        }
        return at==upto;
    };
    if(!prepare(3))return base;
    vector<vector<int>> children(n);for(int v:q)if(v!=p.goal)children[par[v]].push_back(v);
    MarkSet list;
    auto add=[&](vector<int> edit,int u,int ra,int type){
        int act=0,birth=0;
        for(int i=0;i<3;++i){
            int s=INT_MAX;
            for(int a:edit)s=min(s,tr[i].seen_at[sim.pad[a]]);
            if(s<steps[i]-2){
                const int at=(tr[i].position[s]/sim.w-1)*p.n+(tr[i].position[s]%sim.w-1);
                birth+=min(s,300)/8+abs(root[at]-root[ra]);
                ++act;
            }
        }
        if(!act)return;
        int opposite=0;
        for(int a:edit)for(int v:p.adj[a])for(int b:p.adj[v])if(root[b]>=0)
            opposite=max(opposite,abs(root[b]-root[ra]));
        int val=2*opposite+16*act+birth+int(edit.size())*3+int(rng()%31);
        list.push_back({val,u,type,move(edit)});
    };
    for(int v:q)if(depth[v]>=1&&v!=p.start&&v!=p.goal){
        if(depth[v]>=2||root[v]>int(spine.size())/4){
            vector<int> cut{v};for(int i=0;i<int(cut.size())&&cut.size()<35;++i)
                for(int w:children[cut[i]])if(depth[w]>depth[cut[i]])cut.push_back(w);
            if(cut.size()<=14)add(move(cut),v,v,0);
        }
    }
    vector<char> mutable_board=base;
    for(int u=0;u<n;++u)if(p.empty[u]&&!base[u]){
        int ptr=-1,degree=0;
        for(int v:p.adj[u])if(base[v])++degree,ptr=v;
        if(degree!=1||ptr==p.goal)continue;
        vector<int> tip{u};mutable_board[u]=1;
        if((u+ptr)%4!=0)for(int k=0;k<2;++k){
            int best=-1,key=-1,tail=tip.back();
            for(int v:p.adj[tail])if(p.empty[v]&&!mutable_board[v]){
                int count=0,opp=0;
                for(int a:p.adj[v]){
                    count+=mutable_board[a];
                    if(!base[a])for(int b:p.adj[a])if(root[b]>=0)opp=max(opp,abs(root[ptr]-root[b]));
                }
                if(count!=1)continue;
                if(opp>key)key=opp,best=v;
            }
            if(best<0)break;
            tip.push_back(best);mutable_board[best]=1;
        }
        add(tip,u,ptr,1);
        for(int v:tip)mutable_board[v]=0;
    }
    stable_sort(list.begin(),list.end(),[](auto&a,auto&b){return a.value>b.value;});
    auto trial=base;
    struct Race{Mark z;vector<int> scores;};
    vector<Race> selected;
    auto eval=[&](Race& r,int k){
        for(int u:r.z.edit)trial[u]=!base[u];
        for(int i=r.scores.size();i<k;++i){
            int n=prefix?suffix(sim,trial,orders[i],tr[i],r.z.edit,steps[i],end)
                 :sim.evaluate(trial,orders[i],end);
            if(n<0)break;
            r.scores.push_back(n-steps[i]);
        }
        for(int u:r.z.edit)trial[u]=base[u];
        return int(r.scores.size())==k;
    };
    auto score=[](const Race& r){return accumulate(r.scores.begin(),r.scores.end(),0);};
    for(int i=0;i<min(18,int(list.size()))&&Clock::now()+chrono::milliseconds(4)<end;++i){
        Race r{move(list[i]),{}};
        if(!eval(r,3))break;
        ++splice54::st.stand;
        if(score(r)>0)selected.push_back(move(r));
    }
    if(selected.empty()||!prepare(T))return base;
    stable_sort(selected.begin(),selected.end(),[&](auto&a,auto&b){return score(a)>score(b);});
    if(selected.size()>5)selected.resize(5);
    int best=0;vector<int> edit;
    for(auto& r:selected)if(eval(r,T)){
        int x=score(r);
        if(x>best){best=x;edit=r.z.edit;}
    }
    for(int u:edit)trial[u]=!base[u];
    if(!edit.empty()){
        assert(fold54::tree(p,trial,int(spine.size())-1));
        splice54::st.score=best/T;splice54::st.chosen=9;
    }
    return trial;
}
}
