#define AHC072_UNIT_TEST
#include "candidate.cpp"
vector<int> serialize(const Problem::Window& a){
    vector<int> k{a.gain,a.split,a.partial,int(a.put.size())};
    for(const auto& p:a.put){
       k.push_back(p.mixed);k.push_back(p.split);
       k.push_back(p.nodes.size());
       for(int v:p.nodes)k.push_back(v);
       k.push_back(p.ops.size());
       for(auto m:p.ops){k.push_back(m.p);k.push_back(m.k);k.push_back(m.d);k.push_back(m.z);}
    }
    return k;
}

int main(int argc,char**argv){
 ios::sync_with_stdio(false);cin.tie(nullptr);
 assert(argc==3);
 Problem p;p.read();
 vector<Move> file;
 {
    ifstream f(argv[1]);int i,j,k,l;char d;
    while(f>>i>>j>>k>>d>>l)
       file.push_back({short(i*p.n+j),uint8_t(k),uint8_t(string(dirs).find(d)),uint8_t(l)});
 }
 const int repeat=atoi(argv[2]);assert(!file.empty()&&repeat>0);
 auto old=p.dissect(file);
 vector<Problem::Unit> u;vector<Problem::Arcs> arcs;
 for(auto& x:old){arcs.push_back(p.footprint(x.moves));u.push_back({move(x.nodes),move(x.moves)});}
 vector<tuple<int,int,int>> win;
 for(int i=0;i<int(u.size());++i)for(int j=i+1;j<int(u.size())&&j<i+7;++j){
    if(p.g0[u[i].nodes.front()]==p.g0[u[j].nodes.front()])continue;
    int shared=(arcs[i]&arcs[j]).count();
    if(shared>0)win.emplace_back(-shared,i,j);
 }
 sort(win.begin(),win.end());
 if(win.size()>12)win.resize(12);
 for(auto [share,l,r]:win){
    auto a=p.g0;int old=0;
    for(int j=0;j<l;++j)for(int v:u[j].nodes)a[v]=-1;
    for(int j=l;j<=r;++j)old+=u[j].ops.size();
    int score[4]={},calls[4]={},valid[4]={},adopt[4]={},hits[4]={};long long t[4]={};
    vector<int> witness[4];
    for(int q=0;q<repeat;++q)for(int c=0;c<4;++c){
       int b=(c+q)%4;Stats s;
       auto tm=Clock::now();
       auto x=p.price_window(a,u,l,r,4,Clock::time_point::max(),s,true,b&1,b&2);
       t[b]+=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-tm).count();
       if(q){assert(witness[b]==serialize(x));continue;}
       score[b]=old-x.gain;calls[b]=s.mix_trials+s.stage_trials;valid[b]=s.mix_complete+s.stage_completions;
       adopt[b]=x.partial==2;hits[b]=s.bfs_hit;
       witness[b]=serialize(x);
    }
    assert(witness[0]==witness[1]&&witness[2]==witness[3]&&calls[0]==calls[1]&&valid[0]==valid[1]&&calls[2]==calls[3]&&valid[2]==valid[3]);
    cout<<l<<','<<r<<','<<-share<<','<<u[l].nodes.size()+u[r].nodes.size()<<','<<old;
    for(int b=0;b<4;++b)cout<<','<<score[b]<<','<<calls[b]<<','<<valid[b]<<','<<adopt[b]<<','<<hits[b]<<','<<t[b];
    cout<<'\n';
 }
}
