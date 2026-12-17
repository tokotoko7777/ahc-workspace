from pathlib import Path
s=Path('gaps.cpp').read_text()
def edit(old,new):
 global s
 assert s.count(old)==1,old;s=s.replace(old,new)
edit('inline constexpr int volume=35;', 'inline int volume=35;')
edit('    std::unique_ptr<Moments> tail;', '    if(mode==11)hinge::volume=48;\n    std::unique_ptr<Moments> tail;')
edit('if(mode==1||(mode>=4&&mode<=6))', 'if(mode==1||(mode>=4&&mode<=6)||mode==10||mode==12||mode==13)')
edit('            scale.queries-=bank;', '            if(mode==12||mode==13)bank+=(scale.queries-bank)/5;\n            scale.queries-=bank;')
edit('if(mode>=7&&hinge::exact)','if((mode>=7&&mode<=10||mode==13)&&hinge::exact)')
edit('updater.prepare(*model,ordered,double(n)/d,mode)','updater.prepare(*model,ordered,double(n)/d,mode>=10?8:mode)')
Path('mixed.cpp').write_text(s)
