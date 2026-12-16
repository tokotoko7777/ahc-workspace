from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('output',type=Path)
p.add_argument('--complete',type=int,choices=(0,1),default=1)
a=p.parse_args();s=a.source.read_text();s=f'#define AHC068_COMPLETE_LATERAL {a.complete}\n'+s
def put(x,y):
 global s
 assert s.count(x)==1,x
 s=s.replace(x,y)
put('''          std::array<uint32_t,7> known{};
          int value[7][N],previous_start[7]{-50,-50,-50,-50,-50,-50,-50},previous_sum[7]{};''',
'''          std::array<uint32_t,N> known{};
          int value[N][N],previous_start[N],previous_sum[N]{};
          if(AHC068_SHIFT_CACHE==1)fill_n(previous_start,N,-50);''')
put('''            const int index=j-orth+3;assert(index>=0&&index<7);''','''            const int index=j;''')
put('''              for(int span=1;span<=3;++span){''','''              for(int span=1;span<=(AHC068_COMPLETE_LATERAL?N-1:3);++span){''')
# Without caching previous starts, this version uses the initialized values.
assert '#define AHC068_SHIFT_CACHE 1' in s
a.output.write_text(s)
