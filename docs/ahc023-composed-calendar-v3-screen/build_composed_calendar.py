from pathlib import Path
import hashlib,subprocess,sys
s=Path('src/season_cell_joint.cpp').read_text()
header=Path('src/monotone_stock_scan.hpp').read_text().removeprefix('#pragma once\n')
connected=Path('src/season_connected_cache.cpp').read_text()
connected=connected[connected.index('struct ConnectedPhases{'):connected.index('int main(int argc,char** argv)')]
assert s.count('using namespace std;')==1
stand=s[:s.index('int main(int argc,char** argv)')]+connected+'\n'+s[s.index('int main(int argc,char** argv)'):]
stand=stand.replace('using namespace std;',header+'\nusing namespace std;',1)
def t(a,b):
 global stand
 assert stand.count(a)==1,a
 stand=stand.replace(a,b)
t('int stock[Q][Q]{},slot[Q][Q]{},value[Q]{};',
  'int stock[Q][Q]{},value[Q]{};\n    uint16_t slot[Q][Q]{};\n    monotone_stock::Scan<Q> prefix[Q];')
t('for(auto [s,d]:g.crops)++stock[d][s];',
  'for(auto [s,d]:g.crops)++stock[d][s];\n        for(int d=1;d<=g.t;++d)prefix[d].load(d,stock[d]);')
t('slot[d][p]+=delta;\n        assert(slot[d][p]>=0);',
  '''const int x=int(slot[d][p])+delta;
        assert(0<=x&&x<=g.n-1);
        slot[d][p]=x;''')
k=stand.index('    int endingValue(int d)const{');l=stand.index('    int refresh(){',k)
stand=stand[:k]+'''    int endingValue(int d)const{
        return prefix[d].value(d,stock[d],slot[d],g.n-1);
    }
'''+stand[l:]
o=Path('src/season_composed_calendar.cpp');o.write_text(stand)
r=Path('src/integration_composed_calendar.cpp')
subprocess.run([sys.executable,'-B','src/build_integration.py',o,r],check=True)
s=r.read_text()
# The integration builder copies from using-namespace onwards. The
# CPU support header must be expanded at file scope before season23.
def x(a,b):
 global s
 assert s.count(a)==1,a
 s=s.replace(a,b)
x('namespace season23 {',header+'\nnamespace season23 {')
x('const vector<Task>& challenger, bool fastTree){','const vector<Task>& challenger, bool fastTree,int graphMs){')
x('const auto treeStop=stop-chrono::milliseconds(GRAPH_MS);','const auto treeStop=stop-chrono::milliseconds(graphMs);')
x('const auto opt=stop-chrono::milliseconds(A23_ARM?A23_CHANGE:0);',
  'const auto opt=stop-chrono::milliseconds(A23_ARM?std::min(A23_CHANGE,graphMs*62/100):0);')
x('if(arm<0||arm>5)return 2;','if(arm<0||arm>8)return 2;')
x('''    std::vector<Task> challenger;
    bool fastTree=false;''','''    std::vector<Task> challenger;
    bool fastTree=false;
    const int graphMs=arm>=7?220:GRAPH_MS;''')
x('auto remain=duration_cast<milliseconds>(stop-gate_lns::Clock::now()).count()-GRAPH_MS-20;',
  'auto remain=duration_cast<milliseconds>(stop-gate_lns::Clock::now()).count()-graphMs-20;')
x('(arm<=2?180:arm==4?670:1400)', '(arm<=2?180:arm==4?670:arm>=7?1520:1400)')
x('''            const int solmode=(arm==5?2:1);
            auto a=alt.run(budget,solmode,false);''','''            const int solmode=(arm>=6?7:arm==5?2:1);
            const auto begin=gate_lns::Clock::now();
            const int warm=arm>=7?(budget-140)*3/5:budget;
            auto a=alt.run(warm,solmode,false);
            if(arm>=7){
                season23::ConnectedPhases state(alt.s,2);
                const int left=duration_cast<milliseconds>(begin+milliseconds(budget)-gate_lns::Clock::now()).count();
                if(left>4){
                    auto b=state.optimize(left,3,false);
                    if(arm==7)a.swap(b);
                }
            }''')
x('fastTree=(arm==3||arm==5);','fastTree=(arm==3||arm>=5);')
x('diag=gate_lns::improve(root,t,crops,parent,children,order,adj,result,stop,challenger,fastTree);',
  'diag=gate_lns::improve(root,t,crops,parent,children,order,adj,result,stop,challenger,fastTree,graphMs);')
r.write_text(s)
print(r,hashlib.sha256(r.read_bytes()).hexdigest())
