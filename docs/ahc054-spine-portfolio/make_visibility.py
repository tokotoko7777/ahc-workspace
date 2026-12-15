from pathlib import Path
import sys
p=Path(__file__).resolve().parent
src=(p/'final_solver.cpp').read_text()
src=src.replace('struct Checkpoint {','struct MotionTrace { vector<int> seen_at,position,target,cursor; };\n  struct Checkpoint {',1)
src=src.replace('Checkpoint* snapshot=nullptr,int at_step=-1) {','Checkpoint* snapshot=nullptr,int at_step=-1,MotionTrace* trace=nullptr) {',1)
src=src.replace('for(int step=0;step<60000;++step) {','''if(trace){
      trace->seen_at.assign(area,INT_MAX);trace->seen_at[start]=-1;
    }
    for(int step=0;step<60000;++step) {''',1)
src=src.replace('if(step%64==0&&Clock::now()>=deadline)return -1;','''if(step%64==0&&Clock::now()>=deadline)return -1;
      if(trace){
        trace->position.push_back(pos);trace->target.push_back(target);trace->cursor.push_back(at);
      }''',1)
src=src.replace('if(open[u])known[u]=1;','''if(trace&&trace->seen_at[u]==INT_MAX)trace->seen_at[u]=step;
        if(open[u])known[u]=1;''',1)
Path(sys.argv[1]).write_text(src)
