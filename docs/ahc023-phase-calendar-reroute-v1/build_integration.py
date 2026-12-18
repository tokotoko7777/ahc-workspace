from pathlib import Path
import hashlib
import sys
src=Path('src/incumbent.cpp').read_text()
assert hashlib.sha256(src.encode()).hexdigest()=='68181d48bad6aeff93d14e5730572c6f5cd7c19d60cdd595bae8b20dbe748ef9'
season=Path(sys.argv[1] if len(sys.argv)>1 else 'src/season_projection.cpp')
out=Path(sys.argv[2] if len(sys.argv)>2 else 'src/integration.cpp')
b=season.read_text()
b=b[b.index('using namespace std;'):b.index('int main(int argc,char** argv)')]
b=b.replace('<<" area="<<s.score','<<" season_area="<<s.score')
def replace(x,y):
    global src
    assert src.count(x)==1,x
    src=src.replace(x,y)
replace('namespace gate_lns {','namespace season23 {\n'+b+'\n} // namespace season23\n\nnamespace gate_lns {')
replace('const vector<vector<int>>& adj,vector<Task>& ans,Clock::time_point stop){',
        '''const vector<vector<int>>& adj,vector<Task>& ans,Clock::time_point stop,
                   const vector<Task>& challenger, bool fastTree){''')
replace('while(!mutableCells.empty()&&(A23_FX_TREE?passes<A23_FX_TREE:Clock::now()<treeStop))',
        'while(!fastTree&&!mutableCells.empty()&&(A23_FX_TREE?passes<A23_FX_TREE:Clock::now()<treeStop))')
replace('    auto candidate=plan.tasks();\n    plan.diag.raw=plan.total();', '''    auto candidate=plan.tasks();
    plan.diag.raw=plan.total();
    if(!challenger.empty()){
        int score=0;
        for(auto q:challenger)score+=crop[q.crop].end-crop[q.crop].start+1;
        const bool use=score>plan.diag.raw && exact_valid(root,t,crop,adj,challenger);
        cerr<<"tree_original="<<plan.diag.raw<<" challenger_at_tail="<<score<<" took_challenger="<<use<<' ';
        if(use){candidate=challenger;plan.diag.raw=score;}
    }''')
replace('int main() {', 'int main(int argc,char**argv) {\n    int arm=argc>1?std::stoi(argv[1]):0;\n    if(arm<0||arm>5)return 2;')
replace('    gate_lns::Diagnostic diag;\n    if constexpr(AHC023_GATE_POLICY!=0)\n        diag=gate_lns::improve(root,t,crops,parent,children,order,adj,result,stop);', '''    std::vector<Task> challenger;
    bool fastTree=false;
    if(arm!=0 && n>=2 && t>=2){
        using namespace std::chrono;
        season23::Grid g;
        g.t=t;g.h=h;g.w=w;g.n=n;g.r=root;
        for(int v=0;v<n;++v)g.adj[v]=adj[v];
        for(auto [s,d]:crops)g.crops.push_back({s,d});
        auto remain=duration_cast<milliseconds>(stop-gate_lns::Clock::now()).count()-GRAPH_MS-20;
        const int budget=std::max<int>(0,std::min<long>(remain,(arm<=2?180:arm==4?670:1400)));
        if(budget>=30){
            season23::Search alt(g);
            const int solmode=(arm==5?2:1);
            auto a=alt.run(budget,solmode,false);
            for(auto [id,v,d]:a)challenger.push_back({id,v,d});
            if(arm==1&&!challenger.empty()&&gate_lns::exact_valid(root,t,crops,adj,challenger)){
                // Mode1 only uses its single saved tree. The initial
                // certificate matches the tree received by old Planner.
                result=challenger;
                const auto& tr=alt.s.tree[0];
                order=tr.order;
                for(int v=0;v<n;++v)parent[v]=tr.parent[v],children[v].clear();
                for(int v:order)if(v!=root)children[parent[v]].push_back(v);
            }
            if(arm<=2)challenger.clear();
            fastTree=(arm==3||arm==5);
        }
    }
    gate_lns::Diagnostic diag;
    if constexpr(AHC023_GATE_POLICY!=0)
        diag=gate_lns::improve(root,t,crops,parent,children,order,adj,result,stop,challenger,fastTree);''')
out.write_text(src)
print(season,hashlib.sha256(season.read_bytes()).hexdigest(),out,hashlib.sha256(out.read_bytes()).hexdigest())
