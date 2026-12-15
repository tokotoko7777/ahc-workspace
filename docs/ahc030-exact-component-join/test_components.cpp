#define AHC030_TEST
#include "candidate.cpp"
using component30::Dist;using component30::Vector;
struct Raw{int n=0;Mask maybe,certain;vector<Vector> counts;vector<terminal::Assignment> list;};
Raw brute(const Solver&s,const terminal::Component& c) {
    Raw q;q.certain.set();q.counts.resize(c.var.size());
    for(int i=0;i<int(c.var.size());++i)q.counts[i].assign(s.shapes[c.var[i]].pos.size(),0);
    terminal::Assignment a{};vector<int> stat(c.cons.size());
    auto iter=[&](auto&& self,int k,Mask o)->void{
        if(k==(int)c.var.size()){
            for(int j=0;j<int(stat.size());++j)if(stat[j]!=c.cons[j].remaining)return;
            ++q.n;q.maybe|=o;q.certain&=o;q.list.push_back(a);
            for(int i=0;i<k;++i)q.counts[i][a[i]]+=1;return;
        }
        const int f=c.var[k];const auto&v=s.shapes[f].pos;
        for(int z=0;z<int(v.size());++z)if(v[z].active){
            a[k]=z;
            for(int j=0;j<int(stat.size());++j)if((c.cons[j].variables>>f)&1)stat[j]+=v[z].mask[c.cons[j].cell];
            self(self,k+1,o|v[z].mask);
            for(int j=0;j<int(stat.size());++j)if((c.cons[j].variables>>f)&1)stat[j]-=v[z].mask[c.cons[j].cell];
        }
    };
    iter(iter,0,Mask{});
    return q;
}
void compare(const Solver&s,const terminal::Component& c,const signatures30::Exact& q,const Raw& slow,Clock::time_point end) {
    assert(q.complete&&q.count==slow.n&&q.certain==slow.certain&&q.possible==slow.maybe);
    vector<terminal::Assignment> a;
    assert(signatures30::placements(q,[&](const auto& v){a.push_back(v);return true;},end));
    vector<terminal::Assignment> b=slow.list;sort(a.begin(),a.end());sort(b.begin(),b.end());assert(a==b);
    signatures30::Weight w(s.m);signatures30::probabilities(s,q,w);
    for(int i=0;i<int(c.var.size());++i){
        const int f=c.var[i];
        for(int j=0;j<int(w[f].size());++j)assert(abs(w[f][j]*slow.n-slow.counts[i][j])<=1e-9);
    }
}
template<class F> double seconds(F&& f){auto t=Clock::now();f();return chrono::duration<double>(Clock::now()-t).count();}
int main(int argc,char**argv){
    mt19937 rnd(852017);
    if(argc==1){
        int conv=0,checked=0,bucket=0,aborted=0,weighted=0;double slow=0.,fast=0.;
        auto end=Clock::now()+chrono::seconds(150);
        for(int t=0;t<1600;++t){
            int k=2+rnd()%6,x=10*k;vector<Dist> h(k);Vector L(x+10);
            for(auto& v:h){
                v.first=rnd()%5;v.mass.resize(2+rnd()%3);
                for(double&w:v.mass)w=.001+rnd()%100;
                double q=accumulate(v.mass.begin(),v.mass.end(),0.);for(double&w:v.mass)w/=q;
            }
            for(double &v:L)v=(rnd()%1200)/1393.;
            auto a=component30::messages(h,L);
            vector<Vector> b;for(auto&v:h)b.emplace_back(v.mass.size());
            for(int i=0;i<k;++i)for(int j=0;j<int(h[i].mass.size());++j){
                auto dfs=[&](auto&& f,int at,int x,double w)->double{
                    if(at==k)return w*L[x];
                    if(at==i)return f(f,at+1,x+j+h[at].first,w);
                    double r=0;
                    for(int j=0;j<int(h[at].mass.size());++j)r+=f(f,at+1,x+j+h[at].first,w*h[at].mass[j]);
                    return r;
                };
                b[i][j]=dfs(dfs,0,0,1.);
                assert(abs(b[i][j]-a[i][j])<1e-11);
            }
            ++conv;
        }
        for(int t=0;t<360;++t){
            vector<Dist> h(8+rnd()%14);Vector L(1500);
            for(auto& d:h){
                d.first=rnd()%14;d.mass.resize(8+rnd()%25);
                for(double &x:d.mass)x=(20+rnd()%500)/(1000.*d.mass.size());
            }
            for(double& x:L)x=(1+rnd()%100)/112.;
            vector<Vector> a,b;
            for(int j=0;j<2;++j){
                if((j+t)%2)slow+=seconds([&](){a=component30::messages(h,L,true);});
                else fast+=seconds([&](){b=component30::messages(h,L);});
            }
            for(int j=0;j<int(a.size());++j)for(int i=0;i<int(a[j].size());++i)
                assert(abs(a[j][i]-b[j][i])<1e-15+abs(a[j][i])*1e-10);
        }
        for(int t=0;t<2400;++t){
            Solver s;s.n=6;s.L=36;s.m=2+rnd()%6;s.eps=.11;
            s.shapes.resize(s.m);s.observed.fill(-1);
            array<int,Limit> true_count{};
            for(auto& x:s.shapes){
                int k=2+rnd()%4;
                for(int i=0;i<k;++i){
                    Placement p;int c=rnd()%s.L;
                    p.cells.push_back(c);p.mask[c]=1;++x.cover[c];
                    if(c%s.n+1<s.n&&rnd()%2){p.cells.push_back(c+1);p.mask[c+1]=1;++x.cover[c+1];}
                    ++x.active_count;x.pos.push_back(move(p));
                }
                for(int c:x.pos[rnd()%x.pos.size()].cells)++true_count[c],++s.total;
            }
            for(int r=0;r<2+int(rnd()%18);++r){
                int c=rnd()%s.L;s.observed[c]=true_count[c];
            }
            s.propagate(end);
            auto z=terminal::separate(s);
            signatures30::Memo m;
            vector<shared_ptr<const signatures30::Exact>> parts;
            vector<vector<terminal::Assignment>> expected;
            long long product=1;
            for(const auto& c:z){
                auto a=m.get(s,c,end,1000000);
                auto f=m.get(s,c,end,1000000);
                if(c.var.size()>1){assert(a.get()==f.get());++bucket;}
                auto b=brute(s,c);
                compare(s,c,*a,b,end);++checked;
                parts.push_back(a);expected.push_back(b.list);product*=b.n;
                if(c.var.size()>1){auto r=signatures30::meet(s,c,end,1);assert(!r.complete);++aborted;}
            }
            if(product>1&&product<=900){
                auto w=signatures30::expand(s,parts,900,end);
                assert(int(w.w.size())==product);
                for(const auto& x:w.w)for(int c=0;c<s.L;++c)if(s.observed[c]>=0)assert(x.w.counts[c]==s.observed[c]);
                ++weighted;
            }
        }
        int trees=0;
        for(int t=0;t<260;++t){
            constexpr int C=8;const int m=2+rnd()%7;vector<weightedcut30::Block> rows(m);
            for(int j=0;j<m;++j){
                rows[j].weight=1+(rnd()%30);
                for(int c=0;c<C;++c){int v=rnd()%3;rows[j].counts[c]=v;rows[j].support[c]=v>0;}
            }
            bool can=t%3!=0;
            weightedcut30::Tree z(rows,C,can,end);
            auto a=z.plan();vector<double> f(1<<m,1e99);f[0]=0.;
            for(unsigned v=1;v<f.size();++v){
                vector<Mask> group;vector<unsigned> ids;
                double sum=0.;
                for(unsigned j=v;j;j&=j-1){
                    int i=countr_zero(j);sum+=rows[i].weight;
                    auto p=find(group.begin(),group.end(),rows[i].support);
                    if(p==group.end())group.push_back(rows[i].support),ids.push_back(1u<<i);else ids[p-group.begin()]|=1u<<i;
                }
                if(group.size()==1){f[v]=0.;continue;}
                if(can)for(unsigned i:ids){
                    double w=0.;for(unsigned p=v&~i;p;p&=p-1)w+=rows[countr_zero(p)].weight;
                    f[v]=min(f[v],w+f[v&~i]);
                }
                for(int c=0;c<C;++c){
                    array<unsigned,3>b{};
                    for(unsigned j=v;j;j&=j-1){int i=countr_zero(j);b[rows[i].counts[c]]|=1u<<i;}
                    double z=sum;bool ok=true;
                    for(auto b:b){if(v==b){ok=false;break;}z+=f[b];}
                    if(ok)f[v]=min(f[v],z);
                }
            }
            assert(abs(a.cost-f.back())<1e-8);++trees;
        }
        cout<<"Convolution messages vs full products "<<conv<<"; whole-polynomial reference work 360: "<<slow*1000<<" -> "<<fast*1000<<" ms\n";
        cout<<"Exact count, proof, domain marginals and assignments "<<checked<<"; multi-field cache "<<bucket
            <<"; bounded aborts "<<aborted<<"; global expansion "<<weighted<<"\n";
        cout<<"Weighted exact drill/guess trees "<<trees<<"\n";
    }else{
        double slow=0,fast=0;int checks=0,hits=0;
        auto end=Clock::now()+chrono::seconds(400);
        for(int i=1;i<argc;++i){
            ifstream in(argv[i]);auto *v=cin.rdbuf(in.rdbuf());Solver s;s.read();
            for(int j=0;j<2*s.m;++j){int v;cin>>v;}
            vector<int> hidden(s.L);for(int& a:hidden)cin>>a;cin.rdbuf(v);
            signatures30::Memo memo;
            for(int step=0;step<min(78,s.L-1);++step){
                s.propagate(end);
                for(auto& c:terminal::separate(s))if(c.var.size()>1){
                    shared_ptr<const signatures30::Exact> f;signatures30::Exact g;
                    for(int j=0;j<2;++j){
                        if((i+step+j)%2)slow+=seconds([&](){g=signatures30::meet(s,c,end);});
                        else fast+=seconds([&](){int a=signatures30::met.hit+signatures30::met.failhit;f=memo.get(s,c,end);hits+=signatures30::met.hit+signatures30::met.failhit-a;});
                    }
                    assert(f->complete==g.complete&&f->count==g.count);
                    if(g.complete)assert(f->possible==g.possible&&f->certain==g.certain&&f->mass==g.mass);
                    ++checks;
                }
                int q=s.next_dig();if(q<0)break;s.observed[q]=hidden[q];
            }
        }
        cout<<"Fixed real observation stream "<<checks<<" identical local joins, "<<hits<<" cache hits, "
           <<slow*1000<<" -> "<<fast*1000<<" ms\n";
    }
}
