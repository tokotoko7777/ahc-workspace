#pragma GCC optimize("O3")
#include <algorithm>
#include <array>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include "q1_suffix.hpp"

// Offline diagnostic/chooser only. It does not run a solver, generator, or scorer.
using namespace std;
namespace {
namespace q1=ahc056_q1;
constexpr string_view DIR="UDLRS";
void require(bool ok,const char* message) {
    if(!ok)throw runtime_error(message);
}
template<class T> T read(istream& in) {
    T item{};
    require(bool(in>>item),"malformed or incomplete file");
    return item;
}
void eof(istream& in){
    string extra;
    require(!(in>>extra),"extra input after parsed file");
}
bool fits(int x,int limit){return 0<=x&&x<limit;}

struct Grid {
    int n,T,X=0;
    vector<array<int,5>> adj;
    vector<int> goals,arrivals;
};
vector<int> distances(const Grid& g,int start){
    int n=g.n*g.n;
    vector<int> d(n,-1),pending;
    pending.reserve(n);
    pending.push_back(start); d[start]=0;
    for(size_t i=0;i<pending.size();++i){
        int p=pending[i];
        for(int v:g.adj[p])if(d[v]<0) {
            d[v]=d[p]+1;
            pending.push_back(v);
        }
    }
    return d;
}
Grid parse_grid(istream& in,bool artificial) {
    Grid g;
    g.n=read<int>(in);
    int K=read<int>(in);g.T=read<int>(in);
    require((artificial?2:10)<=g.n&&g.n<=20,"invalid grid size");
    int n=g.n,V=n*n;
    require((artificial?2:n)<=K&&K<=V&&g.T>=1,"invalid K/T");
    vector<string> right(n),down(n-1);
    auto read_walls=[&](vector<string>& rows,int width){
        for(auto& s:rows){
            s=read<string>(in);
            require(int(s.size())==width&&s.find_first_not_of("01")==string::npos,"invalid wall row");
        }
    };
    read_walls(right,n-1); read_walls(down,n);
    g.adj.resize(V);
    for(int i=0;i<n;++i)for(int j=0;j<n;++j){
        int p=i*n+j;
        g.adj[p]={i&&down[i-1][j]=='0'?p-n:p,
                  i+1<n&&down[i][j]=='0'?p+n:p,
                  j&&right[i][j-1]=='0'?p-1:p,
                  j+1<n&&right[i][j]=='0'?p+1:p,p};
    }
    vector<char> seen(V);
    for(int it=0;it<K;++it){
        int i=read<int>(in),j=read<int>(in);
        require(fits(i,n)&&fits(j,n),"goal outside board");
        int p=i*n+j;
        require(!seen[p],"repeated goal");
        seen[p]=1;g.goals.push_back(p);
    }
    eof(in);
    g.arrivals.push_back(0);
    for(int it=0;it+1<K;++it){
        auto d=distances(g,g.goals[it]);
        if(!it)require(find(d.begin(),d.end(),-1)==d.end(),"whole board must be connected");
        require(d[g.goals[it+1]]>0,"unreachable goal");
        g.X+=d[g.goals[it+1]];
        g.arrivals.push_back(g.X);
    }
    require(g.X<=g.T&&g.T<=2*g.X,"inconsistent T and X");
    return g;
}

struct OldRule {
    int paint,next,dir;
};
struct Old {
    int C,Q;
    vector<int> init;
    unordered_map<uint64_t,OldRule> table;
    uint64_t key(int colour,int state)const {return uint64_t(state)*uint64_t(C)+uint64_t(colour);}
};
Old parse_old(istream& in,const Grid& g) {
    Old o;
    o.C=read<int>(in);o.Q=read<int>(in);
    int M=read<int>(in),V=g.n*g.n,lim=V*V;
    require(o.C>=1&&o.C<=lim&&o.Q>=1&&o.Q<=lim&&M>=0&&M<=g.T,"invalid parent bounds");
    o.init.reserve(V);
    for(int i=0;i<V;++i){
        int c=read<int>(in);
        require(fits(c,o.C),"invalid parent initial colour");
        o.init.push_back(c);
    }
    o.table.reserve(M);
    for(int i=0;i<M;++i){
        int c=read<int>(in),q=read<int>(in),a=read<int>(in),s=read<int>(in);
        auto d=read<string>(in);
        auto v=d.size()==1?DIR.find(d[0]):string_view::npos;
        require(fits(c,o.C)&&fits(q,o.Q)&&fits(a,o.C)&&fits(s,o.Q)&&v!=string_view::npos,"invalid parent transition");
        require(o.table.emplace(o.key(c,q),OldRule{a,s,int(v)}).second,"duplicate parent key");
    }
    eof(in);
    return o;
}

struct FixedTrace {
    vector<int> pos;
    vector<q1::Symbol> command;
    vector<q1::Word> departure_words;
    int final_pos=-1;
};
FixedTrace shortest_old(const Grid& g,const Old& o){
    FixedTrace x;
    vector<int> board=o.init;
    int p=g.goals[0],state=0,goal=1;
    x.departure_words.resize(g.adj.size());
    x.pos.reserve(g.X);x.command.reserve(g.X);
    for(int t=0;t<g.X;++t){
        require(goal<int(g.goals.size()),"parent finished before shortest length");
        auto it=o.table.find(o.key(board[p],state));
        require(it!=o.table.end(),"parent undefined transition on shortest prefix");
        auto [paint,next,dir]=it->second;
        int v=g.adj[p][dir];
        require(v!=p,"parent is not an exact shortest moving solution");
        x.pos.push_back(p);
        x.command.push_back(q1::Symbol(dir));
        x.departure_words[p].push_back(q1::Symbol(dir));
        board[p]=paint;state=next;p=v;
        if(p==g.goals[goal]){
            require(t+1==g.arrivals[goal],"parent milestone not shortest");
            ++goal;
        }
    }
    require(goal==int(g.goals.size()),"parent does not reach all goals in X");
    x.final_pos=p;
    return x;
}
bool validate_candidate(const Grid& g,const FixedTrace& old,const q1::Program& x){
    const int V=g.n*g.n;
    if(x.colour_count<1||x.colour_count>V*V||int(x.initial.size())!=V||
       x.rules.size()!=size_t(x.colour_count)||int(x.rules.size())>g.T)return false;
    for(int c:x.initial)if(!fits(c,x.colour_count))return false;
    for(auto r:x.rules)if(!fits(r.colour_written,x.colour_count)||r.direction>=DIR.size())return false;
    int p=g.goals.front(),k=1;
    auto board=x.initial;
    for(int t=0;t<g.X;++t){
        if(k==int(g.goals.size())||p!=old.pos[t])return false;
        auto r=x.rules[board[p]];
        if(r.direction!=old.command[t])return false;
        board[p]=r.colour_written;
        p=g.adj[p][r.direction];
        if(p==g.goals[k]){
            if(t+1!=g.arrivals[k])return false;
            ++k;
        }
    }
    return p==old.final_pos&&k==int(g.goals.size());
}
string render(const Grid& g,const q1::Program& x){
    ostringstream s;
    s<<x.colour_count<<" 1 "<<x.rules.size()<<'\n';
    for(int i=0;i<g.n;++i){
        for(int j=0;j<g.n;++j){
            if(j)s<<' ';
            s<<x.initial[i*g.n+j];
        }
        s<<'\n';
    }
    for(int i=0;i<int(x.rules.size());++i)
        s<<i<<" 0 "<<x.rules[i].colour_written<<" 0 "<<DIR[x.rules[i].direction]<<'\n';
    return s.str();
}
void write_new_path(const char* filename,const string& bytes) {
    // C11 exclusive-create flag (GNU/Linux): never truncate the old file or any existing path.
    std::FILE* file=std::fopen(filename,"wbx");
    require(file!=nullptr,"refused output path (already exists or not writable)");
    const bool ok=std::fwrite(bytes.data(),1,bytes.size(),file)==bytes.size();
    const bool closed=std::fclose(file)==0;
    require(ok&&closed,"partial output file, not an accepted result");
}
}

