#pragma GCC optimize("O3")
#define AHC040_TEST 1
#include "study.cpp"

int main(){
    // The exact max can switch after a 10000 change in width.
    // Both placements use the same moves; the observed height path need not agree.
    const vector<Move> switches={{0,0,'U',-1},{1,0,'U',0},{2,0,'U',-1}};
    const Dims a={{50000,60000},{40000,80000},{50000,40000}};
    auto b=a;b[0][0]=40000;
    const auto A=paths(a,switches),B=paths(b,switches);
    assert(A.span[1]==100000&&B.span[1]==120000);
    assert(A.expr[1]!=B.expr[1]);
    mt19937 rng(904016);
    long long probes=0,checks=0,posterior_checks=0;
    for(int board=0;board<1800;board++){
        int n=1+rng()%44;
        Skyline st;
        vector<int> naive(n*40+1);
        vector<int> anchors{0};
        for(int i=0;i<n;i++){
            array<Range,LIM+1> range;
            int w=1+rng()%18,h=1+rng()%21;
            st.ranges(w,range);
            for(int j=0;j<=i;j++){
                int x=anchors[j],maxTop=0;
                long long sum=0;
                for(int k=x;k<x+w;k++){maxTop=max(maxTop,naive[k]);sum+=naive[k];}
                assert(range[j].top==maxTop && range[j].integral==sum);
                ++probes;
            }
            const int j=rng()%(i+1),x=anchors[j],top=range[j].top+h;
            st.append(i,x,x+w,top);anchors.push_back(x+w);
            fill(naive.begin()+x,naive.begin()+x+w,top);
            assert(st.height==*max_element(naive.begin(),naive.end()));
            for(int z=0;z+1<int(st.p.size());z++){
                assert(st.p[z].first<st.p[z+1].first);
                if(z+2<int(st.p.size()))assert(st.p[z].second!=st.p[z+1].second);
            }
        }
    }
    long long orth=0;
    for(int board=0;board<1200;board++){
        constexpr int M=1400;
        XY xy;
        array<array<int,M>,2> brute{};
        const int n=2+rng()%45;
        for(int i=0;i<n;i++){
            const int d=rng()%2, b=int(rng()%(i+1))-1,w=1+rng()%24,h=1+rng()%24;
            int x=xy.axis[d].x_of(b),y=0;
            for(int k=x;k<x+w;k++)y=max(y,brute[d][k]);
            xy.put(i,d,b,w,h,y);
            for(int k=x;k<x+w;k++)brute[d][k]=max(brute[d][k],y+h);
            for(int k=y;k<y+h;k++)brute[d^1][k]=max(brute[d^1][k],x+w);
            for(int q=0;q<2;q++){
                const int width=1+rng()%22;
                array<Range,LIM+1> range;
                xy.axis[q].ranges(width,range);
                for(int j=-1;j<=i;j++){
                    int l=xy.axis[q].x_of(j),m=0;
                    long long sum=0;
                    for(int k=l;k<l+width;k++){m=max(m,brute[q][k]);sum+=brute[q][k];}
                    assert(range[j+1].top==m&&range[j+1].integral==sum);
                    ++orth;
                }
            }
        }
    }
    for(int board=0;board<1800;board++){
        int n=1+rng()%36;
        Dims dims(n);
        vector<Move> q;
        vector<int> ids{-1};
        constexpr int M=901;
        array<int,M> skyline{},col{};
        int W=0,H=0;
        for(int i=0;i<n;i++){
            dims[i]={1+int(rng()%19),1+int(rng()%19)};
            if(rng()%7==0)continue;
            char d=rng()%2?'U':'L';int rot=rng()%2,b=ids[rng()%ids.size()];
            int x=0,y=0,w=dims[i][rot],h=dims[i][rot^1];
            static array<Dim,LIM> end;
            if(d=='U'){
                x=b<0?0:end[b][0];
                for(int k=x;k<x+w;k++)y=max(y,skyline[k]);
            }else{
                y=b<0?0:end[b][1];
                for(int k=y;k<y+h;k++)x=max(x,col[k]);
            }
            for(int k=x;k<x+w;k++)skyline[k]=max(skyline[k],y+h);
            for(int k=y;k<y+h;k++)col[k]=max(col[k],x+w);
            end[i]={x+w,y+h};
            W=max(W,x+w);H=max(H,y+h);
            ids.push_back(i);q.push_back({i,rot,d,b});
            auto a=paths(dims,q);
            assert(a.span[0]==W&&a.span[1]==H);
            for(int s=0;s<2;s++){
                int sum=0;
                for(int j=0;j<2*n;j++)if(a.expr[s][j])sum+=dims[j/2][j%2];
                assert(sum==a.span[s]);++checks;
            }
        }
    }
    for(int board=0;board<700;board++){
        int n=2+rng()%17;
        Dims dim(n);
        for(auto& q:dim)q={13000+int(rng()%79000),13000+int(rng()%79000)};
        Model m(dim,5400);
        for(int t=0;t<18;t++){
            bitset<2*LIM> a;
            for(int k=0;k<1+int(rng()%6);k++)a.set(rng()%(2*n));
            m.observe(a,120000+rng()%150000,t,t%2);
            for(int i=0;i<2*n;i++){
                double s=0;
                for(int k=0;k<ARMS;k++)s+=m.posterior[k][i];
                assert(abs(s/ARMS-m.filter.mean()[i])<1e-7);
                ++posterior_checks;
            }
        }
    }
    cout<<"skyline ranges: "<<probes<<" | 2D envelope: "<<orth<<" | contact expressions: "<<checks
        <<" | scenario means: "<<posterior_checks<<" (PASS)\n";
}
