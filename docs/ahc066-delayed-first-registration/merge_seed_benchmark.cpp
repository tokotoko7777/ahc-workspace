
#define main hidden_submission
#include "candidate.cpp"
#undef main
using Choice=array<pair<C,int>,4>;
Choice original(const World& w,const Nav& a,int k){
    const int16_t *d=w.carry_dist.data()+k*w.V;
    Choice z;const int b=4*(1+w.m+k);
    for(int h=0;h<4;++h){
       z[h]={BIG,-1};auto row=a.back(b+h);
       for(int u=0;u<w.V;++u){
          C s=code(d[u]+a.len+4,d[u]+a.len+2)+conv(row[a.g[u][3]]);
          if(s<z[h].first)z[h]={s,u};
       }
    }
    return z;
}
Choice merged(const World& w,const Nav& a,int k,int& image){
    const int16_t *d=w.carry_dist.data()+k*w.V;
    int16_t root[1600];
    uint16_t sites[1600];
    fill_n(root,w.V,int16_t(-1));int n=0;
    for(int u=0;u<w.V;++u){
       int v=a.g[u][3],old=root[v];
       if(old<0){sites[n++]=v;root[v]=u;}
       else if(d[u]<d[old])root[v]=u;
    }
    Choice z;z.fill({BIG,-1});const int b=4*(1+w.m+k);
    const U* row[4];for(int j=0;j<4;++j)row[j]=a.back(b+j);
    for(int i=0;i<n;++i){
       const int v=sites[i],u=root[v],j=d[u];
       C c=code(j+a.len+4,j+a.len+2);
       for(int h=0;h<4;++h)z[h]=min(z[h],pair{c+conv(row[h][v]),u});
    }
    image=n;
    return z;
}
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    string input((istreambuf_iterator<char>(cin)),{});
    if(input.empty())return 2;
    istringstream fi(input),li(input);
    World w;w.read(fi);legacy::Robot r;r.read(li);
    auto dict=choices(w,r.plain(true).commands);
    vector<unique_ptr<Nav>> navs;
    for(int i:{0,1,2,3,4,5,8,10,15,20,25,35})if(i<int(dict.size()))
       navs.push_back(make_unique<Nav>(w,dict[i]));
    long long variants=0,images=0,join=0;
    for(const auto& p:navs){
       for(int i=0;i<w.m;++i){
          int image;
          assert(original(w,*p,i)==merged(w,*p,i,image));++variants;
          images+=image;join+=w.V;
       }
    }
    vector<double> t[2];
    uint64_t chk[2]={};
    for(int r=0;r<6;++r)for(int j=0;j<2;++j){
       const int k=j^(r&1);
       auto start=Clock::now();
       for(int it=0;it<3;++it)for(const auto& p:navs)for(int i=0;i<w.m;++i){
          int image;
          auto z=k?merged(w,*p,i,image):original(w,*p,i);
          for(auto [c,v]:z)chk[k]+=c+v;
       }
       t[k].push_back(chrono::duration<double,milli>(Clock::now()-start).count());
    }
    assert(chk[0]==chk[1]);
    for(auto& v:t)sort(v.begin(),v.end());
    cout<<variants<<','<<images<<','<<join<<','<<(t[0][2]+t[0][3])/2<<','<<(t[1][2]+t[1][3])/2<<','<<chk[0]<<'\n';
}