int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    try{
        require(argc>=2,"usage: q1_endpoint --count|--choose input old.out [new-path] (or --fixture-count/--fixture-choose)");
        string_view mode=argv[1];
        bool artificial=(mode=="--fixture-count"||mode=="--fixture-choose");
        bool choose=(mode=="--choose"||mode=="--fixture-choose");
        require((choose||mode=="--count"||mode=="--fixture-count")&&argc==(choose?5:4),"argument count or mode");
        ifstream input(argv[2]), parent(argv[3],ios::binary);
        require(bool(input)&&bool(parent),"cannot read case or parent");
        Grid g=parse_grid(input,artificial);
        const string old_bytes((istreambuf_iterator<char>(parent)),istreambuf_iterator<char>());
        require(!parent.bad(),"failed while reading parent bytes");
        istringstream old_input(old_bytes);
        Old old=parse_old(old_input,g);
        auto trace=shortest_old(g,old);
        const int old_cost=old.C+old.Q;
        q1::Result r;
        string candidate_bytes,status="count_exact";
        bool adopted=false;
        try{
            r=q1::exact_endpoint(trace.departure_words,q1::Options{choose,old_cost-2});
            if(!r.exact_count)status="count_unknown";
            else if(choose&&r.minimum_colours+1>=old_cost)status="old_kept_non_improving";
            else if(choose){
                if(r.program&&r.program->colour_count+1<old_cost&&validate_candidate(g,trace,*r.program)){
                    candidate_bytes=render(g,*r.program);
                    adopted=true;
                    status="new_replayed_strict_improvement";
                }else status="old_kept_no_complete_valid_candidate";
            }
        }catch(const exception& e) {
            // Only this block follows a fully verified parent. An invalid parent is not a fallback.
            if(!r.exact_count)status=choose?"old_kept_endpoint_error":"count_error";
            else status=choose?"old_kept_candidate_error":"count_error";
            cerr<<e.what()<<'\n';
        }
        if(choose)write_new_path(argv[4],adopted?candidate_bytes:old_bytes);
        cout<<"{\"status\":\""<<status<<"\",\"exact_count\":"<<(r.exact_count?"true":"false")
            <<",\"old_C\":"<<old.C<<",\"old_Q\":"<<old.Q<<",\"old_C_plus_Q\":"<<old_cost
            <<",\"q1_min_C\":";
        if(r.exact_count)cout<<r.minimum_colours;else cout<<"null";
        cout<<",\"q1_min_C_plus_Q\":";
        if(r.exact_count)cout<<r.minimum_colours+1;else cout<<"null";
        cout<<",\"strictly_better\":";
        if(r.exact_count)cout<<(r.minimum_colours+1<old_cost?"true":"false");else cout<<"null";
        cout<<",\"emitted\":";
        if(!choose)cout<<"null";else cout<<(adopted?"\"q1\"":"\"old\"");
        cout<<",\"same_shortest_steps\":"<<g.X<<",\"nonempty_cells\":"<<r.work.nonempty_cells
            <<",\"flat_text_symbols\":"<<r.work.text_symbols<<",\"sa_rounds\":"<<r.work.suffix_doubling_rounds
            <<",\"in_word_lcp_char_checks\":"<<r.work.lcp_in_word_comparisons
            <<",\"distinct_local_suffixes\":"<<r.work.distinct_nonempty_suffixes
            <<",\"duplicate_local_suffixes\":"<<r.work.duplicate_nonempty_suffixes<<"}\n";
        return 0;
    }catch(const exception& e){
        cerr<<e.what()<<'\n';
        return 2;
    }
}
