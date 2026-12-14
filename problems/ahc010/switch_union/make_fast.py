#!/usr/bin/env python3
"""Speed-only change: bypass out-of-line std::array indexing in inner scans."""
from pathlib import Path
import sys
s=Path(sys.argv[1]).read_text()
def patch(a,b,count=1):
    global s
    if s.count(a)!=count:raise ValueError(f"unexpected source count {s.count(a)}: {a}")
    s=s.replace(a,b)
patch('  array<array<int,4>,8> segment{};\n  array<array<array<int,2>,2>,8> endpoints{};\n  array<int,8> size{};',
'''  int segment[8][4]{};
  int endpoints[8][2][2]{};
  int size[8]{};''')
patch('      segment[t].fill(-1);','      std::fill_n(segment[t],4,-1);')
patch('        endpoints[t][i]={d,to[t][d]};','        endpoints[t][i][0]=d;endpoints[t][i][1]=to[t][d];')
patch('struct Board {\n  array<int,N> input{}, rotation{}, orientation{}, period{};\n  array<array<int,4>,N> adj{};\n  array<array<int,2>,2*N> edges{};',
'''struct CompactPair {
  int d[2]{};
  [[gnu::always_inline]] inline int& operator[](int i){return d[i];}
  [[gnu::always_inline]] inline int operator[](int i) const{return d[i];}
  [[gnu::always_inline]] inline int* begin(){return d;}
  [[gnu::always_inline]] inline int* end(){return d+2;}
  [[gnu::always_inline]] inline const int* begin() const{return d;}
  [[gnu::always_inline]] inline const int* end() const{return d+2;}
};
struct Board {
  array<int,N> input{}, rotation{};
  int orientation[N]{}, period[N]{};
  int adj[N][4]{};
  CompactPair edges[2*N]{};
  int switch_cells[N]{},switch_count=0;''')
patch('  void initialize() {\n    for(int i=0;i<N;++i){',
      '  void initialize() {\n    switch_count=0;\n    for(int i=0;i<N;++i){\n      if(4<=input[i] && input[i]<=5)switch_cells[switch_count++]=i;')
patch('  array<int,2*N> id, length, end1, end2;\n  array<int,2*N> parent, mass, head, mark;\n  array<int,N> next, root_ref, switches;',
'''  int id[2*N],length[2*N],end1[2*N],end2[2*N];
  int parent[2*N],mass[2*N],head[2*N],mark[2*N];
  int next[N],root_ref[N],switches[N];''')
patch('    id.fill(-1); cnt=0; actual=actual_second=0;',
      '    std::fill_n(id,2*N,-1); cnt=0; actual=actual_second=0;')
patch('      for(int v=0;v<N;++v) if(geo.size[b.orientation[v]]==2){',
      '      for(int k=0;k<b.switch_count;++k){\n        const int v=b.switch_cells[k];',2)
patch('  int find(int a){','  [[gnu::always_inline]] inline int find(int a){')
sys.stdout.write(s)

