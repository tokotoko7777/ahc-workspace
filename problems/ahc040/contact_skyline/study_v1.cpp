#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#ifndef AHC040_MODE
#define AHC040_MODE 3
#endif
#ifndef AHC040_TRACE
#define AHC040_TRACE 0
#endif
using namespace std;
#include <cassert>
#include <utility>
#include <vector>

// Gaussian mean/covariance with independent measurement errors and scalar
// linear observations. Coefficients are sparse (index, weight) pairs.
class LinearGaussianUpdater {
  std::vector<double> mean_,cov_;
public:
  LinearGaussianUpdater(std::vector<double> mean,double initial_variance)
    :mean_(std::move(mean)),cov_(mean_.size()*mean_.size()){
    assert(initial_variance>0);
    for(std::size_t i=0;i<mean_.size();++i)cov_[i*mean_.size()+i]=initial_variance;
  }
  const std::vector<double>& mean()const{return mean_;}
  const std::vector<double>& covariance()const{return cov_;}
  void observe(const std::vector<std::pair<int,double>>& coefficients,
               double actual,double noise_variance){
    assert(noise_variance>0);
    const int n=int(mean_.size());
    std::vector<double> v(n);
    double estimate=0;
    for(auto [i,w]:coefficients){
      assert(0<=i&&i<n);
      estimate+=w*mean_[i];
      for(int j=0;j<n;++j)v[j]+=cov_[j*n+i]*w;
    }
    double den=noise_variance;
    for(auto [i,w]:coefficients)den+=w*v[i];
    assert(den>0);
    for(int i=0;i<n;++i){
      double scaled=v[i]/den;
      mean_[i]+=scaled*(actual-estimate);
      for(int j=0;j<n;++j)cov_[i*n+j]-=scaled*v[j];
    }
  }
};

