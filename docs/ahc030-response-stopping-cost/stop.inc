#ifndef STOP30_MODE
#define STOP30_MODE 0
#endif
namespace stop30 {
constexpr int GC=12,WC=160;
using Mass=array<double,GC>;
struct Leaf{double cost=0.;int guesses=0;};
Leaf leaf(Mass votes,unsigned groups,int maxguess){
    int n=0;double remain=0.;
    for(unsigned mask=groups;mask;mask&=mask-1){votes[n]=votes[countr_zero(mask)];remain+=votes[n++];}
    if(n<=1)return {};
    sort(votes.begin(),votes.begin()+n,greater<double>());
    Leaf out{remain*(n-1),0};
    double wrong=0.;
    for(int i=0;i<min(maxguess,n-1);++i){
        remain=max(0.,remain-votes[i]);wrong+=remain;
        double cost=wrong+remain*(n-i-2);
        if(cost<out.cost)out={cost,i+1};
    }
    return out;
}
struct World{double p;int g;};
struct Bin{int y;array<double,WC> p{};bitset<WC> possible;};
struct Question{
    int pool;bool dig;double price;
    vector<Bin> bins;
};
struct Stat{int calls=0,eligible=0,ok=0,caps=0,disagrees1=0,disagrees2=0,changes=0,newguess=0,newsurvey=0;
 long long nanos=0;} stat;
Question question(const Solver&s,const Belief& b,const Probe&q,int id){
    Question out{id,q.cs.size()==1,q.price,{}};
    vector<int> sums;
    for(int j:b.live){
        int v=0;for(int c:q.cs)v+=b.w[j].w.counts[c];
        sums.push_back(v);
    }
    auto [l,h]=minmax_element(sums.begin(),sums.end());int lo=*l,hi=*h;
    if(out.dig){
        out.bins.resize(hi-lo+1);
        for(int i=lo;i<=hi;++i)out.bins[i-lo].y=i;
        for(int i=0;i<int(sums.size());++i){
            auto& bin=out.bins[sums[i]-lo];bin.p[i]=1.;bin.possible.set(i);
        }
    }else{
        const int k=q.cs.size();const double sigma=sqrt(k*s.eps*(1-s.eps));
        auto mu=[&](int v){return k*s.eps+(1.-2.*s.eps)*v;};
        int outL=max(0,int(floor(mu(lo)-8.*sigma))),outH=int(ceil(mu(hi)+8.*sigma));
        vector<vector<double>> by(hi-lo+1,vector<double>(outH-outL+2));
        for(int x=lo;x<=hi;++x){
            auto& r=by[x-lo];double accu=0.;
            for(int y=outL;y<=outH;++y)accu+=(r[y-outL]=terminal::response(y,mu(x),sigma));
            assert(accu>1.-1.e-12&&accu<1.+1.e-12);
            r.back()=max(0.,1.-accu);
        }
        out.bins.resize(outH-outL+2);
        for(int z=0;z<int(out.bins.size());++z){
            Bin& bin=out.bins[z];bin.y=(z==int(out.bins.size())-1?-1:outL+z);
            for(int i=0;i<int(sums.size());++i){bin.p[i]=by[sums[i]-lo][z];bin.possible.set(i);}
        }
    }
    return out;
}
struct State{
    array<double,WC> p{};
    bitset<WC> possible;
};
struct Branch{Mass by{};unsigned feasible=0;double total=0;};
template <bool NeedCopy>
Branch condition(const vector<World>& w,const State& s,const Bin& b,State* next){
    Branch out;
    if constexpr(NeedCopy)next->possible=s.possible&b.possible;
    for(int i=0;i<int(w.size());++i){
        if(s.possible[i]&&b.possible[i])out.feasible|=1u<<w[i].g;
        double r=s.p[i]*b.p[i];
        if constexpr(NeedCopy)next->p[i]=r;
        out.by[w[i].g]+=r;out.total+=r;
    }
    return out;
}
struct Eval{double cost=0.,stop=0.,survey=0.,guess=0.,proof=0.;};
struct Decision{int act=INT_MIN;Eval base,one,two;bool valid=false;};
Eval add(Eval a,Eval b){return {a.cost+b.cost,a.stop+b.stop,a.survey+b.survey,a.guess+b.guess,a.proof+b.proof};}
Decision evaluate(const vector<World>& worlds,const vector<Question>& q,int groups,int old,int maxguess,
                  double floor_left,Clock::time_point stop){
    const int n=worlds.size();
    State root;
    Mass votes{};
    for(int i=0;i<n;++i){
        votes[worlds[i].g]+=(root.p[i]=worlds[i].p);root.possible.set(i);
    }
    const unsigned full=(1u<<groups)-1;
    const double total=accumulate(votes.begin(),votes.end(),0.);
    auto tail=[&](const State& s,const Branch& in,int last,int left){
        double best=leaf(in.by,in.feasible,left).cost;
        int how=-1;
        if(popcount(in.feasible)<=1)return pair{best,how};
        for(int j=0;j<int(q.size());++j){
            const Question& next=q[j];
            if(last==j&&next.dig)continue;
            double price=next.price*in.total;
            if(price>=best)continue;
            for(const Bin& z:next.bins){
                const auto out=condition<false>(worlds,s,z,nullptr);
                price+=leaf(out.by,out.feasible,left).cost;
                if(price>=best)break;
            }
            if(price<best-1.e-11)best=price,how=j;
            if(Clock::now()>=stop)break;
        }
        return pair{best,how};
    };
    vector<pair<int,pair<Eval,Eval>>> list;list.reserve(q.size()+3);
    for(int c=0;c<int(q.size());++c){
        Eval one{q[c].price*total},two=one;
        const auto& x=q[c];
        for(const Bin& y:x.bins){
            if(Clock::now()>=stop)return {};
            State s;
            const auto v=condition<true>(worlds,root,y,&s);
            if(v.total<=0.)continue;
            auto end=leaf(v.by,v.feasible,maxguess);
            one.cost+=end.cost;
            const auto [f,k]=tail(s,v,c,maxguess);two.cost+=f;
            if(k>=0&&!q[k].dig)two.survey+=v.total;
            if(end.guesses>0&&k<0)two.guess+=v.total;
            if(popcount(v.feasible)==1)one.proof+=v.total,two.proof+=v.total;
            else if(end.guesses>0&&k<0)two.stop+=*max_element(v.by.begin(),v.by.end());
        }
        list.push_back({c,{one,two}});
    }
    vector<int> g(groups);
    iota(g.begin(),g.end(),0);
    stable_sort(g.begin(),g.end(),[&](int a,int b){return votes[a]>votes[b];});
    if(maxguess>0){
       if(old<0&&count(g.begin(),g.begin()+min(groups,2),-1-old)==0)g.insert(g.begin()+min(groups,2),-1-old);
       for(int a=0;a<min(int(g.size()),old<0?3:2);++a){
          const int h=g[a];const unsigned alive=full^(1u<<h);
          Branch z;z.by=votes;z.by[h]=0.;z.total=max(0.,total-votes[h]);z.feasible=alive;
          State s=root;
          for(int j=0;j<n;++j)if(worlds[j].g==h)s.p[j]=0.,s.possible.reset(j);
          const auto [v,k]=tail(s,z,-1,maxguess-1);
          if(Clock::now()>=stop)return {};
          const double extra=z.total+votes[h]*floor_left;
          Eval one{extra+leaf(z.by,alive,maxguess-1).cost,votes[h],0.,votes[h],0.};
          Eval two{extra+v,votes[h],k>=0&&!q[k].dig?z.total:0.,votes[h],0.};
          list.push_back({-1-h,{one,two}});
       }
    }
    auto get=[&](int a){return find_if(list.begin(),list.end(),[&](const auto& x){return x.first==a;});};
    auto it=get(old);assert(it!=list.end());
    auto i1=it,i2=it;
    for(auto u=list.begin();u!=list.end();++u){
        if(u->second.first.cost+1.e-10<i1->second.first.cost)i1=u;
        if(u->second.second.cost+1.e-10<i2->second.second.cost)i2=u;
    }
    ++stat.ok;stat.disagrees1+=i1->first!=old;stat.disagrees2+=i2->first!=old;
    const auto answer=STOP30_MODE==1?i1:i2;
    return {answer->first,it->second.second,i1->second.first,i2->second.second,true};
}
void apply(Solver& s,Belief& b,vector<Probe>& pool,int& k,bool& guess,int& g,int left,double paid,
           Clock::time_point deadline){
    ++stat.calls;
    if(b.live.size()>WC||Clock::now()>=deadline||s.operations+GC+2>2*s.L)return;
    vector<int> group(b.group.size(),-1),ids;
    vector<World> w;
    for(int j:b.live){
        int id=b.w[j].group;
        if(group[id]<0){
            if(int(ids.size())==GC)return;
            group[id]=ids.size();ids.push_back(id);
        }
        w.push_back({b.prob[j],group[id]});
    }
    ++stat.eligible;
    const auto t0=Clock::now();const auto stop=min(deadline,t0+chrono::milliseconds(7));
    vector<Question> q;
    vector<int> seen;
    auto push=[&](int i){
        if(find(seen.begin(),seen.end(),i)!=seen.end())return int(find(seen.begin(),seen.end(),i)-seen.begin());
        auto j=q.size();q.push_back(question(s,b,pool[i],i));seen.push_back(i);return int(j);
    };
    int old=guess?-1-group[g]:push(k),nd=0,ns=0;
    for(int i=0;i<int(pool.size());++i){
        if(pool[i].cs.size()==1){if(nd++<2)push(i);}
        else if(ns++<2)push(i);
        if(nd>=2&&ns>=2)break;
    }
    const Decision d=evaluate(w,q,ids.size(),old,left,max(0.,1./s.n-paid),stop);
    stat.nanos+=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-t0).count();
    if(!d.valid){++stat.caps;return;}
    if(d.act!=old){
        auto enc=[](double x){return llround(x*1.e6);};
        cout<<"#STP "<<s.operations<<' '<<ids.size()<<' '<<w.size()<<' '
            <<(old<0?0:q[old].dig?1:2)<<' '<<(d.act<0?0:q[d.act].dig?1:2)<<' '
            <<enc(d.base.cost)<<' '<<enc(d.two.cost)<<' '<<enc(d.one.cost)<<' '
            <<enc(d.base.proof)<<' '<<enc(d.two.proof)<<' '<<enc(d.base.survey)<<' '<<enc(d.two.survey)
            <<' '<<enc(d.base.stop)<<' '<<enc(d.two.stop)<<'\n';
        if constexpr(STOP30_MODE!=0){
            ++stat.changes;
            guess=d.act<0;
            if(guess){g=ids[-1-d.act];++stat.newguess;}
            else{k=q[d.act].pool;stat.newsurvey+=pool[k].cs.size()>1;}
        }
    }
}
void report(){
    cout<<"#STOPS "<<stat.calls<<' '<<stat.eligible<<' '<<stat.ok<<' '<<stat.caps<<' '<<stat.disagrees1<<' '
        <<stat.disagrees2<<' '<<stat.changes<<' '<<stat.newguess<<' '<<stat.newsurvey<<' '<<stat.nanos/1000<<'\n';
}
}
