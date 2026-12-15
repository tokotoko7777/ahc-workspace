from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'candidate.cpp').read_text()
def edit(a,b):
    global s
    assert s.count(a)==1,(a[:100],s.count(a))
    s=s.replace(a,b)
edit('namespace cycle_rebuild {','''#ifndef AHC022_FIELD
#define AHC022_FIELD 0
#endif
#ifndef AHC022_ROW_SIMD
#define AHC022_ROW_SIMD 0
#endif
namespace cycle_rebuild {''')
edit('''struct Gap {
  Matrix reduced, shortest;''','''struct Gap {
  Matrix reduced, shortest;
  static inline void relax_row(double* __restrict to,const double* __restrict from,int n,double value) {
#if defined(__GNUC__) && AHC022_ROW_SIMD
    using Doub2=double __attribute__((vector_size(16)));
    using Bits2=long long __attribute__((vector_size(16)));
    const Doub2 shift{value,value};
    int j=0;
    for(;j+1<n;j+=2){
      Doub2 a,b;
      __builtin_memcpy(&a,to+j,16);
      __builtin_memcpy(&b,from+j,16);
      b+=shift;
      const Bits2 mb=b<a;
      a=__builtin_bit_cast(Doub2,(__builtin_bit_cast(Bits2,b)&mb) | (__builtin_bit_cast(Bits2,a)&~mb));
      __builtin_memcpy(to+j,&a,16);
    }
    for(;j<n;++j)to[j]=min(to[j],value+from[j]);
#else
    for(int j=0;j<n;++j)to[j]=min(to[j],value+from[j]);
#endif
  }''')
a='''        for(int j=0;j<n;++j)
          shortest[i][j]=min(shortest[i][j],x+shortest[k][j]);'''
assert s.count(a)==2
s=s.replace(a,'''        relax_row(shortest[i].data(),shortest[k].data(),n,x);''')
edit('''struct Puzzle {''',(p/'spectral.hpp').read_text()+'''
struct Puzzle {''')
edit('''    const bool shape=AHC022_LAYOUT&&s>=100;
    Levels levels;
    if(shape||AHC022_LOSS)levels.build(delta,s,shape);
    GeometryChange geometry;
    if(shape){''','''    bool shape=(AHC022_LAYOUT||AHC022_FIELD)&&s>=100;
    Levels levels;
    if(shape||AHC022_LOSS)levels.build(delta,s,shape);
    GeometryChange geometry;
    FieldOutcome field;
    if(shape&&AHC022_FIELD){
      field=spectral_field(l,location,offsets,levels,temp,min(deadline,Clock::now()+chrono::milliseconds(160)));
      if(!field.selected&&!AHC022_LAYOUT){
        shape=false;
        if(AHC022_LOSS)levels.build(delta,s,false);
      }
    }
    if(shape&&AHC022_LAYOUT&&!field.selected){''')
edit('''    cerr<<"layout "<<geometry.proposed''','''    cerr<<"field "<<field.selected<<' '<<field.before<<' '<<field.after<<' '<<field.queries_before<<' '<<field.queries_after<<' '<<field.id<<'\\n';
    cerr<<"layout "<<geometry.proposed''')
(p/'candidate.cpp').write_text(s)
