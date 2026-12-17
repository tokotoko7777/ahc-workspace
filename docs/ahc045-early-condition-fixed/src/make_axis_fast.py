#!/usr/bin/env python3
"""Buffer reuse / endpoint incidence bits only; keep order and RNG unchanged."""
from pathlib import Path
r=Path(__file__).resolve().parent.parent
a=r/'library';f=r/'fastlibrary';f.mkdir(exist_ok=True)
p=a/'integer-distance-axis-domain.hpp'
s=p.read_text().replace('    bool empty() const', '    void reset(int L,int R){lo_=L;hi_=R;forbidden_.clear();}\n    bool empty() const')
s=s.replace('    std::vector<std::pair<int,int>> ranges(){\n        std::vector<std::pair<int,int>> ans;\n        if(empty())return ans;',
            '    void ranges_into(std::vector<std::pair<int,int>>& ans){\n        ans.clear();\n        if(empty())return;')
s=s.replace('        return ans;\n    }\n};','''    }
    std::vector<std::pair<int,int>> ranges(){
        std::vector<std::pair<int,int>> ans;ranges_into(ans);return ans;
    }
};''')
(f/p.name).write_text(s)
p=a/'conditional-ordinal-coordinate.hpp'
s=p.read_text().replace('    std::vector<std::vector<int>> incidence_,incident_edges_;',
                        '    // Each incidence stores ordinal index and a two-bit mask of endpoints within v.\n    std::vector<std::vector<int>> incidence_,incident_edges_;')
s=s.replace('''            incidence_[a.a].push_back(g);incidence_[a.b].push_back(g);
            if(b.a!=a.a && b.a!=a.b)incidence_[b.a].push_back(g);
            if(b.b!=a.a && b.b!=a.b)incidence_[b.b].push_back(g);''','''            incidence_[a.a].push_back((g<<2)|1|(int(b.a==a.a||b.b==a.a)<<1));
            incidence_[a.b].push_back((g<<2)|1|(int(b.a==a.b||b.b==a.b)<<1));
            if(b.a!=a.a && b.a!=a.b)incidence_[b.a].push_back((g<<2)|2);
            if(b.b!=a.a && b.b!=a.b)incidence_[b.b].push_back((g<<2)|2);''')
s=s.replace('        for(int k=0;k<moves;++k){', '''        Domain superset(0,-1);
        std::vector<std::pair<int,int>> ranges;
        for(int k=0;k<moves;++k){''')
s=s.replace('            Domain superset(L,R);','            superset.reset(L,R);')
s=s.replace('            auto at=[&](int e){const auto a=edges_[e];return a.a==v||a.b==v;};\n','')
s=s.replace('const auto [a,b,t]=comparisons_[k2];','const auto [a,b,t]=comparisons_[k2>>2];')
s=s.replace('const bool a_v=at(a),b_v=at(b);','const bool a_v=k2&1,b_v=k2&2;')
s=s.replace('            auto ranges=superset.ranges();','            superset.ranges_into(ranges);')
s=s.replace('auto [a,b,t]=comparisons_[j2];','auto [a,b,t]=comparisons_[j2>>2];')
s=s.replace('(at(b)?proposed[b]:d[b])+t-(at(a)?proposed[a]:d[a])','((j2&2)?proposed[b]:d[b])+t-((j2&1)?proposed[a]:d[a])')
assert 'at(a)' not in s and 'at(b)' not in s and 'comparisons_[k2];' not in s
(f/p.name).write_text(s)
s=(r/'src/early-condition-study.cpp').read_text().replace('"../library/conditional-ordinal-coordinate.hpp"','"../fastlibrary/conditional-ordinal-coordinate.hpp"')
(r/'src/early-condition-fast.cpp').write_text(s)
s=(r/'src/study-compare.cpp').read_text().replace('"../library/conditional-ordinal-coordinate.hpp"','"../fastlibrary/conditional-ordinal-coordinate.hpp"')
(r/'src/study-compare-fast.cpp').write_text(s)
