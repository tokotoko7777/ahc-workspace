#define main binding54
#include "adaptive.cpp"
#undef main
int main(int argc,char** argv){
  int strict_checks=0,resume_checks=0,fen=0;
  for(int i=1;i<argc;++i){
    ifstream in(argv[i]);assert(in);
    auto* input=cin.rdbuf(in.rdbuf());Problem p;p.read();cin.rdbuf(input);
    auto root=flat_trail(p,Clock::now()+chrono::seconds(3));
    vector<char> spine(p.n*p.n);
    for(int v:root)spine[v]=1;
    assert(fold54::tree(p,spine,int(root.size())-1));
    auto disk=spine;p.spurs(root,disk);
    for(int style=0;style<24;++style)for(bool near:{false,true}){
      auto board=spine;fold54::Report r;
      auto v=fold54::build_pair(p,root,board,style,near,r);
      if(v.left.empty()){
        assert(board==spine);continue;
      }
      assert(r.pairs==1&&v.md==fold54::md(p,v.left.back(),v.right.back()));
      assert(v.md>=(near?2:9)&&(v.md<=5||!near));
      if(v.wall>=0)assert(!board[v.wall]&&v.md==2);
      assert(abs(v.anchor_l-v.anchor_r)>=34);
      assert(fold54::tree(p,board,int(root.size())-1));
      fold54::fill_board(p,root,board,style,style%2);
      assert(fold54::tree(p,board,int(root.size())-1));
      ++strict_checks;fen+=near;
    }
    mt19937 rng(5487700+i);
    vector<int> tape(p.n*p.n);
    iota(tape.begin(),tape.end(),0);
    Fictional s(p);
    for(int trial=0;trial<12;++trial){
      shuffle(tape.begin(),tape.end(),rng);
      auto deadline=Clock::now()+chrono::seconds(3);
      auto all=s.evaluate(disk,tape,deadline);
      assert(all>0);
      for(int prefix : {0,1,all/4,all/2,all-1}){
        Fictional::Checkpoint cp;
        assert(s.evaluate(disk,tape,deadline,nullptr,-1,-1,&cp,prefix)==all);
        assert(cp.turn==prefix&&cp.pos>=0);
        vector<int> tail(tape.begin()+cp.ptr,tape.end());
        auto remains=s.evaluate(disk,tail,deadline,&cp.public_cells,cp.pos,cp.goal);
        if(remains!=all-prefix)cerr<<i<<' '<<trial<<' '<<prefix<<' '<<remains<<' '<<all<<'\n';
        assert(prefix+remains==all);++resume_checks;
        auto vis=online54::inspect(p,disk,cp.public_cells,cp.pos);
        for(int v:vis.blockers)assert(p.empty[v]&&!cp.public_cells[v]&&!disk[v]);
      }
    }
  }
  cout<<"Tree-valid induced paired tracks "<<strict_checks<<", folded "<<fen<<", replay continuations exact "<<resume_checks<<'\n';
}
