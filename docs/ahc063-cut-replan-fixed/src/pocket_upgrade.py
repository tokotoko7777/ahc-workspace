from pathlib import Path
s=Path('stage/pocket.cpp').read_text()
def rep(x,y):
 global s
 assert s.count(x)==1,(x,s.count(x))
 s=s.replace(x,y)
rep('    int64_t paths=0, waves=0;',
    '''    int64_t paths=0,waves=0,auditWaves=0;
    int sameArrivals=0,earlyArrivals=0,newArrivals=0,novelRoots=0,macroNative=0,novelUsed=0;''')
rep('    vector<F> past;',
    '''    vector<F> past;
    using Ledger=unordered_map<string,int>;
    string identity(const F& f) const {
        string s(1,char(f.k));
        s.reserve(1+2*f.k+p.n*p.n);
        for(int j=0;j<f.k;++j)s.push_back(char(f.at(j)));
        for(int j=0;j<f.k;++j)s.push_back(char(f.col[j]));
        for(int j=0;j<p.n*p.n;++j)s.push_back(char(f.food[j]));
        return s;
    }''')
rep('''    void continue_plain(const Seed& g,vector<Node> current,int type,int waveCap,int width) {''',
    '''    void continue_plain(const Seed& g,vector<Node> current,int type,int waveCap,int width,
            Ledger* record=nullptr,int bias=0) {''')
rep('''        vector<Node> next;
        for(int layer''','''        vector<Node> next;
        auto save_if=[&](const Node& b){
            if(!record){save(g,b,type);return;}
            string key=identity(b.f);
            auto [it,ok]=record->try_emplace(move(key),int(b.f.time));
            if(!ok)it->second=min(it->second,int(b.f.time));
        };
        for(int layer''')
rep('''                const Node& a=current[j];save(g,a,type);''',
    '''                const Node& a=current[j];save_if(a);''')
rep('''                const int rot=(layer+2*j)&3;''',
    '''                const int rot=(layer+2*j+bias)&3;''')
rep('''                    save(g,b,type);''','''                    save_if(b);''')
rep('''        st.waves+=eng.states-begin;
    }''',
    '''        if(record)st.auditWaves+=eng.states-begin;
        else st.waves+=eng.states-begin;
    }''')
rep('''        if(mode==0) {continue_plain(g,{start},0,4400,7);return;}''',
    '''        if(mode==0){continue_plain(g,{start},0,4400,7);return;}
        if(mode==3){continue_plain(g,{start},0,9000,12,nullptr,g.duration);return;}
        if(mode==4){
            Seed u=g;u.prefix=before.substr(0,g.when);
            Node b{past[g.when],{}};
            continue_plain(u,{b},0,9000,12,nullptr,g.duration);
            return;
        }
        Ledger normal;
        if(mode==5)continue_plain(g,{start},0,9000,12,&normal,g.duration);''')
rep('if(mode!=2)continue;','if(mode!=2&&mode!=5)continue;')
rep('''        stable_sort(arrivals.begin(),arrivals.end(),[&](const Node&a,const Node&b){return key(a)<key(b);});
        uint64_t previous=0;''',
    '''        stable_sort(arrivals.begin(),arrivals.end(),[&](const Node&a,const Node&b){return key(a)<key(b);});
        if(mode==5){
            bool novel=false;
            for(const Node&a:arrivals){
                const auto it=normal.find(identity(a.f));
                if(it==normal.end()){
                    novel=true;++st.newArrivals;st.macroNative+=a.inserted>0;
                }else if(it->second>a.f.time)++st.earlyArrivals;
                else ++st.sameArrivals;
            }
            st.novelRoots+=novel;
        }
        uint64_t previous=0;''')
rep('''            if(code==previous)continue;
            previous=code;
            if(expanded++==2)break;''',
    '''            if(code==previous)continue;
            previous=code;
            if(mode==5){
                const auto it=normal.find(identity(a.f));
                if(it!=normal.end()&&it->second<=a.f.time)continue;
            }
            if(expanded++==2)break;
            st.novelUsed+=mode==5;''')
rep('''    int mode=name=="plain"?0:name=="oriented"?1:name=="bridged"?2:-1;''',
    '''    int mode=name=="plain"?0:name=="oriented"?1:name=="bridged"?2:
        name=="cut_strong"?3:name=="uncut_strong"?4:name=="novel_bridge"?5:-1;''')
rep('''        <<" missingOld "<<a.baseMissing<<" missing "<<a.missing<<'\\n';''',
    '''        <<" missingOld "<<a.baseMissing<<" missing "<<a.missing
        <<" same "<<a.sameArrivals<<" quicker "<<a.earlyArrivals<<" absent "<<a.newArrivals
        <<" novelRoots "<<a.novelRoots<<" nativeNovel "<<a.macroNative<<" novelUsed "<<a.novelUsed
        <<" auditWaves "<<a.auditWaves<<'\\n';''')
Path('stage/pocket2.cpp').write_text(s)
p=Path('stage/pocket.py').read_text()
p=p.replace("'--no-vis',action='store_true')","'--no-vis',action='store_true')\nP.add_argument('--arms',nargs='+',default=['cut_strong','uncut_strong','novel_bridge'])\nP.add_argument('--binary',default='bin/pocket2')")
p=p.replace("arms=['plain','oriented','bridged']","arms=a.arms").replace("str(Path('bin/pocket')),base","a.binary,base")
Path('stage/pocket2.py').write_text(p)
