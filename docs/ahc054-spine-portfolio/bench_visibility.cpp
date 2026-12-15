#define main wrap_main54
#include "visibility_core.cpp"
#undef main
struct Stat54 {long long ns[2]{}, tests=0,prefix=0,possible=0,entire=0;};
int main(int argc,char** argv){
  Stat54 sums[2];
  for(int f=1;f<argc;++f){
    ifstream in(argv[f]);assert(in);
    auto* save=cin.rdbuf(in.rdbuf());Problem p;p.read();cin.rdbuf(save);
    auto deadline=Clock::now()+chrono::seconds(70);
    vector<vector<int>> pool;
    auto best=flat_trail(p,deadline,30,&pool);
    const int z=p.n*p.n;
    vector<char> control(z);
    for(int v:best)control[v]=1;
    p.spurs(best,control);
    vector<vector<char>> same,other;
    for(int t=0;t<6;++t){
      vector<char> board(z);
      for(int v:best)board[v]=1;
      fold54::fill_board(p,best,board,t+2,t%2==0);
      same.push_back(move(board));
    }
    sort(pool.begin(),pool.end(),[](auto& a,auto& b){return a.size()>b.size();});
    for(auto& a:pool)if(a!=best&&other.size()<6){
      vector<char> board(z);
      for(int v:a)board[v]=1;
      fold54::fill_board(p,a,board,int(other.size())+3,int(other.size())%2);
      other.push_back(move(board));
    }
    Fictional sim(p),reference(p);
    vector<int> tape(z);
    iota(tape.begin(),tape.end(),0);
    mt19937 rnd(542783+f);
    auto id=[&](int v){return (v/sim.w-1)*p.n+(v%sim.w-1);};
    for(int r=0;r<5;++r){
      shuffle(tape.begin(),tape.end(),rnd);
      for(int g=0;g<2;++g){
        auto& pool=g?other:same;
        auto& stat=sums[g];
        if(pool.empty())continue;
        vector<int> recorded[2];
        for(int swap=0;swap<2;++swap){
          int arm=(r+swap+g)&1;
          auto start=Clock::now();
          Fictional::MotionTrace trace;
          int steps=(arm?sim:reference).evaluate(control,tape,deadline,nullptr,-1,-1,nullptr,-1,arm?&trace:nullptr);
          assert(steps>0);
          for(auto& board:pool){
            int score;
            if(arm==0)score=reference.evaluate(board,tape,deadline);
            else {
              int s=INT_MAX;
              for(int v=0;v<z;++v)if(board[v]!=control[v])s=min(s,trace.seen_at[sim.pad[v]]);
              ++stat.tests;
              stat.prefix+=min(s,steps);
              // This denominator counts exactly the replay that is being optimized.
              if(s==INT_MAX){score=steps;++stat.entire;}
              else{
                vector<char> vision(z);
                for(int v=0;v<z;++v)if(trace.seen_at[sim.pad[v]]<s)vision[v]=1+!board[v];
                vector<int> tail(tape.begin()+trace.cursor[s],tape.end());
                int to=trace.target[s],pos=trace.position[s];
                const int remaining=sim.evaluate(board,tail,deadline,&vision,id(pos),to<0?-1:id(to));
                assert(remaining>=0);
                score=s+remaining;
              }
              stat.possible+=score;
            }
            assert(score>=0);recorded[arm].push_back(score);
          }
          stat.ns[arm]+=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-start).count();
        }
        assert(recorded[0]==recorded[1]);
      }
    }
  }
  for(int i=0;i<2;++i){
    const auto& a=sums[i];
    cout<<(i?"Other spine":"Same spine")<<": "<<a.tests<<" exact scores; "<<a.prefix<<'/'<<a.possible<<" steps shared; "
        <<a.entire<<" full prefix hits; full "<<a.ns[0]/1e6<<" ms, including trace+lookup "<<a.ns[1]/1e6<<" ms\n";
  }
}
