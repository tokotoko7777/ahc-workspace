from pathlib import Path
import sys
ROWS=r'''
struct RoomRemainder23 {
    int B;
    std::vector<int> left;
    std::vector<unsigned char> next;
    RoomRemainder23(int B,const std::vector<int>& stock,const std::vector<int>& demand)
        : B(B),left(B*B),next(B*B) {
        for(int d=2;d<B;++d){
            const int b=d*B;int pending=0;
            for(int s=1;s<d;++s){
                pending+=demand[b+s];
                const int n=stock[s*B+d],used=std::min(pending,n);
                pending-=used;left[b+s]=n-used;
            }
            int f=d;next[b+d]=d;
            for(int s=d-1;s>=1;--s){if(left[b+s])f=s;next[b+s]=f;}
        }
    }
    int peek(int d,int p) const {return next[d*B+p];}
    void insert(int d,int p){
        assert(1<=p&&p<d);
        const int b=d*B,s=peek(d,p);
        if(s==d)return;
        assert(left[b+s]>0);
        if(--left[b+s]==0){
            const unsigned char v=next[b+s+1];
            for(int k=s;k>=1&&next[b+k]==s;--k)next[b+k]=v;
        }
    }
    int gain(const Calendar23& C,const R23Plan& q) const {
        std::vector<int> jobs;
        jobs.reserve(q.jobs.size());
        for(auto j:q.jobs)jobs.push_back(C.e(j.type)*B+j.day);
        std::sort(jobs.begin(),jobs.end());
        int d=0,s=0,b=0,n=0,v=0;
        for(int j:jobs){
            const int e=j/B,p=j%B;
            if(e!=d){d=e;s=0;b=j-p;n=0;}
            if(s<p){s=next[j];n=left[b+s];}
            if(s>=d)continue;
            assert(n>0);
            v+=d-s+1;
            if(--n==0){s=next[b+s+1];n=left[b+s];}
        }
        return v;
    }
};
'''
def build(s):
    def only(src,dst):
        nonlocal s
        if s.count(src)!=1: raise ValueError('unexpected source: '+src[:85])
        s=s.replace(src,dst,1)
    tag='static std::vector<R23Slot> laneMarginal23('
    only(tag, ROWS+'\n'+tag)
    only('const Phases& up,const Phases& down,const std::vector<int>& draft,',
         'const Phases& up,const Phases& down,const RoomRemainder23& draft,')
    a=s.index('                int unused[101]',s.index(tag))
    b=s.index('                const int lower=',a)
    s=s[:a]+s[b:]
    only('const int take=unused[p];\n                    if(!take)continue;',
         'const int take=draft.peek(d,p);\n                    if(take>=d)continue;')
    only('auto expand=[&](Room23& R,const std::vector<int>* external){',
         'auto expand=[&](Room23& R,const RoomRemainder23* external){')
    only('std::vector<int> stock,draft;\n            if(external)draft=*external;else stock=available;',
         'std::vector<int> stock;\n            std::optional<RoomRemainder23> draft;\n'
         '            if(external)draft.emplace(*external);else stock=available;')
    only('if(external){int D=C.e(c.type);assert(1<=c.day&&c.day<D);++draft[D*C.B+c.day];}',
         'if(external)draft->insert(C.e(c.type),c.day);')
    only('hold,tasks[a],draft,available,price):','hold,tasks[a],*draft,available,price):')
    only('R.outside,tasks[v],draft,available,price):','R.outside,tasks[v],*draft,available,price):')
    a=s.index('    auto relative=[&](const std::vector<int>& outer')
    b=s.index('    int useConditional=',a)
    s=s[:a]+'    const RoomRemainder23 emptySpare(B,available,emptyDraft);\n'+s[b:]
    only('        auto extra=[&](const std::vector<int>& init){',
         '        const RoomRemainder23 outerSpare(B,available,outer);\n'
         '        auto extra=[&](const RoomRemainder23& init){')
    only('ranked.emplace_back(-relative(outer,R.plan[j]),j);',
         'ranked.emplace_back(-outerSpare.gain(C,R.plan[j]),j);')
    only('auto conditional=extra(outer);','auto conditional=extra(outerSpare);')
    only('auto independent=extra(emptyDraft);','auto independent=extra(emptySpare);')
    return s
if len(sys.argv)>1:
    p=Path(sys.argv[1]);print(build(p.read_text()),end='')
else:
    base=Path(__file__).resolve().parent
    for arm in ('room_pilot','timed_opt','timed_shadow'):
        p=base/('columns_fast_'+arm+'.cpp')
        with p.with_name('columns_cache_'+arm+'.cpp').open('x') as f:f.write(build(p.read_text()))
