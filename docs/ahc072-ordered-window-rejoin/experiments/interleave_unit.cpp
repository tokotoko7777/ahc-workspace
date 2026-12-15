#ifndef INTERLEAVE_SOLVER
#define INTERLEAVE_SOLVER "interleave.cpp"
#endif
#define AHC072_UNIT_TEST
#include INTERLEAVE_SOLVER

int main(){
  vector<string> b(12,string(12,'.'));
  b[9][5]='A';b[4][10]='B';b[0][0]='C';b[0][1]='D';
  b[2][5]=b[3][5]=b[4][5]='a';b[4][4]='b';
  string data="12 4\n";for(auto q:b)data+=q+'\n';
  istringstream x(data);auto* buf=cin.rdbuf(x.rdbuf());
  Problem p;p.read();cin.rdbuf(buf);
  auto g=p.g0;
  Problem::Unit a{{29,41,53},{}},c{{52},{}};
  assert(p.packet_path(a.nodes,g,a.ops));
  assert(p.packet_path(c.nodes,g,c.ops));
  const int orig=a.ops.size()+c.ops.size();
  Stats s;
  auto n=p.interleaved(p.g0,g,{a,c},0,1,orig,0,Clock::time_point::max(),s);
  assert(n.gain>0&&n.put.size()==1&&p.boundary_ok(p.g0,g,n.put[0].ops));
  int longest=0;for(auto m:n.put[0].ops)longest=max(longest,int(m.z));
  assert(longest>=4);
  cout<<"separate "<<orig<<" vs interleaved pickup order "<<n.put[0].ops.size()<<", longest jump "<<longest<<'\n';
}
