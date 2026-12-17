from pathlib import Path
import sys
h=Path(__file__).resolve().parent
s=(h/'v1.cpp').read_text()
def sub(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b)
sub('    int own(const Compact& b,','''    // Future policy receives publicly implied move distributions, never the
    // actual random result from this turn. The base value here is only a proxy;
    // the full rollout log-utility continues to use the actual max after play.
    int contest(const Compact& b,const std::array<Greedy,8>& foe,int turn)const{
        const Mask reach=(connected(b,0)|grow(connected(b,0)))&all;
        Mask mask=reach&(~b.occupied|bit(b.piece[0]));
        int l=1,l2=0;
        for(int p=2;p<M;p++){
            if(b.score[p]>b.score[l])l2=b.score[l],l=p;
            else l2=std::max(l2,b.score[p]);
        }
        const int top=b.score[l];
        const double ratio=std::clamp(double(b.score[0])/top,.5,2.5);
        const double future=double(T-turn-1)/T;
        const bool use_geo=policy_mode==2||policy_mode==3;
        const bool use_max=policy_mode!=2;
        const bool eliminate=policy_mode==4;
        const double local=eliminate?.92:.57;
        double best=-1;int choice=b.piece[0];
        for(;mask;){
            const int a=pull(mask),o=b.owner[a],lv=b.level[a],v=V[a];
            const Mask z=bit(a);
            double safe=1,once=0,single=0;
            const bool fort=o==0&&lv<U;
            const int bank=(o==l?std::min(v,top-l2):0);
            double pressure=0;
            for(int p=1;p<M;++p)if(foe[p].legal_mask&z){
                const double hit=(foe[p].mask&z?foe[p].chosen:0)+foe[p].random;
                const int push=lv>1?0:std::max(0,b.score[p]+v-top);
                double delta=o==p?0.:o==0?v+ratio*push:
                    ratio*(push>0?push:-bank);
                single=single*(1-hit)+safe*hit*delta;
                once=once*(1-hit)+safe*hit;
                safe*=1-hit;
                pressure+=hit;
            }
            double val;
            const double harm=o==8?0:(.40+.6*double(b.score[o])/top);
            if(o==8)val=1.0+future*(.45+.16*(U-1));
            else if(o==0)val=(fort?1.:0.)+once*1.22;
            else if(lv==1)val=1.0+(.75+.22*future)*harm;
            else val=(.75+.4*future)*harm;
            val*=v*(o==0?1.:safe);
            if(use_max){
                const double now=single+(fort?v:0)+
                    (o==0?0.:safe*((lv<=1?v:0)+ratio*bank));
                val+=local*(now-val);
            }
            // Piece protection means a successful capture can be reinforced
            // next turn without being attacked. Search where the real future
            // reinforcement options are rather than indiscriminately rewarding
            // all empty expansion.
            if(use_geo&&future>.05){
                const bool convert=o!=0&&lv<=1;
                if(convert){
                    val+=safe*future*v*(U>1?.37:.11);
                    if(U>1)val+=safe*future*std::min(1.,pressure)*.25*v;
                }else if(o!=0&&lv==2)val+=safe*future*.55*v;
                if(fort)val+=future*std::min(1.,pressure)*.50*v;
            }
            if(o!=0&&lv<=1&&future>.10){
                int maxv=0,sum=0;
                for(Mask border=grow(z)&~reach&all;border;){
                    int i=pull(border);
                    if(b.owner[i]==8||b.level[i]==1){
                        maxv=std::max(maxv,V[i]);sum+=V[i];
                    }
                }
                val+=safe*future*(use_geo?.46*maxv+.10*sum:.24*maxv+.07*sum);
            }
            if(val>best)best=val,choice=a;
        }
        return choice;
    }
    int own(const Compact& b,''')
sub('        Mask conn=connected(b,0);','''        if(M>2&&policy_mode>=1&&policy_mode<=4)return contest(b,foe,turn);
        Mask conn=connected(b,0);''')
sub('#endif\n            if(value>best) best=value,pick=a;', '''#endif\n            if(M>2&&policy_mode>=5){
                if(capture){
                    const auto reach=legal(root_for_value,0)|root_for_value.occupied;
                    int first=0,next=0;
                    for(Mask q=grow(bit(a))&~reach&all;q;){
                        int j=pull(q);
                        const int v=V[j]*((root_for_value.level[j]<=1)?2:1);
                        if(v>first)next=first,first=v;
                        else if(v>next)next=v;
                    }
                    value+=remaining*safe*(.35*first+.12*next);
                    if(U>=2)value+=remaining*safe*.36*V[a];
                }
                if(o>0&&level==2)value+=remaining*safe*.6*V[a];
            }
            if(value>best) best=value,pick=a;''')
sub('                val[j]=sum[j]/used[j]+ranks[j].first*blending;', '''                if(policy_mode==6&&M>2)blending=.15;
                val[j]=sum[j]/used[j]+ranks[j].first*blending;''')
sub('        const Mask reach=(connected(b,0)|grow(connected(b,0)))&all;', '''        const Mask conn=connected(b,0);
        const Mask reach=(conn|grow(conn))&all;''')
Path(sys.argv[1]).write_text(s)
