#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;
struct Rect{int l,r,t,b;};
int main(int argc,char** argv){
    if(argc!=3&&argc!=4)return 2;
    ifstream input(argv[1]),out(argv[2]);
    int n,t,s;
    if(!(input>>n>>t>>s)||n<30||n>100)return 3;
    vector<array<int,2>> orig(n),truth(n),noise(t);
    for(auto& a:orig)input>>a[0]>>a[1];
    for(auto& a:truth)input>>a[0]>>a[1];
    for(auto& a:noise)input>>a[0]>>a[1];
    if(!input)return 3;
    int all=0;
    for(auto d:truth)all+=d[0]+d[1];
    int best=all,when=-1;
    vector<array<int,2>> spans(t);
    array<int,2> bestBox{};
    auto read=[&](){
        string s;
        while(getline(out,s)){
            auto p=s.find_first_not_of(" \t\r");
            if(p!=s.npos&&s[p]!='#')return s;
        }
        return string{};
    };
    int pieces=0;
    for(int round=0;round<t;round++){
        int k=-1;
        istringstream(read())>>k;
        if(k<0||k>n)return 4;
        pieces+=k;
        int score=all,width=0,height=0,last=-1;
        vector<Rect> boxes(n,{-1,-1,-1,-1});
        vector<int> alive;
        for(int j=0;j<k;j++){
            int p,r,a;
            char d;
            if(!(istringstream(read())>>p>>r>>d>>a))return 5;
            if(p<=last||p>=n||r<0||r>1||(d!='U'&&d!='L')||a< -1||a>=p||(a>=0&&boxes[a].l<0))return 6;
            int w=truth[p][r],h=truth[p][r^1];
            Rect b={0,w,0,h};
            // Treat the pull from +infinity as stopping at the last forbidden
            // coordinate. Direction 'L' is modeled by transposing every box.
            const bool tr=d=='L';
            auto transpose=[](Rect q){ return Rect{q.t,q.b,q.l,q.r}; };
            if(tr)b=transpose(b);
            if(a>=0){
                int z=(tr?transpose(boxes[a]):boxes[a]).r;
                b.l+=z;b.r+=z;
            }
            for(int i:alive){
                auto q=tr?transpose(boxes[i]):boxes[i];
                if(b.l>=q.r||q.l>=b.r)continue;
                b.t=max(b.t,q.b);
            }
            b.b+=b.t;
            if(tr)b=transpose(b);
            for(int i:alive){
                Rect q=boxes[i];
                if(b.l<q.r&&q.l<b.r&&b.t<q.b&&q.t<b.b)return 7;
            }
            alive.push_back(p);boxes[p]=b;
            width=max(width,b.r);height=max(height,b.b);
            last=p;score-=w+h;
        }
        spans[round]={width,height};
        score+=width+height;
        if(score<best){best=score;when=round;bestBox=spans[round];}
    }
    if(!read().empty())return 8;
    int valid=0,wrong=0,maxBias=0,receipt=0,first=-1,computed=0,count=-1;
    long long absBias=0,trials=-1;
    long double se0=0,se1=0,variance=0;
    int number=-1;
    if(argc==4){
        ifstream diag(argv[3]);
        string line;
        while(getline(diag,line)){
            istringstream is(line);
            string cmd;
            is>>cmd;
            if(cmd=="equation"){
                int i,a,response;string mask;
                if(!(is>>i>>a>>response>>mask)||i<0||i>=t||a<0||a>1||mask.size()!=200)return 9;
                const int received=clamp(spans[i][a]+noise[i][a],1,1000000000);
                if(received!=response)return 10;
                ++receipt;
                int actual=0;
                for(int j=0;j<200;j++) if(mask[199-j]=='1'){
                    if(j>=2*n)return 11;
                    actual+=truth[j/2][j%2];
                }
                int bias=abs(actual-spans[i][a]);
                wrong+=bias!=0;valid+=bias==0;absBias+=bias;maxBias=max(maxBias,bias);
            }else if(cmd=="summary"){
                if(!(is>>first>>computed>>trials>>count))return 12;
            }else if(cmd=="means"){
                number=n*2;
                for(int i=0;i<n;i++)for(int j=0;j<2;j++){
                    double est;
                    if(!(is>>est))return 13;
                    double a=clamp(orig[i][j],10000,100000)-truth[i][j];
                    double b=clamp(est,10000.,100000.)-truth[i][j];
                    se0+=a*a;se1+=b*b;
                }
            }else if(cmd=="variances"){
                for(int i=0;i<2*n;i++){double v;if(!(is>>v)||v<=0)return 14;variance+=v;}
            }
        }
    }
    cout<<setprecision(14)<<best<<','<<when<<','<<bestBox[0]<<','<<bestBox[1]<<','<<pieces<<','
        <<receipt<<','<<valid<<','<<wrong<<','<<absBias<<','<<maxBias<<','<<first<<','
        <<computed<<','<<trials<<','<<count<<','<<number<<','<<se0<<','<<se1<<','<<variance<<'\n';
}
