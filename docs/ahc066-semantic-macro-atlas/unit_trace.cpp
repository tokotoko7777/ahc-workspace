#define AHC066_NO_MAIN
#include "candidate.cpp"
struct Explicit {
    int n,m,T;
    vector<string> V,H;
    explicit Explicit(string s){
        istringstream in(s);
        in>>n>>m>>T;V.resize(n);H.resize(n-1);
        for(auto& p:V)in>>p;
        for(auto& p:H)in>>p;
    }
    int play(int pose,string_view cmds)const{
        int y=pose/4/n,x=pose/4%n,d=pose%4;
        for(char q:cmds){
            if(q=='R')d=(d+1)%4;
            else if(q=='L')d=(d+3)%4;
            else if(q=='F'){
                if(d==0&&x<n-1&&V[y][x]=='0')++x;
                if(d==1&&y<n-1&&H[y][x]=='0')++y;
                if(d==2&&x>0&&V[y][x-1]=='0')--x;
                if(d==3&&y>0&&H[y-1][x]=='0')--y;
            }else assert(q=='S');
        }
        return 4*(y*n+x)+d;
    }
};
C reference(const PoseTape& q,const vector<uint16_t>& f,int len){
    const int n=q.lit.size();vector<C> off(n+1,BIG),on(n+1,BIG);off[0]=0;
    for(int i=0;i<n;++i){
        if(f[q.pose[i]]==q.pose[i])on[i]=min(on[i],off[i]+code(len+2,len));
        off[i+1]=min(off[i+1],off[i]+code(1,1));
        on[i+1]=min(on[i+1],on[i]+code(1,1));
        for(int j=i+1;j<=n&&q.lit[j-1]!='S';++j)if(q.pose[j]==f[q.pose[i]])
          on[j]=min(on[j],min(off[i]+code(len+2,len),on[i]+code(1,len)));
    }
    return min(off[n],on[n]);
}
vector<int> events(const Explicit& r,const string& z){
    int p=0;vector<int> out;
    for(char a:expand_repr(z))if(a=='S')out.push_back(p);else p=r.play(p,string_view(&a,1));
    out.push_back(p);return out;
}
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    string s((istreambuf_iterator<char>(cin)),{});
    istringstream in(s);World w;w.read(in);Explicit ref(s);SemanticAtlas a(w);
    uint32_t seed=7627473;
    long long maps=0,checks=0,improvement=0;
    for(int j=0;j<154;++j){
        string word;
        if(j<8)word=string(w.n+j-1,'F')+(j%2?"RRRLLRRRL":"");
        else if(j%4==0)word="FFRLRRRRRF";
        else{
            int n=2+rn(seed)%28;
            while(n--)word+="FRL"[rn(seed)%3];
        }
        const auto norm=a.normalize(word);const auto& g=a.apply(norm);
        for(int i=0;i<w.V;++i){
            const int v=ref.play(i,word);
            assert(v==g[i]&&v==ref.play(i,norm));
            ++maps;
        }
        string path;
        for(int t=0;t<70;++t){
            if(t%13==0)path+='S';
            else if(t%4==0&&!norm.empty())path+=norm;
            else path+="FRL"[rn(seed)%3];
        }
        if(norm.size()<2||int(path.size())>w.T)continue;
        PoseTape tape(w,path);Sol out;
        const C f=tape.optimize(g,norm,&out);
        assert(f==reference(tape,g,norm.size()));
        if(!out.cmd.empty()){
            assert(events(ref,path)==events(ref,out.cmd));
            assert(int(expand_repr(out.cmd).size())==out.exp);
        }
        ++checks;
        improvement+=(f>>EC)<path.size();
    }
    cout<<maps<<' '<<checks<<' '<<improvement<<'\n';
}
