from pathlib import Path
p=Path(__file__).parent
s=(p/'wildcard.cpp').read_text()
s='''#ifndef PROBE_MODE
#define PROBE_MODE 1
#endif
#ifndef PROBE_DEPTH
#define PROBE_DEPTH 5
#endif
#ifndef PROBE_NODES
#define PROBE_NODES 28
#endif
#ifndef PROBE_FAN
#define PROBE_FAN 8
#endif
#ifndef PROBE_TIE
#define PROBE_TIE 3
#endif
'''+s
a='struct WildCompile {'
assert s.count(a)==1
s=s.replace(a,(p/'probe.part').read_text()+'\n'+a,1)
s=s.replace('int64_t attempts=0,entries=0,unobserved=0,reused=0,bound=0;',
            'int64_t attempts=0,entries=0,unobserved=0,reused=0,bound=0,checks=0,nodes=0,rescue=0;')
a='        int next=0;\n        for(int i=len-1;i>=0;--i){'
assert s.count(a)==1
s=s.replace(a,'''        ReuseProbe056 probe{p,a,map,by_signature,open,all_next,Q};
        int next=0;
        for(int i=len-1;i>=0;--i){''',1)
a='''                    for(int j=by_signature[f],count=0;j>=0&&count++<14;j=all_next[j]){
                        const auto& r=a.rules[j];
                        if(style==1&&r.a!=0)continue;
                        const int value=previous_quality(i,v,previous,r.q,r.c)*4-(r.a<0?0:1);
                        if(value>ms){id=j;ms=value;}
                    }'''
b='''                    array<pair<int,int>,PROBE_TIE> top;
                    top.fill({INT_MIN,-1});
                    for(int j=by_signature[f],count=0;j>=0&&count++<14;j=all_next[j]){
                        const auto& r=a.rules[j];
                        if(style==1&&r.a!=0)continue;
                        const int value=previous_quality(i,v,previous,r.q,r.c)*4-(r.a<0?0:1);
                        if(value>ms){id=j;ms=value;}
                        if constexpr(PROBE_MODE&1){
                            if(style!=1&&value>0){
                                pair<int,int> v{value,j};
                                for(auto& x:top)if(v.first>x.first)swap(x,v);
                            }
                        }
                    }
                    if constexpr(PROBE_MODE&1){
                        if(top.size()>1&&top[1].second>=0){
                            const int initial=id;
                            int high=INT_MIN;
                            for(auto [cheap,j]:top)if(j>=0){
                                const auto& r=a.rules[j];
                                int val=probe.fresh(i,r.q,r.c)*128+cheap;
                                if(val>high){id=j;high=val;}
                            }
                            rescue+=id!=initial;
                        }
                    }'''
assert a in s;s=s.replace(a,b)
a='''            auto visit_q=[&](int q){'''
b='''            array<pair<int,int>,PROBE_TIE> options;
            options.fill({INT_MIN,-1});
            auto visit_q=[&](int q){'''
assert a in s;s=s.replace(a,b)
a='''                if(value>ms||(value==ms&&q<opt)){ms=value;opt=q;}
            };
            if constexpr(WILD_FAST){'''
b='''                if(value>ms||(value==ms&&q<opt)){ms=value;opt=q;}
                if constexpr(PROBE_MODE&2){
                    if(style!=1&&value>0){
                        for(auto rank:options)if(rank.second==q)return;
                        pair<int,int> v{value,q};
                        for(auto& rank:options)if(make_pair(v.first,-v.second)>make_pair(rank.first,-rank.second))swap(rank,v);
                    }
                }
            };
            if constexpr(WILD_FAST){'''
assert a in s;s=s.replace(a,b)
a='''            int c=load[opt]++;
            id=a.rules.size();'''
b='''            if constexpr(PROBE_MODE&2){
                if(options.size()>1&&options[1].second>=0){
                    const int initial=opt;
                    int high=INT_MIN;
                    for(auto [cheap,q]:options)if(q>=0){
                        int val=probe.fresh(i,q,load[q])*9+cheap;
                        if(val>high){opt=q;high=val;}
                    }
                    rescue+=opt!=initial;
                }
            }
            int c=load[opt]++;
            id=a.rules.size();'''
assert a in s;s=s.replace(a,b)
a='''        a.C=max(1,*max_element(load.begin(),load.end()));'''
b='''        checks+=probe.tests;nodes+=probe.nodes;
        a.C=max(1,*max_element(load.begin(),load.end()));'''
assert s.count(a)==1;s=s.replace(a,b)
s=s.replace("<<w.unobserved<<' '<<w.reused<<' '<<w.bound<<'\\n';","<<w.unobserved<<' '<<w.reused<<' '<<w.bound<<' '<<w.checks<<' '<<w.nodes<<' '<<w.rescue<<'\\n';")
(p/'probe.cpp').write_text(s)
