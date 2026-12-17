from pathlib import Path
p=Path(__file__).resolve().parent
base=p.parent.parent
source=(base/'solver.cpp').read_text()
source=source[:source.rfind('int main(){')]
source=source.replace('#define AHC054_DEADLINE_MS 1260','#define AHC054_DEADLINE_MS 1010')
source=source.replace('#define AHC054_ADD45 1','#define AHC054_ADD45 0')
source=source.replace('static vector<char> pick(Problem& p,Clock::time_point origin,Data& m){',
'''static vector<char> pick(Problem& p,Clock::time_point origin,Data& m,vector<char>* old_out,
    vector<vector<int>>* original_out,vector<vector<int>>* novel_out){''')
source=source.replace('    m.early=rep.simulations;m.seeded=trails.size();',
    '    m.early=rep.simulations;m.seeded=trails.size();\n    *old_out=old;')
source=source.replace('    m.extra=bonus.size();',
    '    m.extra=bonus.size();\n    *original_out=trails;\n    *novel_out=bonus;')

dual=(p.parent/'utility.cpp').read_text()
s=dual[dual.index('namespace dual54{'):dual.index('static vector<char> read_layout')]
s=s.replace('    void prepare(bool strata,Clock::time_point end){',
            '    bool prepare(bool strata,Clock::time_point end){')
s=s.replace('            assert(a>0&&b>0);','            if(a<=0||b<=0)return false;')
s=s.replace('    Result differences(', '    Result differences(')
needle='''        }
    }
    Result differences('''
assert needle in s
s=s.replace(needle,'''        }
        return true;
    }
    Result differences(''')
s=s.replace('    void evaluate(E& e,int count,Clock::time_point end){',
            '    bool evaluate(E& e,int count,Clock::time_point end){')
s=s.replace('            assert(v>0);e.values.push_back(v);++full_eval;',
            '            if(v<=0)return false;\n            e.values.push_back(v);++full_eval;')
needle='''                       1.0*b.dose/accumulate(zeta.begin(),zeta.begin()+count,0));
    }'''
assert needle in s;s=s.replace(needle,needle[:-5]+'        return true;\n    }')
s=s.replace('            auto& path=source[(i<23?i:7*i)%source.size()];',
            '            if(Clock::now()>=end)break;\n            auto& path=source[(i<23?i:7*i)%source.size()];')
(p/'solver.cpp').write_text(source+s+'}\n'+(p/'entry.inc').read_text())
