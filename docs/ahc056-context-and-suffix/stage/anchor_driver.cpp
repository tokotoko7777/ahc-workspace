#define CONTEXT56_EXTERNAL_MAIN
#include "engine.cpp"
#include "load_program.inc"
#include "anchor.inc"
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    assert(argc>=3);
    Problem p;p.read();
    const Program x=load_program(p,argv[1]);
    const auto tr=context56::capture(p,x);assert(tr.ok);
    const string arm=argv[2];const int bands=argc>=4?atoi(argv[3]):3;
    assert(bands>=1&&bands<=10);
    Program best=x;const int n=tr.step.size();
    const auto until=Clock::time_point::max();
    const auto exact=anchor56::construct(p,tr,x.C,x.Q,0,0,until);
    assert(anchor56::verify(p,tr,exact,0));
    int attempts=0,ok=0,invalid=0,can_improve=0;
    long long sumSeams=0;
    for(int d=0;d<2;++d){
        const int c=x.C-(d==0),q=x.Q-(d==1);
        int first=0;
        for(int i=0;i<n;++i)if(tr.step[i].c>=c||tr.step[i].q>=q)first=i+1;
        int dead=0;
        for(int i=0;i<first;++i)dead+=tr.step[i].c>=c||tr.step[i].q>=q;
        cerr<<"axis:"<<d<<",first:"<<first<<",moves:"<<n<<",bad:"<<dead<<' ';
        if(c<1||q<1)continue;
        for(int j=0;j<bands;++j)for(int k=0;k<4;++k){
            int seam=arm=="anchor-empty"?n:arm=="anchor-near"?first+(n-first)*j/(6*bands):first+(n-first)*j/(2*bands);
            sumSeams+=seam;++attempts;
            auto z=anchor56::construct(p,tr,c,q,seam,k,until);
            if(z.start<0){
                ++invalid;
                cerr<<"x:"<<j<<','<<k<<','<<z.failAt<<','<<z.failedRows<<' ';
                continue;
            }
            ++ok;
            assert(anchor56::verify(p,tr,z,seam));
            can_improve+=z.code.cost()<x.cost();
            if(z.code.cost()<best.cost())best=move(z.code);
        }
    }
    cerr<<"anchor "<<arm<<" before "<<x.C<<' '<<x.Q<<" after "<<best.C<<' '<<best.Q
        <<" attempts "<<attempts<<" legal "<<ok<<" failed "<<invalid<<" improved "<<can_improve
        <<" sum_seams "<<sumSeams<<'\n';
    p.print(best);
}
