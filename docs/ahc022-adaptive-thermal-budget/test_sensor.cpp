#define AHC022_NO_MAIN
#include "candidate.cpp"
int main(){
 using cycle_rebuild::Posterior;
 using cycle_rebuild::Sensor;
 mt19937 rng(27022026);
 int tests=0,channel=0;
 double err=0,err_channel=0;
 for(int k=2;k<=6;++k)for(int t=0;t<40;++t){
   Posterior post(k);
   for(int i=0;i<k;++i)for(int j=0;j<k;++j)
      post.c[i][j]=i==j?0:double(rng()%101)/29.;
   post.dfs(0,0,0.);
   vector<pair<vector<int>,double>> weighted;
   vector<int> v(k);iota(v.begin(),v.end(),0);
   do{
     double tot=0;
     for(int i=0;i<k;++i)tot+=post.c[i][v[i]];
     weighted.push_back({v,exp(-tot)});
   }while(next_permutation(v.begin(),v.end()));
   double total=0;
   for(auto&[v,w]:weighted)total+=w;
   assert(abs(total-post.z)<1e-11);
   for(int it=0;it<8;++it){
     const int row=rng()%k,m=1+rng()%((1<<k)-2);
     double p=0;
     vector orig(k,vector<double>(k)),cond(k,vector<double>(k));
     for(auto&[v,w]:weighted){
       double weight=w/total;
       bool a=m>>v[row]&1;
       p+=weight*a;
       for(int i=0;i<k;++i){orig[i][v[i]]+=weight;cond[i][v[i]]+=weight*a;}
     }
     auto [q,sq]=post.stats(row,m);
     double want=0;
     for(int i=0;i<k;++i)for(int j=0;j<k;++j)
       want+=pow(cond[i][j]-p*orig[i][j],2);
     err=max(err,max(abs(p-q),abs(want-sq)));assert(err<1e-11);
     ++tests;
     if(it==0){
        const int s=1+rng()%900,delta=min(500,max(6,int(s*1.85)));
        Sensor sensor;sensor.build(s,delta);
        double direct=0,exact=0;
        for(int z=0;z<=1000;++z){
          double a=exp(rounded_clipped_normal_logmass(z,500-delta,s,0,1000)),
                 b=exp(rounded_clipped_normal_logmass(z,500+delta,s,0,1000));
          double div=(1-p)*a+p*b;
          if(div<1e-270)continue;
          exact+= (b-a)/div*(b-a)*sq;
          for(int i=0;i<k;++i)for(int j=0;j<k;++j){
            double prob=(orig[i][j]*a+cond[i][j]*(b-a))/div;
            direct+=pow(prob-orig[i][j],2)*div;
          }
        }
        assert(abs(exact-direct)<1e-11);
        if(direct>1e-9){
          double relative=abs(sensor.gain(p,sq)-direct)/direct;
          err_channel=max(err_channel,relative);assert(relative<0.0013);
        }
        ++channel;
     }
   }
 }
 cout<<"Posterior pair covariance tests "<<tests<<" maximum absolute discrepancy "<<err<<'\n';
 cout<<"Full posterior updates by enumerated observations "<<channel<<" max logit-interpolation relative discrepancy "<<err_channel<<'\n';
}
