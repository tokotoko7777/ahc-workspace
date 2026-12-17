#pragma GCC optimize("O3")
#include "k6_exact.hpp"
#include "k6_geometry.hpp"
using namespace std;
using namespace k6;
static void header(){
    cout<<"cohort\tcase\tq\ttargets\traw_points\tdistinct_points\tnodes\tpoint_bytes\tbuild_box_scan\tplane_outer\tplane_slabs\tplane_sqrt\tplane_z\tline_tests\tline_eval\tplane_leaf\ttree_boxes\ttree_cuts\ttree_leaf\tmax_plane_leaf\tmax_tree_leaf\tcheaper_vs_K5_support\n";
}
static void match(string cohort,string tag,int q,const T&t,const vector<V>& g,bool test_all){
    auto p=prepare_plane(t);Lattice table(t,q);
    PlaneLog a;TreeLog b;
    uint64_t mp=0,mb=0;
    for(const auto x:g){
        const uint64_t u=a.points,v=b.points;
        auto z=plane(t,p,x,q,a),w=table.solve(t,x,b);
        assert(z==w);
        if(test_all)assert(brute(t,x,q)==z);
        mp=max(mp,a.points-u);mb=max(mb,b.points-v);
    }
    cout<<cohort<<'\t'<<tag<<'\t'<<q<<'\t'<<g.size()<<'\t'<<table.raw<<'\t'<<table.distinct()<<'\t'<<table.nodes()<<'\t'<<table.bytes()<<'\t'<<table.slab_points<<'\t'
        <<a.outer<<'\t'<<a.slab<<'\t'<<a.root<<'\t'<<a.z<<'\t'<<a.line<<'\t'<<a.line_eval<<'\t'<<a.points<<'\t'<<b.boxes<<'\t'<<b.cut<<'\t'
        <<b.points<<'\t'<<mp<<'\t'<<mb<<"\tNA\n";
}
static void toy(){
    header();
    mt19937 rng(604830u);
    auto u=[&](int n)->int{return rng()%n;};
    for(int i=0;i<200;++i){
        auto r=I(rng())*1000000+int(rng()%10000);
        J x=J(r)*r+u(100);
        assert(floor_sqrt(x)==r);assert(floor_sqrt(J(r)*r-1)==r-1);
        const int c=u(201)-100,d=u(99)+1;
        const I f=floordiv(c,d),z=ceildiv(c,d);
        assert(f*d<=c&&c<(f+1)*d&&(z-1)*d<c&&c<=z*d);
    }
    for(int i=0;i<120;++i){
        int q=1+i%8;
        T t;vector<V> x(2);
        for(auto& v:t)for(auto& y:v)y=u(1+i%17);
        for(auto& v:x)for(auto& y:v)y=u(22); // includes points outside convex hull
        if(i%6==0)for(auto& v:t)v={v[0],2*v[0],3*v[0]};
        if(i%6==1)for(auto& v:t)v[2]=0;
        if(i%6==2)t.fill(t[0]);
        if(i%6==3)t[3]=t[4]=t[5];
        match("small",to_string(i),q,t,x,true);
    }
    for(int i=0;i<6;++i){
        T t;vector<V> x;
        for(auto& v:t)for(auto& y:v)y=u(100001);
        if(i==0){
            t={V{30,0,0},V{930,0,0},V{0,30,0},V{0,930,0},V{0,0,30},V{0,0,930}};
            x={{160,160,160}};
            assert((brute(t,x[0],30)==Ans{0,W{5,5,5,5,5,5}}));
        }else if(i==1){t.fill({34567,67890,0});x={{34567,67890,0},{50000,50000,50000}};}
        else if(i==2){for(int f=0;f<6;++f)t[f]={20000*f,3000*f,0};x={{40000,6000,0},{81500,90100,100000}};}
        else if(i==3){for(auto& v:t)v[2]=55555;x={{45000,55000,55555},{0,100000,55555}};}
        else if(i==4){t[1]=t[0];t[3]=t[2];t[5]=t[4];x={{0,0,0},{100000,100000,100000}};}
        else x={{50000,50000,50000},{99999,0,1}};
        match("q30-synth",to_string(i),30,t,x,true);
    }
}
static void phys(){
    auto g=path6::layout(3,30);assert(g.branch.size()==12);
    assert(path6::layout(4,30).branch.size()==12);
    int bound31=0;for(int x=0;x<20;++x)bound31=max(bound31,path6::lane_count(x,31));assert(bound31==11);
    cout<<"mode\tH\tops\tinjects\twrap\tpieces\tcuts\tdetach\tleft\n";
    mt19937 rng(640300);
    int repeats=0;
    for(int i=0;i<17;++i){
        int H=(i<4)?1000:24;
        vector<W> req(H);
        for(int j=0;j<H;++j){
            auto& w=req[j];w.fill(0);
            if(i==0){w[j%6]=30;}
            if(i==1){w.fill(5);}
            if(i==2){if(j==0)w.fill(5);else{w.fill(1);w[(j-1)%6]+=24;}}
            if(i>=3){
                if(i==3&&j%7==0){w[j%6]=30;continue;}
                for(int k=0;k<30;++k)++w[rng()%6];
            }
        }
        auto x=path6::render(g,req);
        if(i==2)assert(x.st.wrap>800&&x.st.left>0);
        if(i==1)assert(x.st.wrap==0&&x.st.active==1000);
        path6::Sim sim(path6::initial(g,30));
        sim.play(x.op,req,i<4?16006:16*H+6,x.st.left);
        ++repeats;
        auto n=x.st;
        cout<<i<<'\t'<<H<<'\t'<<x.op.size()<<'\t'<<n.injects<<'\t'<<n.wrap<<'\t'<<n.pieces<<'\t'<<n.cuts<<'\t'<<n.detach<<'\t'<<n.left<<'\n';
    }
    assert(repeats==17);
}
static void generated(int argc,char** argv){
    header();
    for(int j=2;j<argc;++j){
        ifstream in(argv[j]);
        int n,k,h,t,c;in>>n>>k>>h>>t>>c;
        assert(n==20&&k==6&&h==1000&&t==16006);
        auto read=[&](){V v;for(auto& a:v){string s;in>>s;size_t dot=s.find('.');assert(dot!=string::npos&&s.size()-dot-1==5);
                a=stoll(s.substr(0,dot))*100000+stoll(s.substr(dot+1));assert(0<=a&&a<=100000);}return v;};
        T u;for(auto& e:u)e=read();
        vector<V> x(12);for(auto& v:x)v=read();
        match("generated",to_string(j-2),30,u,x,true);
    }
}
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    assert(argc>=2);
    string s=argv[1];
    if(s=="toy")toy();
    else if(s=="geometry")phys();
    else if(s=="generated"&&argc>2)generated(argc,argv);
    else return 2;
}
