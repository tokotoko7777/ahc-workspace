#define AHC072_UNIT_TEST
#include "candidate.cpp"
Problem readmap(const vector<string>& f,int k=4){
    istringstream in(to_string(f.size())+" "+to_string(k)+"\n"+[&](){
         string b;for(auto a:f)b+=a+'\n';return b;
    }());
    auto* old=cin.rdbuf(in.rdbuf());
    Problem p;p.read();cin.rdbuf(old);return p;
}
void brute_add(vector<int>& a,vector<int>& b,int k,int h1,int h2){
    for(int i=int(a.size())-1;i>=k;--i)b.push_back(a[i]);
    a.resize(k);
    if(h1)while(!a.empty()&&a.back()==h1)a.pop_back();
    if(h2)while(!b.empty()&&b.back()==h2)b.pop_back();
}
uint32_t word(const vector<int>& a){uint32_t p=0;for(int q=int(a.size())-1;q>=0;--q)p=(p<<4)|a[q];return p;}
int main(){
    mt19937 z(72177);
    int inverses=0;
    for(int t=0;t<200000;++t){
       int a=1+z()%8,b=z()%8,k=z()%a;
       if(a+b-k>8)b=8-a+k;
       vector<int> va(a),vb(b);
       for(auto& x:va)x=1+z()%12;
       for(auto& x:vb)x=1+z()%12;
       int h1=z()%13,h2=z()%13;
       auto [x,y]=Problem::flip_move(word(va),word(vb),k,h1,h2);
       const auto orig=pair{word(va),word(vb)};
       const bool stable=(va.empty()||va.back()!=h1)&&(vb.empty()||vb.back()!=h2);
       brute_add(va,vb,k,h1,h2);
       if(stable){
          int ra=k-va.size(),rb=b+a-k-vb.size();
          if(a>0){
             auto v=Problem::predecessor(x,y,1+z()%(k+1),h1,h2,ra,rb,a-k);
             assert(v&&*v==orig);++inverses;
          }
       }
       assert(x==word(va)&&y==word(vb));
    }
    {
       vector<string> f(12,string(12,'.'));
       f[5][5]='A';f[5][8]='B';f[0][0]='C';f[11][0]='D';
       f[5][2]=f[5][3]='a';f[5][4]=f[5][6]='b';
       auto p=readmap(f);
       auto after=p.g0;for(int i:{62,63,64,66})after[i]=-1;
       auto x=p.staged_order({62,63,64},{66},p.g0,0,1,100,Clock::time_point::max());
       assert(!x.ops.empty()&&p.boundary_ok(p.g0,after,x.ops));
       assert(x.split==1);
       int first=-1,last=-1;
       for(int i=0;i<int(x.ops.size());++i){
          if(x.ops[i].p==65)first=i;
          if(x.ops[i].p==66&&x.ops[i].k==0)last=i;
       }
       assert(first>=0&&last>first);
       cout<<"staged fixture "<<x.ops.size()<<" moves; first split "<<first<<", later pickup "<<last<<'\n';
    }
    int found=0,success=0,look=0;
    for(int t=0;t<420;++t){
       vector<string> f(12,string(12,'.'));
       vector<int> coord(144);iota(coord.begin(),coord.end(),0);shuffle(coord.begin(),coord.end(),z);
       int cnt=4;for(int q=0;q<4;++q)f[coord[q]/12][coord[q]%12]='A'+q;
       int n=3+z()%9;
       vector<int> a,b;
       for(int i=0;i<n;++i){
          int q=coord[cnt++];int c=(i==0||i==1||i==2)?(i!=0):z()%2;
          f[q/12][q%12]='a'+c;(c?b:a).push_back(q);
       }
       for(int i=0;i<12;++i){int q=coord[cnt++];f[q/12][q%12]=i%2==0?'#':'c';}
       auto p=readmap(f);
       if(p.d0[0][a[0]]<0||p.d0[1][b[0]]<0||!all_of(b.begin(),b.end(),[&](int u){return p.d0[1][u]>=0&&p.d0[0][u]>=0;})
          ||!all_of(a.begin(),a.end(),[&](int u){return p.d0[0][u]>=0&&p.d0[1][u]>=0;}))continue;
       if(a.size()+1>8||b.size()>8)continue;
       auto goal=p.g0;for(int u:a)goal[u]=-1;for(int u:b)goal[u]=-1;
       for(int it=0;it<6;++it){
          shuffle(a.begin(),a.end(),z);shuffle(b.begin(),b.end(),z);
          auto prefix=a;prefix.insert(prefix.begin(),b[0]);
          Problem::Route tail(b.begin()+1,b.end());
          auto v=p.staged_order(prefix,tail,p.g0,0,1,10000,Clock::time_point::max());
          if(!v.ops.empty()){assert(p.boundary_ok(p.g0,goal,v.ops));++found;}
          ++look;
       }
       if(t>=80)continue;
       bool connected=true;
       for(int u=0;u<p.s;++u)if(p.g0[u]>=0&&p.d0[p.g0[u]][u]<0)connected=false;
       if(!connected)continue;
       auto start=p.greedy_itinerary(Clock::time_point::max());Stats s;
       if(t<32){
          auto b0=p.patch_retime(start,Clock::time_point::max(),s,45);
          Sheet empty;empty.fill(-1);
          assert(p.boundary_ok(p.g0,empty,b0)&&b0.size()<=start.size());
          ++success;
       }
       else{
          auto b0=p.support_timetable(start,Clock::time_point::max(),s,9132,60,1);
          Sheet empty;empty.fill(-1);
          assert(p.boundary_ok(p.g0,empty,b0)&&b0.size()<=start.size());
          ++success;
       }
    }
    cout<<"inverse restored stable source/destination "<<inverses<<" times\n";
    cout<<"packed moves matched vector referee 200000; staged legal exits "<<found<<'/'<<look<<"; rejoined full runs "<<success<<'\n';
}
