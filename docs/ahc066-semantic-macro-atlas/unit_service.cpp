#define AHC066_NO_MAIN
#include "candidate.cpp"
pair<int,vector<int>> trace(const World& w,int pose,string_view z){
    vector<int> swaps;
    for(char c:z){
        if(c=='S')swaps.push_back(pose/4);
        else pose=w.base[pose][CH.find(c)];
    }
    return {pose,move(swaps)};
}
C brute(const PoseTape& t,const string& a,const string& b){
    const int n=t.lit.size();
    const array<string,2> commands{a,b};
    const array<int,2> keys{int(a.size())+2,int(encoded(a,b,true).size())+2};
    vector<array<C,3>> d(n+1,array<C,3>{BIG,BIG,BIG});
    d[0][0]=0;
    for(int i=0;i<n;++i){
        array<pair<int,vector<int>>,2> x;
        for(int j=0;j<2;++j)x[j]=trace(t.w,t.pose[i],commands[j]);
        for(int phase=0;phase<3;++phase){
            if(d[i][phase]>=BIG)continue;
            if(phase<2&&x[phase].first==t.pose[i]&&x[phase].second.empty())
                d[i][phase+1]=min(d[i][phase+1],d[i][phase]+code(keys[phase],commands[phase].size()));
            d[i+1][phase]=min(d[i+1][phase],d[i][phase]+code(1,1));
            vector<int> events;
            for(int j=i+1;j<=n;++j){
                if(t.lit[j-1]=='S')events.push_back(t.pose[j-1]/4);
                if(events.size()>2)break;
                if(phase&&x[phase-1].first==t.pose[j]&&x[phase-1].second==events){
                    d[j][phase]=min(d[j][phase],d[i][phase]+code(1,commands[phase-1].size()));
                }
                if(phase<2&&x[phase].first==t.pose[j]&&x[phase].second==events){
                    d[j][phase+1]=min(d[j][phase+1],d[i][phase]+code(keys[phase],commands[phase].size()));
                }
            }
        }
    }
    return *min_element(d[n].begin(),d[n].end());
}
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    World w;w.read(cin);
    uint32_t seed=24507731;
    long long verified=0,feasible=0,wins=0,withswitch=0;
    for(int t=0;t<65;++t){
        string a,b;
        for(int i=0;i<3+t%7;++i)a+="FRL"[rn(seed)%3];
        if(t%3==0)a.insert(1,"S");
        b=a+"S";
        if(t%4==0)b='R'+b;
        string before;
        for(int j=0;j<17;++j){
            const int u=rn(seed)%6;
            if(u==0)before+=a;
            else if(u<=2)before+=b;
            else before+="FFRS"[rn(seed)%4];
        }
        if(before.size()>size_t(w.T))continue;
        PoseTape p(w,before);ServiceTape r(p);ServiceTable a0(w,a),b0(w,b);
        Sol sol;int sw=-1,nest=0;
        C z=r.run(a0,b0,&sol,&sw,&nest);
        assert(z==brute(p,a,b));++verified;
        if(!sol.cmd.empty()){
            const string cmd=expand_repr(sol.cmd);
            assert(trace(w,0,before)==trace(w,0,cmd));
            assert(cmd.size()==size_t(sol.exp));
            wins+=sol.cmd.size()<before.size();++feasible;withswitch+=sw>=0;
        }
    }
    cout<<verified<<' '<<feasible<<' '<<wins<<' '<<withswitch<<'\n';
}
