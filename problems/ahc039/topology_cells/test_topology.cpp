#define AHC039_CELL_TEST
#include "topology_cells.cpp"

bool independent(unsigned mask,int H,int W){
    if(!mask)return false;
    auto on=[&](int i,int j){
        return 0<=i&&i<H&&0<=j&&j<W&&((mask>>(i*W+j))&1u);
    };
    for(int i=-1;i<H;++i)for(int j=-1;j<W;++j){
        const bool a=on(i,j),b=on(i+1,j),c=on(i,j+1),d=on(i+1,j+1);
        if(a==d&&b==c&&a!=b)return false;
    }
    const int cells=(H+2)*(W+2);
    const int stride=W+2;
    auto reach=[&](bool value,int begin){
        array<int,64> q{};
        uint64_t seen=1ULL<<begin;
        q[0]=begin;
        int size=1;
        for(int i=0;i<size;++i){
            const int x=q[i]/stride,y=q[i]%stride;
            for(auto [a,b]:{pair{x-1,y},pair{x+1,y},pair{x,y-1},pair{x,y+1}})
                if(a>=0&&a<H+2&&b>=0&&b<W+2){
                    const int k=a*stride+b;
                    if(!(seen>>k&1ULL)&&on(a-1,b-1)==value){seen|=1ULL<<k;q[size++]=k;}
                }
        }
        return size;
    };
    const int b=countr_zero(mask),start=(b/W+1)*stride+b%W+1;
    const int used=popcount(mask);
    return reach(true,start)==used&&reach(false,0)==cells-used;
}
int main(){
    notch::Fine f{{0,5,12,23,28},{0,3,11,14,22},vector<int>(16)};
    for(int i=0;i<16;++i)f.w[i]=(i*127+318)%52-25;
    notch::Shape st(f);
    vector<char> legal(1<<16);
    for(unsigned m=0;m<(1<<16);++m)legal[m]=independent(m,4,4);
    int count=0,checks=0,positive=0,nonmono=0;
    for(unsigned m=1;m<(1<<16);++m) {
        if(!legal[m])continue;
        ++count;
        for(int i=0;i<16;++i)st.fill[st.key(i/4,i%4)]=(m>>i)&1u;
        st.summarize();
        const auto path=st.contour();
        assert(path.size()==size_t(st.corners)&&path.size()>=4);
        int per=0;
        for(size_t i=0;i<path.size();++i){
            auto [x,y]=path[i];auto [a,b]=path[(i+1)%path.size()];
            assert((x==a)!=(y==b));per+=abs(x-a)+abs(y-b);
        }
        assert(per==st.perimeter);
        nonmono+=st.multi>0&&st.count_multi_y()>0;
        for(int i=0;i<16;++i){
            const int x=i/4,y=i%4;
            const int sc=st.score,pc=st.perimeter,vc=st.corners;
            const bool moved=st.flip(x,y,false);
            assert(moved==bool(legal[m^(1<<i)]));
            ++checks;
            if(moved){
                ++positive;
                auto brute=st;brute.summarize();
                assert(brute.score==st.score&&brute.perimeter==st.perimeter&&brute.corners==st.corners);
                assert(st.flip(x,y,false,true));
                assert(st.score==sc&&st.perimeter==pc&&st.corners==vc);
            }
        }
    }
    cout<<"16-bit supports: "<<count<<" simple, "<<checks<<" flip decisions exact, "<<positive
        <<" accepted deltas and reversals exact; "<<nonmono<<" not monotone in either axis.\n";
    notch::Fine ex{{0,4,7,11,15,18},{0,2,5,11,13,19},vector<int>(25,1)};
    notch::Shape a(ex);
    const array<string,5> fixture{"#####","#....","#.###","#.#.#","###.#"};
    for(int i=0;i<5;++i)for(int j=0;j<5;++j)a.fill[a.key(i,j)]=(fixture[i][j]=='#');
    a.summarize();
    assert(a.multi>0&&a.count_multi_y()>0&&a.contour().size()==size_t(a.corners));
    cout<<"Five-by-five fixture simple despite multiple intervals on both axes.\n";
}
