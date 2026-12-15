
#define AHC066_DELAY 2
#define main normal_submission
#include "candidate.cpp"
#undef main
C order_cost(const Nav& a,const vector<int>& ord,int mode){
    auto p=a.stops(ord);
    C u[4],n[4];
    for(int h=0;h<4;++h)u[h]=code(1,1)+(mode==0?code(a.len+2,a.len)+conv(a.back(p[0]+h)[a.root]):a.first_pickup(p[0]+h));
    for(int t=1;t<int(p.size());++t){
       for(int h=0;h<4;++h){
          n[h]=BIG;
          for(int g=0;g<4;++g)
              n[h]=min(n[h],u[g]+a.d(p[t-1]+g,p[t]+h)+code(1,1));
          if(mode==2&&t==1)n[h]=min(n[h],a.late_pickup(ord[0],h));
       }
       copy_n(n,4,u);
    }
    return *min_element(u,u+4);
}
vector<int> immediate_order(const Nav& a,uint32_t rng) {
    auto& w=a.w;
    vector<int> o;
    uint64_t avail=(1ULL<<w.m)-1;
    int here=a.root;
    while(avail){
       C lo=BIG;int save=-1,pose=-1;
       for(auto z=avail;z;z&=z-1){
          int k=countr_zero(z),p=4*(1+k),q=4*(1+w.m+k);
          for(int u=0;u<4;++u)for(int v=0;v<4;++v){
             const C c=conv(a.back(p+u)[here])+a.d(p+u,q+v);
             if(c<lo)lo=c,save=k,pose=q+v;
          }
       }
       o.push_back(save);avail^=1ULL<<save;here=w.idPose[pose];
    }
    C s=order_cost(a,o,0);
    for(int t=0;t<240;++t){
       int u=rn(rng)%w.m,v=rn(rng)%w.m;
       if(u==v)continue;
       if(u>v)swap(u,v);
       reverse(o.begin()+u,o.begin()+v+1);
       C as=order_cost(a,o,0);
       if(as<s)s=as;
       else reverse(o.begin()+u,o.begin()+v+1);
    }
    return o;
}
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    string input((istreambuf_iterator<char>(cin)),{});
    if(input.empty())return 2;
    istringstream a(input),b(input);
    World w;w.read(a);legacy::Robot old;old.read(b);
    auto dv=choices(w,old.plain(true).commands);
    vector<string> words;
    for(int i:{0,1,2,3,4,5,7,10,16,23,45,60})if(i<int(dv.size()))words.push_back(dv[i]);
    for(int i=0;i<(int)words.size();++i){
       Nav n(w,words[i]);auto o=immediate_order(n,68031129+i);
       C r[3];for(int j=0;j<3;++j)r[j]=order_cost(n,o,j);
       assert(r[2]<=r[1]&&r[1]<=r[0]&&r[2]==n.eval(o));
       cout<<words[i];
       for(C x:r)cout<<','<<(x>>EC)<<','<<(x&EXMASK);
       Sol q;n.eval(o,&q);
       cout<<','<<q.reg_site<<','<<q.pre_swaps<<'\n';
    }
}

