// Build with g++ -std=c++23 bridge_test.cpp -o bridge_test
#define AHC013_SELFTEST
#include "bridge.cpp"
#include <queue>
#include <set>
#include <stdexcept>
void require(bool ok,const char* what){if(!ok)throw runtime_error(what);}
int explicit_score(const vector<string>& in,int n,int budget,const Solution& solution){
    vector<int> color(n*n);
    for(int r=0;r<n;++r)for(int c=0;c<n;++c)color[r*n+c]=in[r][c]-'0';
    require(int(solution.moves.size()+solution.plan.links.size())<=budget,"budget");
    for(auto m:solution.moves){
        int a=m.from,b=m.to;
        require(a>=0&&a<n*n&&b>=0&&b<n*n,"move range");
        require(abs(a/n-b/n)+abs(a%n-b%n)==1&&color[a]&&!color[b],"move legality");
        swap(color[a],color[b]);
    }
    vector<vector<int>> e(n*n);
    vector<bool> cable(n*n,false);
    set<pair<int,int>> all;
    for(auto t:solution.plan.links){
        int a=min(t.from,t.to),b=max(t.from,t.to);
        require(a>=0&&b<n*n&&a<b&&(a/n==b/n||a%n==b%n),"wire range/direction");
        require(color[a]&&color[b]&&all.insert({a,b}).second,"wire endpoints");
        int step=a/n==b/n?1:n;
        for(int p=a+step;p<b;p+=step){
            require(!color[p]&&!cable[p],"wire interior");
            cable[p]=true;
        }
        e[a].push_back(b);e[b].push_back(a);
    }
    int score=0;
    vector<bool> seen(n*n);
    for(int a=0;a<n*n;++a)if(color[a]&&!seen[a]){
        vector<int> part{a};seen[a]=true;
        for(size_t i=0;i<part.size();++i){
            for(int b:e[part[i]])if(!seen[b]){seen[b]=true;part.push_back(b);}
        }
        for(size_t i=0;i<part.size();++i)for(size_t j=i+1;j<part.size();++j)
            score+=color[part[i]]==color[part[j]]?1:-1;
    }
    return max(score,0);
}
Solution forest(const vector<Step>& links,int score){return Solution{{},Plan{score,links}};}
int main(){
    {
        // Need to move two blockers. With two units of slack the 4-point bridge is impossible;
        // with three it is legal. Each endpoint component already has one cable.
        vector<string> v(7,string(7,'0'));
        v[1][0]=v[3][0]=v[3][6]=v[5][6]='1';
        v[3][3]=v[3][4]='2';
        Board b=make_board(v,2);const auto s=forest({{7,21},{27,41}},2);
        budget=4;
        Repair tight(b,s);Stats t;
        for(int i=0;i<machine_count;++i)tight.component[i]=tight.uf.root(i);
        Trial candidate;
        tight.aligned(candidate,2,93,t);
        require(candidate.kind!=2&&t.unaffordable>0,"two blockers must cost three");
        budget=5;
        Repair r(b,s);
        for(int i=0;i<machine_count;++i)r.component[i]=r.uf.root(i);
        candidate=Trial{};r.aligned(candidate,2,93,t);
        require(candidate.kind==2&&candidate.cost==3&&candidate.gain==4,"two-blocker bridge");
        r.apply(candidate);
        require(explicit_score(v,n,budget,r.sol)==6,"two-blocker replay");
    }
    {
        // Moving a singleton into a junction merges two 2-PC groups: (1*2)+(3*2)=8.
        vector<string> v(8,string(8,'0'));
        v[0][3]=v[0][4]=v[3][0]=v[4][0]=v[4][4]='1';
        Board b=make_board(v,2);
        budget=9;
        Repair r(b,forest({{3,4},{24,32}},2));
        Stats s;
        Trial t=r.choose(2,9,s);
        require(t.kind==3&&t.links==2&&t.gain==8&&t.walks>0&&t.walks<=3,"two-way junction");
        r.apply(t);require(explicit_score(v,n,budget,r.sol)==10,"junction replay");
    }
    {
        // (3,4) will be inside a cable, but it is available during the move phase.
        // A three-step walk crosses it then ends at (5,4), creating two valid wires.
        vector<string> v(8,string(8,'0'));
        v[3][0]=v[3][7]='2';
        v[5][1]=v[6][1]=v[5][6]=v[6][6]=v[2][4]='1';
        Board b=make_board(v,2);budget=8;
        Repair r(b,forest({{24,31},{41,49},{46,54}},3));
        require(r.cables.at(28)&&!r.cables.at(44),"crossing is transit, not final occupancy");
        Trial t;
        t.kind=3;t.gain=8;t.cost=5;t.walks=3;t.links=2;
        t.walk[0]=20;t.walk[1]=28;t.walk[2]=36;t.walk[3]=44;
        t.wire[0]={44,41};t.wire[1]={44,46};
        r.apply(t);
        require(explicit_score(v,n,budget,r.sol)==11,"wire is built after moves");
    }
    FastMT fast(20913451u);
    mt19937 standard(20913451u);
    for(int i=0;i<100000;++i)require(fast()==standard(),"MT19937 stream");
    FastMT rng(107125);
    for(int test=0;test<1500;++test){
        uint32_t a[1000],b[1000];
        int count=rng()%1001;
        for(int i=0;i<count;++i){
            uint32_t x=rng();
            a[i]=b[i]=test%4==0?x%17u:test%4==1?uint32_t(i):test%4==2?uint32_t(count-i):x;
        }
        sort_code(a,count);sort(b,b+count);
        require(equal(a,a+count,b),"sort code exact");
    }
    int moves_tested=0,clears=0,junctions=0;
    for(int test=0;test<540;++test){
        int side=5+rng()%10, colors=2+rng()%4, density=20+rng()%65;
        vector<string> v(side,string(side,'0'));
        for(auto& r:v)for(char& c:r)if(int(rng()%100)<density)c='1'+rng()%colors;
        Board b=make_board(v,colors);
        if(machine_count<=0)continue;
        int limit=budget - int(rng()%min(10,budget));
        Solution seed{{},b.plan(limit,4)};
        require(explicit_score(v,side,budget,seed)==seed.plan.score,"initial exact planner");
        Repair repair(b,seed);
        for(int iter=0;iter<30&&repair.remaining;++iter){
            Stats stats;
            Trial t=repair.choose(test%3,rng(),stats);
            if(t.kind<0)break;
            // Verify one update, including all prior wires after all moves have been replayed.
            int previous=repair.sol.plan.score;
            repair.apply(t);
            int actual=explicit_score(v,side,budget,repair.sol);
            require(actual-previous==t.gain&&actual==repair.sol.plan.score,"exact margin");
            ++moves_tested;clears+=(t.kind==1||t.kind==2);junctions+=(t.kind==3);
        }
    }
    cout<<"540 inputs, "<<moves_tested<<" independently replayed replacements, "
        <<clears<<" clear-blocker and "<<junctions<<" junctions; three fixtures; "
        <<"100000 RNG steps and 1500 sorts matched\n";
}