namespace {
using Clock=chrono::steady_clock;
using Dim=array<int,2>;
struct Move {int rect,rot; char dir; int anchor;};
constexpr int ARMS=16, LIM=100, CAP=10000001;
constexpr int TIME_MS=2300;
using Dims=vector<Dim>;
int cap(double v){ return int(lround(clamp(v,10000.0,100000.0))); }

vector<Move> old_shelf(const Dims& raw,int sigma,int turn){
    mt19937 noise(402040+turn),rng(401001+turn);
    const int amp=turn%5==0?0:sigma*(2+turn%4)/4;
    auto dims=raw;
    double total=0;
    for(auto& p:dims){
        for(int& v:p) v=clamp(v+(amp?int(noise()%(2*amp+1))-amp:0),10000,100000);
        total+=double(p[0])*p[1];
    }
    const int bound=int((.77+.035*(turn%17))*sqrt(total));
    const char direction=turn%4==1?'L':'U';
    int used=0,prev=-1;
    vector<Move> out;out.reserve(dims.size());
    for(int i=0;i<(int)dims.size();++i){
        auto [w,h]=dims[i];
        const int rot=int(w<h)^(int(rng()%100)<turn%6*7);
        if(used+dims[i][rot]>bound){used=0;prev=-1;}
        out.push_back({i,rot^(direction=='L'),direction,prev});
        used+=dims[i][rot];prev=i;
    }
    return out;
}

struct Paths {array<int,2> span{}; array<bitset<2*LIM>,2> expr{};};
// Width and height are sparse linear sums *conditional on this realization*.
// Strict interval overlap; ties between possible contacts use the first ID.
Paths paths(const Dims& dims,const vector<Move>& query){
    array<Dim,LIM> beg{},end{},pred{};
    array<int,LIM> rotation{},ids{};
    array<int,2> extremum={-1,-1};
    int count=0;
    Paths model;
    for(Move g:query){
        const int i=g.rect,axis=(g.dir=='L'),other=axis^1;
        const int fix=g.anchor;
        const int x=fix<0?0:end[fix][axis];
        const int z=x+dims[i][g.rot^axis];
        int y=0,hit=-1;
        for(int k=0;k<count;++k){
            const int j=ids[k];
            if(x<end[j][axis] && beg[j][axis]<z && y<end[j][other]){
                hit=j;y=end[j][other];
            }
        }
        beg[i][axis]=x;end[i][axis]=z;pred[i][axis]=fix;
        beg[i][other]=y;end[i][other]=y+dims[i][g.rot^other];pred[i][other]=hit;
        rotation[i]=g.rot;ids[count++]=i;
        for(int s=0;s<2;++s) if(end[i][s]>model.span[s]){
            model.span[s]=end[i][s];extremum[s]=i;
        }
    }
    for(int s=0;s<2;++s) for(int i=extremum[s];i>=0;i=pred[i][s])
        model.expr[s].set(2*i+(rotation[i]^s));
    return model;
}

struct Model {
    int n,sigma;
    vector<double> initial;
    LinearGaussianUpdater filter;
    array<vector<double>,ARMS> prior,posterior;
    mt19937 noise{4039192};
    normal_distribution<double> normal{};
    int count=0;
    static vector<double> make_mean(const Dims& dims){
        vector<double> out;out.reserve(2*dims.size());
        for(auto p:dims)for(int v:p)out.push_back(cap(v));
        return out;
    }
    Model(const Dims& dims,int sd):n(dims.size()*2),sigma(sd),initial(make_mean(dims)),
                                   filter(initial,double(sd)*sd){
        for(int k=0;k<ARMS;k+=2){
            prior[k]=prior[k+1]=initial;
            for(int j=0;j<n;j++){
                const double z=sigma*normal(noise);
                prior[k][j]+=z;prior[k+1][j]-=z;
            }
        }
        posterior=prior;
    }
    Dims dims(const vector<double>& vec)const{
        Dims out(n/2);
        for(int i=0;i<n/2;i++)out[i]={cap(vec[2*i]),cap(vec[2*i+1])};
        return out;
    }
    vector<Dims> worlds(int k,bool updated)const{
        const auto& pack=updated?posterior:prior;
        vector<Dims> result;
        result.reserve(5);
        result.emplace_back(dims(updated?filter.mean():initial));
        if(k<0)return result; // nominal ablation.
        for(int j=0;j<2;++j){
            int start=2*((k*3+j*3)%(ARMS/2));
            result.emplace_back(dims(pack[start]));
            result.emplace_back(dims(pack[start+1]));
        }
        return result;
    }
    // Evaluate the gate in a frozen set of mean + 16 prior worlds in both arms.
    array<bitset<2*LIM>,2> gate(const vector<Move>& query)const{
        auto answer=paths(dims(initial),query).expr;
        for(int k=0;k<ARMS;k++){
            const auto other=paths(dims(prior[k]),query).expr;
            for(int s=0;s<2;s++)if(answer[s]!=other[s])answer[s].reset();
            if(answer[0].none()&&answer[1].none())break;
        }
        return answer;
    }
    void observe(const bitset<2*LIM>& bits,int reply,int turn,int axis){
        vector<pair<int,double>> coeff;
        for(int j=0;j<n;j++)if(bits[j])coeff.emplace_back(j,1.);
        if(coeff.empty()||reply<=1||reply==1000000000)return;
        const auto& covariance=filter.covariance();
        vector<double> gain(n);
        double den=double(sigma)*sigma;
        for(auto [j,v]:coeff){
            for(int i=0;i<n;i++)gain[i]+=covariance[i*n+j];
        }
        for(auto [j,v]:coeff)den+=gain[j];
        for(double& v: gain)v/=den;
        // Condition the same Gaussian scenarios (including negative covariances)
        // by a simulated measurement y_k=a*z_k+e_k with fresh independent e_k.
        mt19937 rng(44971519+2*turn+axis);
        normal_distribution<double> measurement;
        for(int k=0;k<ARMS;k+=2){
            const double e=sigma*measurement(rng);
            for(int j=0;j<2;j++){
                auto& x=posterior[k+j];
                double residual=reply-(j?-e:e);
                for(auto [index,v]:coeff)residual-=x[index];
                for(int i=0;i<n;i++)x[i]+=gain[i]*residual;
            }
        }
        filter.observe(coeff,reply,double(sigma)*sigma);
        ++count;
    }
};

struct Range {int top; long long integral;};
struct Skyline {
    // [p[k].first,p[k+1].first) has height p[k].second. CAP sentinel.
    vector<pair<int,int>> p,buf;
    array<int,LIM> edge{};
    vector<int> ordered;
    int height=0;
    Skyline():p{{0,0},{CAP,0}},ordered{-1}{p.reserve(2*LIM+3);buf.reserve(2*LIM+3);ordered.reserve(LIM+1);}
    int x_of(int anchor)const{return anchor<0?0:edge[anchor];}
    void ranges(int width,array<Range,LIM+1>& out)const{
        const int m=p.size()-1;
        int li=0,ri=0,next=0,lo=0,hi=0;
        long long left=0,right=0;
        array<int,2*LIM+4> queue;
        for(int anchor:ordered){
            const int x=x_of(anchor),z=x+width;
            while(p[li+1].first<=x){left+=1LL*(p[li+1].first-p[li].first)*p[li].second; ++li;}
            while(p[ri+1].first<=z){right+=1LL*(p[ri+1].first-p[ri].first)*p[ri].second; ++ri;}
            while(next<m&&p[next].first<z){
                while(hi>lo&&p[queue[hi-1]].second<=p[next].second)--hi;
                queue[hi++]=next++;
            }
            while(lo<hi&&queue[lo]<li)++lo;
            const long long integral=right+1LL*(z-p[ri].first)*p[ri].second
                                     -left-1LL*(x-p[li].first)*p[li].second;
            out[anchor+1]={p[queue[lo]].second,integral};
        }
    }
    void append(int i,int x,int z,int top){
        // Insert one raised aligned interval; equal neighbours coalesce.
        buf.clear();
        auto add=[&](int a,int b){if(buf.empty()||buf.back().second!=b)buf.emplace_back(a,b);};
        int k=0;
        while(p[k].first<x){add(p[k].first,p[k].second);++k;}
        add(x,top);
        while(p[k+1].first<=z)++k;
        if(p[k].first>z)--k;
        add(z,p[k].second);
        for(++k;k<(int)p.size()-1;k++)add(p[k].first,p[k].second);
        buf.emplace_back(CAP,0);
        p.swap(buf);
        edge[i]=z;height=max(height,top);
        ordered.insert(upper_bound(ordered.begin(),ordered.end(),z,[&](int a,int b){return a<x_of(b);}),i);
    }
};

struct Search {vector<Move> plan; long long alternatives=0;};
Search pack(const vector<Dims>& worlds,int turn,double area){
    const int n=worlds.front().size(),S=worlds.size();
    const int width_limit=int((.85+.022*(turn%16))*sqrt(area));
    const double waste=(3+(turn/2)%6)/5.0;
    const int transpose=(turn%3==1);
    vector<Skyline> board(S);
    Search out;out.plan.reserve(n);
    using Costs=array<double,LIM+1>;
    array<array<array<Range,LIM+1>,2>,5> eval;
    for(int i=0;i<n;i++){
        array<Costs,2> costs{};
        for(int s=0;s<S;s++){
            const auto& dims=worlds[s];
            const auto& st=board[s];
            for(int r=0;r<2;r++){
                const int w=dims[i][r],h=dims[i][r^1];
                auto& a=eval[s][r];
                st.ranges(w,a);
                // Lost usable floor area under this rectangle, per unit width.
                for(int k=0;k<=i;k++){
                    const int x=st.x_of(k-1),y=a[k].top;
                    const double gap=double(1LL*y*w-a[k].integral)/w;
                    const double cost=y+h + 0.30*max(0,y+h-st.height) +
                                      waste*gap + 5.0*max(0,x+w-width_limit) + .035*x;
                    costs[r][k]+= (s==0&&S>1?2.:1.)*cost;
                }
            }
        }
        int pos=0,rot=0;
        double best=1e30;
        // Common, complete anchor/rotation proposal set for all geometry arms.
        for(int r=0;r<2;r++)for(int k=0;k<=i;k++){
            const double cost=costs[r][k];
            if(cost<best){best=cost;pos=k;rot=r;}
        }
        for(int s=0;s<S;s++){
            const int x=board[s].x_of(pos-1),w=worlds[s][i][rot],h=worlds[s][i][rot^1];
            board[s].append(i,x,x+w,eval[s][rot][pos].top+h);
        }
        out.plan.push_back({i,rot^transpose,transpose?'L':'U',pos-1});
        out.alternatives+=2*(i+1);
    }
    return out;
}
} // namespace

