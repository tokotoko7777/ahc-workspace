#define AHC030_TEST 1
#ifndef TEST_ARM_FILE
#define TEST_ARM_FILE "scoring-arm.cpp"
#endif
#include TEST_ARM_FILE
int main(){
 std::mt19937 r(5501487);
 uint64_t hash=3631536467ull; long long n=0;
 const auto t=Clock::now();
 for(int rep=0;rep<240;++rep){
   posterior30::Belief b; b.L=64+r()%160;
   for(int k=0;k<128;++k){
    posterior30::Hidden h;
    for(int j=0;j<10;++j){
      int c=(r()%32+9*k)%b.L;
      ++h.w.counts[c];h.w.support[c]=true;
    }
    b.w.push_back(move(h));
   }
   b.finish();b.normalize();
   auto w=posterior30::sample(b,220,.8);
   posterior30::Scorer q(b,std::move(w),320,.01+(r()%19)*.01);
   for(int i=0;i<160;++i){
    vector<int> cs;
    for(int x=0;x<b.L;++x)if(r()%(i%3==0?99:10)==0)cs.push_back(x);
    if(cs.empty())cs={0};
    posterior30::Probe p(cs);
    auto v=q.values(p);q.coarse(p,v);
    double z=q.fine(p,v,18);
    hash=rotl(hash,9)^bit_cast<uint64_t>(z);hash=rotl(hash,9)^bit_cast<uint64_t>(p.gain);++n;
   }
 }
 cout<<n<<' '<<hex<<hash<<dec<<' '<<chrono::duration<double,milli>(Clock::now()-t).count()<<'\n';
}
