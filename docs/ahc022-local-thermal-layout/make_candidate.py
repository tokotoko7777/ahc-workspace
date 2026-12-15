from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'incumbent.cpp').read_text()
def edit(a,b):
    global s
    assert s.count(a)==1,(a[:100],s.count(a))
    s=s.replace(a,b)
edit('namespace cycle_rebuild {','''#ifndef AHC022_LAYOUT
#define AHC022_LAYOUT 0
#endif
#ifndef AHC022_LAYOUT_STEPS
#define AHC022_LAYOUT_STEPS 14000
#endif
#ifndef AHC022_LOSS
#define AHC022_LOSS 0
#endif
#ifndef AHC022_EXTRA_RISK
#define AHC022_EXTRA_RISK 0
#endif
namespace cycle_rebuild {''')
edit('''struct Puzzle {''',(p/'thermal_tools.hpp').read_text()+'''
struct Puzzle {''')
edit('''  int l,n,s,used=0;''','''  int l,n,s,used=0;long long query_cost=0;''')
edit('''    ++used;
    cout<<i''','''    ++used;query_cost+=100*(10+abs(y)+abs(x));
    cout<<i''')
edit('''    placement();
    vector<double> odds(MAXTEMP+1);''','''    const bool shape=AHC022_LAYOUT&&s>=100;
    Levels levels;
    if(shape||AHC022_LOSS)levels.build(delta,s,shape);
    GeometryChange geometry;
    if(shape){
      geometry=shape_temperatures(l,fixed,location,offsets,levels,temp,min(deadline,Clock::now()+chrono::milliseconds(240)));
      // Recompute the free harmonic field, while preserving actual measured cells.
      smooth(fixed);
    }
    long long denominator=100000;
    if(AHC022_LOSS)for(int y=0;y<l;++y)for(int x=0;x<l;++x){
      const long long a=temp[cell(y,x)]-temp[cell(y+1,x)],b=temp[cell(y,x)]-temp[cell(y,x+1)];
      denominator+=a*a+b*b;
    }
    RepeatedChannel repeats(levels);
    vector<array<uint8_t,32>> signature(n);
    if(shape)for(int i=0;i<n;++i)for(int b=0;b<d;++b){
      const int v=temp[location[i][b]];
      const int a=find(levels.t.begin(),levels.t.end(),v)-levels.t.begin();
      assert(a<levels.k);
      signature[i][b]=a;
    }
    else if(AHC022_LOSS)for(int i=0;i<n;++i)for(int b=0;b<d;++b)signature[i][b]=(code[i]>>b)&1;
#ifdef AHC022_LOSS_TRACE
    cerr<<"layout "<<geometry.proposed<<' '<<geometry.kept<<' '<<geometry.local_delta<<' '
        <<geometry.old_nearest<<' '<<geometry.new_nearest<<' '<<geometry.similarity_debt<<'\\n';
#endif
    placement();
    vector<double> odds(MAXTEMP+1);''')
edit('''      for(int j=0;j<n;++j)
        if((code[j]>>b)&1)cost[i][j]+=odds[z];''','''      if(shape){
        for(int j=0;j<n;++j)cost[i][j]-=levels.logp[signature[j][b]][z];
      } else {
        for(int j=0;j<n;++j)if((code[j]>>b)&1)cost[i][j]+=odds[z];
      }''')
edit('''    constexpr double cap=28, risk_limit=0.00020346836901064417;''','''    constexpr double cap=28, risk_limit=AHC022_EXTRA_RISK?0.0000371703186841207:0.00020346836901064417;''')
edit('''    struct Choice {double risk, gain; int row,bit,group;};''','''    struct Choice {double risk, gain; int row,bit,group;int calls=1;};
    int oracle_groups=0,oracle_repeated=0,oracle_passed=0,oracle_stopped=0;''')
