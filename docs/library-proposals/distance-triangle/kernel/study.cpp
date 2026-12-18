#pragma GCC optimize("O3")
#include "euclidean_triangle_f32.hpp"
#include <algorithm>
#include <bit>
#include <cassert>
#include <cstdint>
#include <ctime>
#include <iostream>
#include <string_view>
using namespace std;
using namespace ahc_triangle_f32;
struct RNG{
    uint64_t s;
    uint64_t next(){s^=s>>12;s^=s<<25;s^=s>>27;return s*2685821657736338717ULL;}
    int integer(int a,int b){return a+next()%(b-a+1);}
    float unit(){return float((next()>>40)&16777215)/16777216.f;}
};
uint64_t clock_cpu() {
    timespec t;assert(clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t)==0);
    return uint64_t(t.tv_sec)*1000000000+t.tv_nsec;
}
vector<int> keys(int n,int stride) {
    vector<int> z;
    z.reserve(n*(n-1)/2);
    for(int i=0;i<n;++i)for(int j=i+1;j<n;++j)z.push_back(i*stride+j);
    return z;
}
[[gnu::noinline]]
void flat(std::span<const Point> point,int stride,std::span<float> out,std::span<const int> keys) {
    for(auto k:keys){
        auto [x,y]=point[k/stride];auto [u,v]=point[k%stride];
        const float dx=x-u,dy=y-v;out[k]+=std::sqrt(dx*dx+dy*dy);
    }
}
uint64_t packed(const vector<float>& a) {
    uint64_t h=0xcbf29ce484222325ULL;
    for(float f:a)h=(h^bit_cast<uint32_t>(f))*0x100000001b3ULL;
    return h;
}
void same(const vector<float>& a,const vector<float>& b) {
    assert(a.size()==b.size());
    for(int j=0;j<int(a.size());++j)assert(bit_cast<uint32_t>(a[j])==bit_cast<uint32_t>(b[j]));
}
void qa(){
    RNG r{0x29591aff0527d9c3ULL};
    assert(valid_shape(0,0,0)&&valid_shape(1,0,0)&&!valid_shape(2,1,4)&&!valid_shape(2,2,3));
    assert(!valid_shape(2,numeric_limits<size_t>::max(),64));
    Workspace w1,w2;
    int64_t checked=0;
    for(int test=0;test<1100;++test){
        const int n=test%100,stride=n+test%11,count=stride*n;
        vector<Point> p(n);
        vector<float> a(count),b,c,d;
        for(auto& x:a)x=test%2==0?-0.f:float(r.integer(-20,20));
        b=c=d=a;auto k=keys(n,stride);
        for(int iter=0;iter<9;++iter){
            for(auto& x:p){
                const float u=r.unit();
                if(test%5==0)x={-0.f,0.f};
                else if(test%5==1)x={ldexp(u,-55),ldexp(r.unit(),-70)};
                else if(test%5==2)x={u*2-1,-0.f};
                else if(test%5==3)x={float(r.integer(-2,2)),float(r.integer(-2,2))};
                else x={u*20000-10000,r.unit()*20000-10000};
            }
            flat(p,stride,a,k);
            add_scalar(p,stride,b);
            w1.add<false>(p,stride,c);
            w2.add_fast(p,stride,d);
            same(a,b);same(a,c);same(a,d);
            checked+=count;
        }
    }
    cout<<"1100 layouts 9900 samples "<<checked<<" addresses each tested in four arms\n";
}
struct Result{uint64_t ns,hash;};
[[gnu::noinline]]
Result bench(const vector<vector<Point>>& x0,int n,int stride,int rep,int mode){
    const auto s=clock_cpu();
    vector<float> z(n*stride);
    vector<int> k;
    if(!mode)k=keys(n,stride);
    Workspace w;
    const auto prepare=clock_cpu()-s;
    const auto begin=clock_cpu();
    for(int i=0;i<rep;++i){
        std::ranges::fill(z,0.0f);
        for(const auto& x:x0){
            if(mode==0)flat(x,stride,z,k);
            else if(mode==1)add_scalar(x,stride,z);
            else if(mode==2)w.add<false>(x,stride,z);
            else w.add_fast(x,stride,z);
        }
        asm volatile("" : : "g"(z.data()) : "memory");
    }
    return {prepare+clock_cpu()-begin,packed(z)};
}
int main(int argc,char** argv) {
    ios::sync_with_stdio(false);cin.tie(nullptr);
    assert(argc==1||argc==3||argc==2);
    if(argc==2){assert(string_view(argv[1])=="qa");qa();return 0;}
    const int lo=argc==3?stoi(argv[1]):0,hi=argc==3?stoi(argv[2]):48;
    const int ns[]{8,31,32,47,81,127,128,173,248,361,512,800};
    const uint64_t seeds[]{0xe6e073ecb3ddd165ULL,0x09dd25f2120b4229ULL};
    for(int i=lo;i<hi;++i){
        int bank=i/24,case_no=i%24,n=ns[case_no%12]+(case_no>=12?case_no%3:0);
        if(case_no==11||case_no==23)n=800;
        RNG r{seeds[bank]+uint64_t(case_no)*0x9e3779b97f4a7c15ULL};
        const int stride=n+case_no%6,R=1+case_no*17%49;
        const int loops=max(2,int(5'000'000LL/max<int64_t>(1,int64_t(n)*max(1,n-1)*R/2)));
        vector<vector<Point>> x(R,vector<Point>(n));
        for(auto& xx:x)for(auto& p:xx){
            const float a=r.unit(),b=r.unit();const int mode=case_no%4;
            if(mode==0)p={float(r.integer(0,3)),float(r.integer(0,3))};
            if(mode==1)p={a*10,b*.7f};
            if(mode==2)p={a*1400,b*1400};
            if(mode==3)p={a*30-5,b*30-5};
        }
        array<Result,4> z;
        for(int j=0;j<4;++j){const int m=(j+case_no)%4;z[m]=bench(x,n,stride,loops,m);}
        for(int j=1;j<4;++j)assert(z[j].hash==z[0].hash);
        cout<<"scene "<<bank<<' '<<case_no<<' '<<n<<' '<<stride<<' '<<R<<' '<<loops<<' '<<z[0].hash<<'\n';
        for(int j=0;j<4;++j)cout<<"arm "<<j<<' '<<z[j].ns<<'\n';
    }
}
