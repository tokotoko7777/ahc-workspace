from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'incumbent.cpp').read_text()
diag=s.replace('certified_mst::Clock::now()+std::chrono::milliseconds(1710);',
               'certified_mst::Clock::now()+std::chrono::milliseconds(18000);')
a=s.index('void latent(')
g=s.index(') {\n    const auto began=',a)+3
depth=1
for end in range(g+1,len(s)):
    if s[end]=='{':depth+=1
    if s[end]=='}':
        depth-=1
        if depth==0:break
piece=s[a:end+1]
assert 'const int step_limit=panel?56:LATENT_STEPS;' in piece and piece.endswith('}')
piece=piece.replace('void latent(','void latent_long(',1).replace('const int step_limit=panel?56:LATENT_STEPS;',
                 'const int step_limit=panel?112:LATENT_STEPS;')
piece=piece.replace('const float eta=0.021f*(1.0f-0.71f*it/step_limit);',
                    'const float eta=0.021f*(1.0f-0.71f*std::min(it,56)/56.0f);')
(p/'study.cpp').write_text('#define AHC045_UNIT\n'+diag+'\n'+piece+'\n'+(p/'experiment-tail.inc').read_text())
