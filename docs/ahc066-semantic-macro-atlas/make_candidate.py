from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'incumbent.cpp').read_text()
def edit(a,b):
    global s
    assert s.count(a)==1,(a[:80],s.count(a))
    s=s.replace(a,b)
edit('''struct Sol{''','''#ifndef AHC066_LINK
#define AHC066_LINK 0
#endif
#ifndef AHC066_CARRY_GROUP
#define AHC066_CARRY_GROUP 0
#endif
#ifndef AHC066_SEMANTIC
#define AHC066_SEMANTIC 0
#endif
#ifndef AHC066_TRACE_PATCH
#define AHC066_TRACE_PATCH 0
#endif
#ifndef AHC066_PATCH_MS
#define AHC066_PATCH_MS 75
#endif
struct Sol{''')
edit('''struct Arc {''',(p/'semantic_atlas.inc').read_text()+'''struct Arc {''')
edit('''          for(int h=0;h<4;++h){
             C best=BIG;int site=-1;auto target=back(b+h);
             for(int u=0;u<w.V;++u){''','''          array<int16_t,1600> source;
          array<uint16_t,1600> arrived;
          int arrived_n=0;
          if constexpr(AHC066_CARRY_GROUP){
             fill_n(source.begin(),w.V,-1);
             for(int u=0;u<w.V;++u){
                 const int v=g[u][3];
                 if(source[v]<0){arrived[arrived_n++]=v;source[v]=u;}
                 else if(d[u]<d[source[v]])source[v]=u;
             }
          }
          for(int h=0;h<4;++h){
             C best=BIG;int site=-1;auto target=back(b+h);
             if constexpr(AHC066_CARRY_GROUP)for(int i=0;i<arrived_n;++i){
                const int v=arrived[i],u=source[v];
                const C val=code(int(d[u])+len+4,int(d[u])+len+2)+conv(target[v]);
                if(pair{val,u}<pair{best,site})best=val,site=u;
             }
             else for(int u=0;u<w.V;++u){''')
edit(''' Nav(const World& world,string s):w(world),word(move(s)),len(word.size()),root(w.at(0,word)),g(w.base),offs(w.V+1){''',''' Nav(const World& world,string s,const vector<uint16_t>* transform=nullptr):
     w(world),word(move(s)),len(word.size()),root(transform?(*transform)[0]:w.at(0,word)),g(w.base),offs(w.V+1){''')
edit('''     g[p][3]=w.at(p,word);''','''     g[p][3]=transform?(*transform)[p]:w.at(p,word);''')
edit(''' C eval(const vector<int>& ord,Sol* sample=nullptr)const{
    const auto p=stops(ord);''',''' using Block=array<array<C,4>,4>;
 mutable vector<Block> delivery_table;
 mutable vector<uint8_t> delivery_ready;
 const Block& block(int from,int to)const{
    if(delivery_ready.empty()){
      delivery_ready.resize(w.m*w.m);
      delivery_table.resize(w.m*w.m);
    }
    const int key=from*w.m+to;
    auto& mat=delivery_table[key];
    if(!delivery_ready[key]){
      delivery_ready[key]=1;
      const int a=4*(1+w.m+from),y=4*(1+w.m+to),x=4*(1+to);
      C in[4][4],carry[4][4];
      for(int i=0;i<4;++i)for(int j=0;j<4;++j)in[i][j]=d(a+i,x+j),carry[i][j]=d(x+i,y+j);
      for(int u=0;u<4;++u)for(int v=0;v<4;++v){
        C best=BIG;
        for(int h=0;h<4;++h)best=min(best,in[u][h]+carry[h][v]+code(2,2));
        mat[u][v]=best;
      }
    }
    return mat;
 }
 C fast_eval(const vector<int>& ord)const{
    C old[4],next[4];
    for(int i=0;i<4;++i)old[i]=initial_delivery(ord[0],i);
    for(int k=1;k<int(ord.size());++k){
      const auto& l=block(ord[k-1],ord[k]);
      for(int j=0;j<4;++j)
        next[j]=min(min(old[0]+l[0][j],old[1]+l[1][j]),min(old[2]+l[2][j],old[3]+l[3][j]));
      copy_n(next,4,old);
    }
    return *min_element(old,old+4);
 }
 C eval(const vector<int>& ord,Sol* sample=nullptr)const{
    if constexpr(AHC066_LINK)if(!sample)return fast_eval(ord);
    const auto p=stops(ord);''')
edit('''        auto& l=link[a*m+t];
        for(int u=0;u<4;++u)for(int v=0;v<4;++v){''','''        auto& l=link[a*m+t];
        if constexpr(AHC066_LINK){
           l=block(a,t);
           for(const auto& z:l)for(C x:z)lo=min(lo,x);
        }else for(int u=0;u<4;++u)for(int v=0;v<4;++v){''')
