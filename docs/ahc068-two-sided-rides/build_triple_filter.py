from pathlib import Path
import sys
src,out=map(Path,sys.argv[1:3]); s=src.read_text()
old='''        Small inverse{};
        Hash start=0;
        for(int i=0;i<V;++i){
            inverse[wanted[i]]=i;
            if(wanted[i]!=i)start^=term(i,i)^term(i,wanted[i]);
        }
        for(int r=r0;r<r1;++r)'''
new='''        Small inverse{};
        Hash start=0;
        unsigned mask[2]{};
        for(int i=0;i<V;++i){
            const int to=wanted[i];
            inverse[to]=i;
            if(to==i)continue;
            start^=term(i,i)^term(i,to);
            if(int x=abs(i%N-to%N))mask[0]|=1u<<x;
            if(int y=abs(i/N-to/N))mask[1]|=1u<<y;
        }
        unsigned shifts[2]{};
        if(mask[0]&&mask[1]){
            if(__builtin_popcount(mask[0])!=1||__builtin_popcount(mask[1])!=1)return false;
            // One horizontal and one vertical; each nonzero projection
            // preserves that operation's exact scalar shift.
            shifts[0]=mask[0];shifts[1]=mask[1];
        }else if(mask[0]||mask[1]){
            int axis=mask[1]!=0;
            // Both operations parallel. Every affected displacement must
            // be s, t, s+t, or abs(s-t); never rely on the hash for pruning.
            for(int s=1;s<=N/2;++s)for(int t=1;t<=N/2;++t){
                unsigned possible=(1u<<s)|(1u<<t)|(1u<<(s+t))|(1u<<abs(s-t));
                if(!(mask[axis]&~possible)){shifts[axis]|=1u<<s;break;}
            }
        }
        if(!shifts[0]&&!shifts[1])return false;
        for(int r=r0;r<r1;++r)'''
assert s.count(old)==1;s=s.replace(old,new)
x='''            if((axis=='H'?w:h)&1)continue;
            Op first{axis,r,c,h,w};'''
y='''            const int d=(axis=='V'),len=d?h:w;
            if((len&1)||!(shifts[d]&(1u<<(len/2))))continue;
            Op first{axis,r,c,h,w};'''
assert s.count(x)==1
out.write_text(s.replace(x,y))
