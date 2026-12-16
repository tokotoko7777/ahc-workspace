from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('source',type=Path);p.add_argument('output',type=Path)
p.add_argument('--both',type=int,choices=(0,1),default=1);a=p.parse_args()
s=f'#define AHC068_GEOM_DROPS {a.both}\n'+a.source.read_text()
def put(x,y):
 global s
 assert s.count(x)==1,x
 s=s.replace(x,y)
put('''      auto frontier=[&](int p0,bool top,const int8_t* first_help=nullptr){
        std::array<MoveEval,3> best{};''','''      auto frontier=[&](int p0,bool top,const int8_t* first_help=nullptr){
        std::array<MoveEval,4> best{};''')
put('''          const int orth=(d?p0%N:p0/N);
          std::array<uint32_t,7> known{};''','''          const int orth=(d?p0%N:p0/N);
          MoveEval geom[2]{};
          auto plan=[&](const Op& op,int merit,bool primary){
              if(primary)record(q,merit,op);
              if(!top)return;
              if(merit>geom[0].merit){geom[1]=geom[0];geom[0]={q,merit,op};}
              else if(merit>geom[1].merit)geom[1]={q,merit,op};
          };
          std::array<uint32_t,7> known{};''')
put('''            record(q,value,{d?'V':'H',d?l:cross0,d?cross0:l,d?2*diff:span,d?span:2*diff});
          }
        };''','''            plan({d?'V':'H',d?l:cross0,d?cross0:l,d?2*diff:span,d?span:2*diff},value,true);
            if(top&&AHC068_GEOM_DROPS&&wide>=2)for(int side=0;side<2;++side)
              if(chosen[side]>0&&plus[side]<=12){
                int off=side==0?orth:cross0,span2=span-chosen[side];
                plan({d?'V':'H',d?l:off,d?off:l,d?2*diff:span2,d?span2:2*diff},value-plus[side],false);
              }
          }
          if(top&&best[0].q==q)best[3]=geom[1];
        };''')
put('''        bool turns=first[1].q>=0&&((first[0].q/N==p0/N)!=(first[1].q/N==p0/N));
        bool wide_enough=first[0].op.h*first[0].op.w>=8||first[1].op.h*first[1].op.w>=8;
        if(check&&first[1].q>=0&&first[0].merit-first[1].merit<=close&&
            (AHC068_ADM_GATE!=2||turns||wide_enough)){''','''        bool turns=first[1].q>=0&&((first[0].q/N==p0/N)!=(first[1].q/N==p0/N));
        bool wide_enough=first[0].op.h*first[0].op.w>=8||first[1].op.h*first[1].op.w>=8;
        const bool different=first[1].q>=0&&first[0].merit-first[1].merit<=close;
        const bool alternate=first[3].q>=0&&first[0].merit-first[3].merit<=8;
        if(check&&(different||alternate)&&
            (AHC068_ADM_GATE!=2||turns||wide_enough)){''')
put('''          for(int i=0;i<(AHC068_LOOK==1?2:3)&&first[i].q>=0;++i){
            if(first[0].merit-first[i].merit>20&&i>0)continue;''','''          for(int i=0;i<4;++i){
            if(first[i].q<0||(i==2&&AHC068_LOOK==1)||(i==3&&!alternate))continue;
            if(first[0].merit-first[i].merit>20&&i>0)continue;''')
a.output.write_text(s)