edit('''int main(){
  ios::sync_with_stdio(false);cin.tie(nullptr);''',(p/'trace_patch.inc').read_text()+'''
#ifndef AHC066_NO_MAIN
int main(){
  ios::sync_with_stdio(false);cin.tie(nullptr);''')
edit('''  const auto stop=begun+chrono::milliseconds(AHC066_MS);''','''  const auto hard_stop=begun+chrono::milliseconds(AHC066_MS);
  const auto stop=hard_stop-chrono::milliseconds(AHC066_TRACE_PATCH?AHC066_PATCH_MS:0);''')
edit('''  auto dict=choices(w,lit);
  vector<unique_ptr<Nav>> top;''','''  auto dict=choices(w,lit);
  unique_ptr<SemanticAtlas> atlas;
  if constexpr(AHC066_SEMANTIC||AHC066_TRACE_PATCH)atlas=make_unique<SemanticAtlas>(w);
  vector<unique_ptr<Nav>> top;''')
edit('''     ++graphs;
     auto a=make_unique<Nav>(w,dict[i]);
     a->num=i;
     a->refine(rn(x),effort,stop);''','''     const auto seed=rn(x);
     const vector<uint16_t>* transform=nullptr;
     string word=dict[i];
     if constexpr(AHC066_SEMANTIC){
         word=atlas->normalize(word);
         if(word.size()<2&&!top.empty())return;
         if(!atlas->fresh(word)&&!top.empty())return;
         transform=&atlas->apply(word);
     }
     ++graphs;
     auto a=make_unique<Nav>(w,move(word),transform);
     a->num=i;
     a->refine(seed,effort,stop);''')
edit('''  assert(int(out.best.cmd.size())<=w.T&&out.best.exp<=w.T);
  cerr<<"case_score="''','''  int tape_checks=0,tape_win=0;int reordered=0,tape_improve=0;
  if constexpr(AHC066_TRACE_PATCH){
     const string original=out.best.cmd;
     const int original_keys=out.best.cmd.size();
     PoseTape tape(w,original);
     vector<string> roots;
     for(auto& q:top)roots.push_back(q->word);
     for(int i=0;i<min(120,(int)dict.size());++i)roots.push_back(dict[i]);
     vector<string> pool=semantic_pool(w,tape.lit,roots,x);
     unordered_set<string> seen;
     C best=code(out.best.cmd.size(),out.best.exp);
     string chosen;
     const auto tape_stop=hard_stop-chrono::milliseconds(AHC066_TRACE_PATCH==2?19:2);
     for(const auto& old:pool){
        if(Clock::now()>=tape_stop)break;
        const string word=atlas->normalize(old);
        if(word.size()<2||!seen.insert(word).second)continue;
        if(!atlas->fresh(word)&&find(roots.begin(),roots.end(),old)==roots.end())continue;
        const auto& table=atlas->apply(word);
        const C z=tape.optimize(table,word);
        if(z<best&& (z&EXMASK)<=C(w.T)&&(z>>EC)<=C(w.T))best=z,chosen=word;
     }
     tape_checks=tape.checks;
     if(!chosen.empty()){
        Sol sol;
        const auto& g=atlas->apply(chosen);
        assert(tape.optimize(g,chosen,&sol)==best);
        tape_win=out.accept(move(sol),-1,0,chosen,"-");
        tape_improve=original_keys-out.best.cmd.size();
        if constexpr(AHC066_TRACE_PATCH==2)if(Clock::now()<hard_stop-chrono::milliseconds(4)){
           Nav nav(w,chosen,&g);
           if(!top.empty())nav.order=top[0]->order,nav.best=nav.eval(nav.order);
           nav.refine(rn(x),650,hard_stop);
           if(Clock::now()<hard_stop-chrono::milliseconds(2))nav.task_beam(20,1,hard_stop);
           Sol out2;nav.eval(nav.order,&out2);
           reordered=out.accept(move(out2),-1,0,chosen,"-");
        }
     }
  }
  assert(int(out.best.cmd.size())<=w.T&&out.best.exp<=w.T);
  cerr<<"case_score="''')
edit('''<<" swinners="<<swinners<<" nestwins="<<nestwins<<"\\n";''','''<<" swinners="<<swinners<<" nestwins="<<nestwins
      <<" tape_checks="<<tape_checks<<" tape_win="<<tape_win<<" tape_improve="<<tape_improve<<" reordered="<<reordered
      <<" transform_maps="<<(atlas?atlas->maps:0)<<" semantic_eq="<<(atlas?atlas->eq_checks:0)
      <<" semantic_dups="<<(atlas?atlas->duplicates:0)<<" semantic_shorter="<<(atlas?atlas->shorter:0)<<"\\n";''')
s+='\n#endif\n'
(p/'candidate.cpp').write_text(s)
