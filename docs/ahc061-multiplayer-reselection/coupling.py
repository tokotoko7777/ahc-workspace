from pathlib import Path
import sys
h=Path(__file__).resolve().parent
s=(h/'v2.cpp').read_text()
def sub(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b)
sub('    long long root_samples=0,','''    std::array<double,100> direct{};
    long long root_samples=0,''')
sub('        if(rival_mode&&M>2)after=root_value(root_for_value,probs,turn);','''        if(rival_mode&&M>2){
            after=root_value(root_for_value,probs,turn);
            direct=after.mean;
        }''')
sub('            const auto c=scenario(rng,horizon);','''            auto c=scenario(rng,horizon);
            if(M>2&&eps_mode==3&&sample%2)for(int p=1;p<M;p++)c.noise[p]=.10;''')
sub('            auto after_first=initial_belief;', '''            const bool adjust=M>2&&policy_mode>=7&&policy_mode<=9;
            OtherFrame reference;
            double base=0;
            if(adjust){
                reference=requests(init,first);
                base=utility(reference.base,lead(reference.base));
            }
            if(M>2&&eps_mode==4)for(int p=1;p<M;p++)c.noise[p]=.10;
            if(M>2&&eps_mode==5)for(int p=1;p<M;p++)c.noise[p]*=.5;
            auto after_first=initial_belief;''')
sub('                double integral=0;', '''                const double noise=adjust ? direct[actions[0]]-scale*(utility(b.score,lead(b.score))-base) : 0.;
                double integral=0;''')
sub('                if(do_cv){', '''                if(adjust)r+=(horizon==1?1.:(policy_mode==8?.45:.87))*noise;
                if(do_cv){''')
sub('                if(policy_mode==6&&M>2)blending=.15;', '''                if((policy_mode==6||policy_mode==9||policy_mode==10)&&M>2)blending=.15;
                if(M>2&&horizon==1&&adjust)blending=0.;''')
sub('            if(M>2&&policy_mode>=5){','            if(M>2&&(policy_mode==5||policy_mode==6)){')
Path(sys.argv[1]).write_text(s)
