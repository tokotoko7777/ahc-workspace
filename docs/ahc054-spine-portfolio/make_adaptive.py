from pathlib import Path
P=Path(__file__).resolve().parent
src=(P/'geometry.cpp').read_text()
src=src.replace('int evaluate(const vector<char>& cells,const vector<int>& order,Clock::time_point deadline) {','''struct Checkpoint {int turn=-1,pos=-1,goal=-1,ptr=-1; vector<char> public_cells;};
  int evaluate(const vector<char>& cells,const vector<int>& order,Clock::time_point deadline,
               const vector<char>* initial=nullptr,int initial_pos=-1,int initial_target=-1,
               Checkpoint* snapshot=nullptr,int at_step=-1) {''')
src=src.replace('int pos=start,target=-1,at=0;','''int pos=start,target=-1,at=0;
    if(initial){
      pos=pad[initial_pos];target=initial_target>=0?pad[initial_target]:-1;
      for(int i=0;i<p.n*p.n;++i){
        known[pad[i]]=(*initial)[i];
        if((*initial)[i]==2)blocked[pad[i]]=-2;
        if((*initial)[i])assert(cells[i]==((*initial)[i]==1));
      }
      if(target>=0)from(target);
    }''')
src=src.replace('if(pos==goal)return step;','''if(pos==goal)return step;
      if(snapshot&&step==at_step){
        snapshot->turn=step;snapshot->ptr=at;
        for(int i=0;i<p.n*p.n;++i){
          if(pad[i]==pos)snapshot->pos=i;
          if(pad[i]==target)snapshot->goal=i;
          snapshot->public_cells.push_back(known[pad[i]]);
        }
      }''',1)
src=src.replace('Clock::time_point cutoff,Report& met) {','Clock::time_point cutoff,Report& met,vector<vector<char>>* bank=nullptr) {')
src=src.replace('int win=order_index.front();','int win=order_index.front();\n  vector<int> all_fin=order_index;')
src=src.replace('win=order_index.front();\n    if(Clock','win=order_index.front();all_fin=order_index;\n    if(Clock')
src=src.replace('return e.cells;','''if(bank){
    bank->clear();bank->push_back(e.cells);
    for(int i:all_fin)if(i!=win)bank->push_back(all[i].cells);
  }
  return e.cells;''')
src=src.replace('static int act(Clock::time_point begin) {',(P/'adaptive.inc').read_text()+'\nstatic int act(Clock::time_point begin) {',1 if False else -1)
# geometry contains just one act before insertion; preserve static act for compatibility.
s=src.rfind('return act(Clock::now());')
assert s>=0
src=src[:s]+src[s:].replace('return act(Clock::now());','return online54::act(Clock::now());',1)
src=src.replace('#define AHC054_VARIANT 1','#define AHC054_VARIANT 0')
(P/'adaptive.cpp').write_text(src)
