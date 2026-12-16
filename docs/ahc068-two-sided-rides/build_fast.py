from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('src',type=Path);p.add_argument('out',type=Path)
p.add_argument('--rolling',type=int,choices=(0,1,2),default=0)
p.add_argument('--diag',type=int,choices=(0,1),default=1)
a=p.parse_args();s=a.src.read_text()
def put(x,y):
 global s
 assert s.count(x)==1,x
 s=s.replace(x,y)
put('  array<vector<int>,V> adj;', '''  array<vector<int>,V> adj;
  array<array<uint32_t,N-1>,2> orth_walls{};
  mutable I64_placeholder pair_count=0;'''.replace('I64_placeholder','long long'))
put('''    for(auto& s:south)cin>>s;
    auto edge=''', '''    for(auto& s:south)cin>>s;
    for(int j=0;j<N-1;++j)for(int i=0;i<N;++i){
      if(east[i][j]=='1')orth_walls[1][j]|=1u<<i;
      if(south[j][i]=='1')orth_walls[0][j]|=1u<<i;
    }
    auto edge=''')
put('''        const auto delta=[&](int a,int b){
          int u=at[a],v=at[b],z;''','''        const auto delta=[&](int a,int b){
          if constexpr(AHC068_TIMING_DIAG)++pair_count;
          int u=at[a],v=at[b],z;''')
put('''          auto line=[&](int j,int l){
            const int start=d?l*N+j:j*N+l;
            int result=0;
            for(int i=0;i<diff;++i){
              const int a=start+i*step;result+=delta(a,a+diff*step);
            }
            return result;
          };''','''          std::array<uint32_t,7> known{};
          int value[7][N],previous_start[7]{-50,-50,-50,-50,-50,-50,-50},previous_sum[7]{};
          auto line=[&](int j,int l){
            const int base=d?j:j*N;
            auto direct=[&]{
              int result=0;
              for(int i=l;i<l+diff;++i){const int a=base+i*step;result+=delta(a,a+diff*step);}
              return result;
            };
            if(!AHC068_SHIFT_CACHE||diff==1||limits->first==limits->second)return direct();
            const int index=j-orth+3;assert(index>=0&&index<7);
            auto at_shift=[&](int i){
              if(!(known[index]&(1u<<i))){
                const int a=base+i*step;
                known[index]|=1u<<i;
                value[index][i]=delta(a,a+diff*step);
              }
              return value[index][i];
            };
            int sum=0,prev=previous_start[index];
            if(AHC068_SHIFT_CACHE==1&&l>=prev&&l-prev<diff/2+1){
              sum=previous_sum[index];
              for(int i=prev;i<l;++i)sum+=at_shift(i+diff)-at_shift(i);
            }else for(int i=l;i<l+diff;++i)sum+=at_shift(i);
            previous_start[index]=l;previous_sum[index]=sum;
            return sum;
          };''')
put('''                bool cross=true;
                for(int x=l;x<l+2*diff&&cross;++x)
                  cross=(d?east[x][j-(sign>0)]:south[j-(sign>0)][x])=='0';
                if(!cross)break;''','''                if((orth_walls[d][j-(sign>0)]>>l)&((1u<<(2*diff))-1u))break;''')
put('''          for(auto [cell,from]:array<pair<int,int>,2>{{{a,b},{b,a}}}){''','''          if constexpr(AHC068_TIMING_DIAG)for(auto [cell,from]:array<pair<int,int>,2>{{{a,b},{b,a}}}){''')
put('''          previous_cards[at[a]]=stamp;previous_cards[at[b]]=stamp;''','''          if constexpr(AHC068_TIMING_DIAG){previous_cards[at[a]]=stamp;previous_cards[at[b]]=stamp;}''')
put('''<<" stripes="<<p.work''','''<<" pair_delta="<<p.pair_count<<" stripes="<<p.work''')
a.out.write_text(f'#define AHC068_SHIFT_CACHE {a.rolling}\n#define AHC068_TIMING_DIAG {a.diag}\n'+s)
