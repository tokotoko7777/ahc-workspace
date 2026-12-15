#define AHC072_UNIT_TEST
#include "candidate.cpp"
int main(int argc,char**argv){
 ios::sync_with_stdio(false);cin.tie(nullptr);
 assert(argc==3);
 Problem p;p.read();int rep=atoi(argv[2]);
 vector<Move> m;
 ifstream f(argv[1]);int i,j,k,l;char d;
 while(f>>i>>j>>k>>d>>l)m.push_back({short(i*p.n+j),uint8_t(k),uint8_t(string(dirs).find(d)),uint8_t(l)});
 assert(!m.empty()&&rep>0);
 const auto t=Clock::now();Stats s;
 auto out=p.patch_retime(m,Clock::time_point::max(),s,rep);
 const auto secs=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-t).count();
 Sheet empty;empty.fill(-1);
 assert(p.boundary_ok(p.g0,empty,out));
 cerr<<m.size()<<','<<out.size()<<','<<s.patch_attempts<<','<<s.patch_states<<','<<s.patch_accept<<','<<s.patch_duplicate<<','<<secs<<'\n';
 for(auto x:out)cout<<x.p/p.n<<' '<<x.p%p.n<<' '<<int(x.k)<<' '<<dirs[x.d]<<' '<<int(x.z)<<'\n';
}
