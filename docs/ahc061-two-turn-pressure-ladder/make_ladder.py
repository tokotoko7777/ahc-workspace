from pathlib import Path
p=Path('prior/ahc061-rival-gate-20261217/ahc061-multiplayer-reselection/candidate.cpp')
s=p.read_text()
s=s.replace('#define CHOICE 1','#define CHOICE 0',1)
s='#ifndef BRIDGE\n#define BRIDGE 1\n#endif\n'+s
b=Path('ladder.inc').read_text().replace('        bool has=false;\n','')
b=b.replace('                if(!built[p]){\n                    frames[p].has=(legal(b,p)&z)!=0;\n                } else frames[p].has=(legal(b,p)&z)!=0;\n                if(!frames[p].has)continue;','                if(!(legal_masks[p]&z))continue;')
b=b.replace('        std::array<bool,8> built{};','        std::array<bool,8> built{};\n        std::array<Mask,8> legal_masks{};\n        for(int p=1;p<M;++p)legal_masks[p]=legal(b,p);')
anchor='    int choose(int turn,[[maybe_unused]] std::chrono::steady_clock::time_point deadline) {'
assert s.count(anchor)==1
s=s.replace(anchor,b+anchor,1)
anchor='        if(mode>0)return ledger(ranked,probs,turn,deadline);'
assert s.count(anchor)==1
s=s.replace(anchor,'''        if(mode>0){
            int offered=-1;
            if constexpr(BRIDGE>0)offered=bridge_promote(root_for_value,probs,ranked,turn,deadline);
            const int a=ledger(ranked,probs,turn,deadline);
            if(offered>=0&&a==offered)++bridge_picked;
            return a;
        }''',1)
anchor='    if(trace)std::cerr<<"Reselect "'
assert s.count(anchor)==1
s=s.replace(anchor,'''    if(trace)std::cerr<<"Bridge "<<p.bridge_checked<<' '<<p.bridge_offered<<' '<<p.bridge_picked<<' '<<p.bridge_checksum<<'\\n';
'''+anchor,1)
Path('candidate.cpp').write_text(s)