#ifndef AHC040_TEST
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    const auto end=Clock::now()+chrono::milliseconds(TIME_MS);
    int n,T,sigma;
    if(!(cin>>n>>T>>sigma))return 0;
    Dims dims(n);
    double area=0;
    for(auto& p:dims){cin>>p[0]>>p[1];area+=double(cap(p[0]))*cap(p[1]);}
    Model model(dims,sigma);
    const int prefix=min(24,max(4,T/4));
    int packed=0;
    long long trials=0;
    for(int t=0;t<T;t++){
        bool use=AHC040_MODE>0 && t>=prefix && t%3!=0 && Clock::now()<end;
        vector<Move> seq;
        if(use){
            const auto world=model.worlds(AHC040_MODE==1?-1:t,AHC040_MODE==3);
            auto q=pack(world,t,area);
            seq=move(q.plan);trials+=q.alternatives;packed++;
        }else seq=old_shelf(dims,sigma,t);
        cout<<seq.size()<<'\n';
        for(Move g:seq)cout<<g.rect<<' '<<g.rot<<' '<<g.dir<<' '<<g.anchor<<'\n';
        cout.flush();
        array<int,2> ans;
        if(!(cin>>ans[0]>>ans[1]))return 0;
        if(t<prefix&&AHC040_MODE>=2){
            auto gate=model.gate(seq);
            for(int s=0;s<2;s++) if(gate[s].any()&&ans[s]>1&&ans[s]<1000000000){
                if(AHC040_TRACE)cerr<<"equation "<<t<<' '<<s<<' '<<ans[s]<<' '<<gate[s]<<'\n';
                model.observe(gate[s],ans[s],t,s);
            }
        }
    }
    if(AHC040_TRACE){
        cerr<<"summary "<<prefix<<' '<<packed<<' '<<trials<<' '<<model.count<<'\n';
        cerr<<setprecision(14)<<"means";
        for(double x:model.filter.mean())cerr<<' '<<x;
        cerr<<'\n'<<"variances";
        auto& c=model.filter.covariance();
        for(int i=0;i<n*2;i++)cerr<<' '<<c[i*(n*2)+i];
        cerr<<'\n';
    }
}
#endif