edit('''      int count=0;
      for(int i=0;i<n;++i){''','''      int count=0;
      array<int,cycle_rebuild::MAXN> partner;partner.fill(-1);
      array<double,cycle_rebuild::MAXN> second;second.fill(cap);
      if constexpr(AHC022_LOSS>0)for(int i=0;i<n;++i){
        double best=cap;
        for(int j=0;j<n;++j)if(i!=j){
          const double g=gap.forcing(i,j,cap);
          if(g<best){second[i]=best;best=g;partner[i]=j;}
          else second[i]=min(second[i],g);
        }
      }
      array<bool,cycle_rebuild::MAXN> assigned{};
      if constexpr(AHC022_LOSS>0)for(int i=0;i<n;++i){
        const int j=partner[i];
        if(j<=i||partner[j]!=i)continue;
        const int a=m.exit[i],b=m.exit[j];
        const double margin=max(0.0,cost[i][b]+cost[j][a]-cost[i][a]-cost[j][b]);
        if(margin>16.0||min(second[i],second[j])<margin+4.5)continue;
        // Further hypotheses are only suppressed in this heuristic margin
        // test. The conditional two-hypothesis calculation itself is exact
        // for one probe under the stated rounded/clipped channel.
        ++oracle_groups;
        const long long spent=denominator+query_cost;
        const double prior=1/(1+exp(margin));
        const double base=two_assignment_score(spent,prior);
        double best=0;
        Choice chosen{};
        for(int who:{i,j})for(int off=0;off<d;++off){
          const int own=signature[m.exit[who]][off],other=signature[m.exit[who==i?j:i]][off];
          if(own==other)continue;
          const bool ascending=own<other;
          const int lo=min(own,other),hi=max(own,other);
          const auto [y,x]=offsets[off];
          const int price=100*(10+abs(y)+abs(x));
          for(int k:{1,2,4}){
            if(used+k>query_cap|| (AHC022_LOSS==1&&k>1))continue;
            const double wrong=repeats.wrong(lo,hi,ascending?margin:-margin,k);
            const double gain=(two_assignment_score(spent+price*k,wrong)-base)/k;
            if(gain>best)best=gain,chosen={exp(-margin),gain,who,off,i,k};
          }
        }
        if(best>0){
          ++oracle_passed;
          assigned[i]=assigned[j]=true;
          choices[count++]=chosen;
        } else if((AHC022_LOSS==2||AHC022_LOSS==4)&&margin>0.5&&!AHC022_FIXED_QUERY_MULT){
          // At high noise the one-step option value can be misleading; mode
          // 2/4 uses the repeated score, and is compared separately.
          ++oracle_stopped;
          assigned[i]=assigned[j]=true;
        }
      }
      for(int i=0;i<n;++i){
        if(assigned[i])continue;''')
edit('''          const double p=side/norm;
          double gain=(p)*(other/norm)/(price*(1+0.32*seen[i][b]));''','''          const double p=side/norm;
          double gain=(p)*(other/norm)/(price*(1+0.32*seen[i][b]));
          if(shape){
            array<double,Levels::K> weight{};
            for(int j=0;j<n;++j)weight[signature[m.exit[j]][b]]+=weights[j]/norm;
            double info=0;
            for(int u=0;u<levels.k;++u)for(int v=0;v<u;++v)
              info+=weight[u]*weight[v]*levels.distance[u][v];
            gain=info/(price*(1+0.32*seen[i][b]));
          }''')
# Loop caps are identical; a planned repeat of a question is charged individually.
edit('''        for(int k=0;k<batch&&used<query_cap&&Clock::now()<deadline;++k)
          sample(choices[k].row,choices[k].bit);''','''        for(int k=0,made=0;k<batch&&used<query_cap&&Clock::now()<deadline&&made<24;++k)
          for(int r=0;r<choices[k].calls&&used<query_cap&&Clock::now()<deadline&&made<24;++r){
            if(r)++oracle_repeated;
            sample(choices[k].row,choices[k].bit);++made;
          }''')
edit('''#ifdef AHC022_REBUILD_DIAGNOSTICS
    cerr<<"REBUILD''','''#ifdef AHC022_LOSS_TRACE
    cerr<<"loss "<<oracle_groups<<' '<<oracle_passed<<' '<<oracle_stopped<<' '<<oracle_repeated<<' '<<query_cost<<'\\n';
#endif
#ifdef AHC022_REBUILD_DIAGNOSTICS
    cerr<<"REBUILD''')
(p/'candidate.cpp').write_text(s)
