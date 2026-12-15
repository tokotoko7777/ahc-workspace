#define AHC066_NO_MAIN
#include "candidate.cpp"
C brute2(const PoseTape& q,const vector<uint16_t>& ga,const vector<uint16_t>& gb,const string& a,const string& b){
    const int n=q.lit.size();
    const array<int,2> len{int(a.size()),int(b.size())};
    const array<int,2> keys{int(a.size())+2,int(encoded(a,b,true).size())+2};
    const array<const vector<uint16_t>*,2> go{&ga,&gb};
    vector<array<C,3>> dp(n+1,array<C,3>{BIG,BIG,BIG});dp[0][0]=0;
    for(int i=0;i<n;++i)for(int k=0;k<3;++k){
        if(dp[i][k]>=BIG)continue;
        if(k<2&&(*go[k])[q.pose[i]]==q.pose[i])dp[i][k+1]=min(dp[i][k+1],dp[i][k]+code(keys[k],len[k]));
        dp[i+1][k]=min(dp[i+1][k],dp[i][k]+code(1,1));
        for(int j=i+1;j<=n&&q.lit[j-1]!='S';++j){
            if(k&&(*go[k-1])[q.pose[i]]==q.pose[j])dp[j][k]=min(dp[j][k],dp[i][k]+code(1,len[k-1]));
            if(k<2&&(*go[k])[q.pose[i]]==q.pose[j])dp[j][k+1]=min(dp[j][k+1],dp[i][k]+code(keys[k],len[k]));
        }
    }
    return *min_element(dp[n].begin(),dp[n].end());
}
vector<int> events(const World& w,const string& y){
    int p=0;vector<int> v;
    for(char c:expand_repr(y)){
        if(c=='S')v.push_back(p);
        else p=w.base[p][CH.find(c)];
    }
    v.push_back(p);return v;
}
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    World w;w.read(cin);
    uint32_t seed=9437291;
    SemanticAtlas cache(w);
    int q0=0,q1=0,q2=0,q3=0,q4=0,wins=0;
    for(int count=0;count<55;++count){
        string a,b,lit;
        for(int j=0;j<4+count%8;++j)a+="FRL"[rn(seed)%3];
        for(int j=0;j<6+count%4;++j)b+="FRL"[rn(seed)%3];
        const auto& u=cache.apply(a);const auto& v=cache.apply(b);
        for(int len=0;len<58;++len){
            if(len%12==0)lit+='S';
            else if(len%9==0)lit+=a;
            else if(len%5==0)lit+=b;
            else lit+="FRL"[rn(seed)%3];
        }
        if(lit.size()>size_t(w.T))continue;
        PoseTape p(w,lit);TwoTape tw(p);Sol sol;
        int shift,nest;
        auto z=tw.run(u,v,a,b,&sol,&shift,&nest);
        assert(z==brute2(p,u,v,a,b));
        ++q0;
        if(!sol.cmd.empty()){
            assert(events(w,sol.cmd)==events(w,lit));
            assert(expand_repr(sol.cmd).size()==size_t(sol.exp));
            assert(int(sol.cmd.size())==int(z>>EC));
            ++q1;
        }
    }
    ProductSynthesis p(w);
    for(int i=0;i<50;++i){
        int s=rn(seed)%w.V,t=rn(seed)%w.V,n=3+rn(seed)%4;
        string a;
        while(n--)a+="FRL"[rn(seed)%3];
        int u=w.at(s,a),v=w.at(t,a);
        if(s==u&&t==v)continue;
        string out=p.solve(s,u,t,v,a.size(),8192,Clock::time_point::max());
        assert(!out.empty()&&w.at(s,out)==u&&w.at(t,out)==v);
        assert(out.size()<=a.size());
        string cur;
        auto test=[&](auto&& dfs,int d,int x,int y)->bool{
            if(!d)return x==u&&y==v;
            for(int k=0;k<3;++k)if(dfs(dfs,d-1,w.base[x][k],w.base[y][k]))return true;
            return false;
        };
        for(int d=1;d<int(out.size());++d)assert(!test(test,d,s,t));
        ++q2;
    }
    for(string x:{"FFFF","FFRFF","FFFFLFFR"}){
        Nav n(w,x);
        vector<int> o(w.m);iota(o.begin(),o.end(),0);
        for(int i=0;i<12;++i){
            for(int j=0;j<w.m;++j)swap(o[j],o[rn(seed)%w.m]);
            const int len=min(5,w.m),j=rn(seed)%(w.m-len+1);
            vector<int> selected;
            const C v=n.window_exact(o,j,j+len,&selected);
            C ref=BIG;auto sequence=o;
            sort(sequence.begin()+j,sequence.begin()+j+len);
            do{ref=min(ref,n.eval(sequence));}while(next_permutation(sequence.begin()+j,sequence.begin()+j+len));
            assert(v==ref&&n.eval(selected)==ref);
            wins+=v<n.eval(o);++q3;
        }
        for(int i=0;i<w.m;++i)for(int j=0;j<4;++j){
            const auto dd=n.back(4*(1+w.m+i)+j);
            const auto src=w.carry_dist.data()+i*w.V;
            C z=BIG;int at=-1;
            for(int v=0;v<w.V;++v){
                const C a=code(src[v]+n.len+4,src[v]+n.len+2)+conv(dd[n.g[v][3]]);
                if(a<z)z=a,at=v;
            }
            assert(n.late_pickup(i,j)==z&&n.carry_site[i][j]==at);
            ++q4;
        }
    }
    cout<<q0<<' '<<q1<<' '<<q2<<' '<<q3<<' '<<q4<<' '<<wins<<'\n';
}
