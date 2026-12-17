from pathlib import Path
import sys
LOADER=r'''
#ifdef AHC022_FIXED_GRID_REPLAY
    const char* path=std::getenv("AHC022_FIXED_GRID_REPLAY_PATH");
    assert(path && shape && s>=100);
    std::ifstream fixture(path);
    int w,n0,s0,d0;long long expected_energy;
    assert(bool(fixture>>w>>n0>>s0>>d0>>expected_energy));
    assert(w==l && n0==n && s0==s && d0==d);
    for(auto [y,x]:exit){
      int y0,x0;assert(bool(fixture>>y0>>x0));assert(y0==y && x0==x);
    }
    for(auto [y,x]:offsets){
      int y0,x0;assert(bool(fixture>>y0>>x0));assert(y0==y && x0==x);
    }
    for(int& t:temp){ assert(bool(fixture>>t)); assert(0<=t && t<=1000); }
    fixture>>std::ws;assert(fixture.peek()==std::char_traits<char>::eof());
    long long actual_energy=0;
    for(int y=0;y<l;++y)for(int x=0;x<l;++x){
      const long long a=temp[cell(y,x)]-temp[cell(y+1,x)],
                      b=temp[cell(y,x)]-temp[cell(y,x+1)];
      actual_energy+=a*a+b*b;
    }
    assert(actual_energy==expected_energy);
    std::vector<int> values;
    for(const auto& locations:location)for(int p:locations)values.push_back(temp[p]);
    std::sort(values.begin(),values.end());values.erase(std::unique(values.begin(),values.end()),values.end());
    assert(!values.empty() && int(values.size())<=Levels::K);
    levels.build(delta,s,true,&values);
#endif
'''
s=Path(sys.argv[1]).read_text()
def one(before,after):
    global s
    assert s.count(before)==1,before
    s=s.replace(before,after,1)
one('  static constexpr int K=9;','  static constexpr int K=17;')
one('  void build(int delta,int s,bool multilevel){\n    k=multilevel?9:2;',
    '  void build(int delta,int s,bool multilevel,const std::vector<int>* values=nullptr){\n'
    '    k=values?values->size():(multilevel?9:2);\n    assert(1<=k&&k<=K);')
one('      t[a]=500+lround(delta*(2.0*a/(k-1)-1));',
    '      t[a]=values?(*values)[a]:(500+lround(delta*(2.0*a/(k-1)-1)));')
one('    long long denominator=100000;',LOADER+'    long long denominator=100000;')
print(s,end='')
