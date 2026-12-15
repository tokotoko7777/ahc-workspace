from pathlib import Path
P=Path(__file__).resolve().parent
src=(P/'adaptive.cpp').read_text()
src=src.replace('#ifndef AHC054_SWITCH','#ifndef AHC054_MULTI\n#define AHC054_MULTI 1\n#endif\n#ifndef AHC054_SWITCH',1)
src=src.replace('Clock::time_point cutoff,int epochs=30) {','Clock::time_point cutoff,int epochs=30,vector<vector<int>>* alternatives=nullptr) {',1)
src=src.replace('if(tail==target&&current.size()>best.size()){\n      if(reverse)ranges::reverse(current);\n      best=current;','Sentinel never',0)
# Keep all 30 existing trials; collect paths at essentially no search expense.
old='''if(tail==target&&current.size()>best.size()){
      if(reverse)ranges::reverse(current);
      best=current;
    }'''
assert old in src
src=src.replace(old,'''if(tail==target){
      if(reverse)ranges::reverse(current);
      if(alternatives)alternatives->push_back(current);
      if(current.size()>best.size())best=current;
    }''')
src=src.replace('Clock::time_point cutoff,Report& met,vector<vector<char>>* bank=nullptr) {','''Clock::time_point cutoff,Report& met,vector<vector<char>>* bank=nullptr,
                           const vector<vector<int>>* alternate=nullptr) {''')
src=src.replace('auto put=[&](vector<char> board,int style,int kind,int len,int detour) {','auto put=[&](vector<char> board,int style,int kind,int len,int detour,int pathlen=-1) {')
src=src.replace('if(!tree(p,board,int(spine.size())-1))abort();','if(!tree(p,board,pathlen<0?int(spine.size())-1:pathlen))abort();')
src=src.replace('int kinds_added=0;','''vector<vector<int>> paths;
  vector<vector<char>> fingerprints;
  if(alternate){
    auto sorted=*alternate;
    stable_sort(sorted.begin(),sorted.end(),[](auto& u,auto& v){return u.size()>v.size();});
    fingerprints.push_back(base);
    for(auto& a:sorted){
      if(a.size()*100<spine.size()*75||paths.size()==7)break;
      vector<char> sig(z);
      for(int v:a)sig[v]=1;
      bool diverse=true;
      for(const auto& f:fingerprints){
        int diff=0;
        for(int v=0;v<z;++v)diff+=f[v]!=sig[v];
        if(diff*7<int(spine.size())){diverse=false;break;}
      }
      if(diverse){fingerprints.push_back(move(sig));paths.push_back(a);}
    }
  }
  int kinds_added=0;''')
src=src.replace('auto board=base;\n    int kind=0,total_pair=0,detour=0;', '''auto board=base;
    int kind=0,total_pair=0,detour=0;
    if(!paths.empty()&&s%2==1){
      const auto& other=paths[(s/2)%paths.size()];
      fill(board.begin(),board.end(),0);
      for(int v:other)board[v]=1;
      fill_board(p,other,board,s+1,s%3!=0);
      put(move(board),s+1,3,other.size(),0,int(other.size())-1);
      continue;
    }''')
src=src.replace('const auto spine=flat_trail(p,begin+chrono::milliseconds(280));', '''vector<vector<int>> alternate;
  const auto spine=flat_trail(p,begin+chrono::milliseconds(280),30,AHC054_MULTI?&alternate:nullptr);''')
src=src.replace('fold54::choose(p,spine,base,plan_end,meta,&bank);','fold54::choose(p,spine,base,plan_end,meta,&bank,AHC054_MULTI?&alternate:nullptr);')
src=src.replace('vector<vector<char>> bank;','vector<vector<char>> bank;')
src=src.replace('#define AHC054_SWITCH 1','#define AHC054_SWITCH 0')
(P/'spines.cpp').write_text(src)
