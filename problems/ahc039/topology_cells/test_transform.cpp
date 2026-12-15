#define AHC039_CELL_TEST
#include "topology_cells.cpp"

int main(){
    mt19937 rng(3908700);
    auto run=[&](int n,int repeat,bool timed){
        vector<int> lines(n);
        for(int i=1;i<n;++i)lines[i]=lines[i-1]+1+rng()%680;
        notch::ShiftedOverlap solver(lines);
        vector<vector<long long>> values(repeat,vector<long long>(n*n));
        vector<vector<int>> sources(repeat,vector<int>(n*n,-1));
        vector<int> p(repeat);
        for(int c=0;c<repeat;++c){
            p[c]=rng()%21;
            for(int j=0;j<n*n;++j){
                values[c][j]=int(rng()%11000)-5500;
                if(j/n<j%n&&rng()%4!=0)sources[c][j]=j+100000;
            }
        }
        const auto a=sources;
        auto b=sources,d=sources;
        auto x=values,y=values;
        const auto t=Clock::now();
        for(int j=0;j<repeat;++j)overlapping_interval_max_transform(lines,1LL*p[j],x[j],b[j]);
        const auto u=Clock::now();
        for(int j=0;j<repeat;++j)solver.transform(values[j],p[j],y[j],d[j]);
        const auto z=Clock::now();
        assert(x==y&&b==d);
        if(timed)cout<<repeat<<" x n="<<n<<": old "
                     <<chrono::duration<double>(u-t).count()<<" s, new "
                     <<chrono::duration<double>(z-u).count()<<" s\n";
    };
    for(int n=2;n<=35;++n)run(n,33,false);
    run(81,430,true);
    cout<<"1552 transforms match exactly, including ties and unavailable origins.\n";
}
