put('struct Scale {',include('window')+'\nstruct Scale {')
put('        if(arm=="ep18")ep.period=18;', '''        if(arm=="ep18")ep.period=18;
        if(arm=="pure")hinge::window=-1;
        if(arm=="cap")hinge::window=1;
        if(arm=="capPure")hinge::window=2;
        if(arm=="tilt")hinge::window=3;
        if(arm=="tiltPure")hinge::window=4;
        if(arm=="capep"||arm=="tiltep"||arm=="epPure"){
            hinge::window=arm=="capep"?1:arm=="tiltep"?3:-1;
            ep.period=18;ep.noise=.0005;
        }''')
put('''            const double mg=m[a]-m[c],sg=sqrt(gv);''','''            const double mg=m[a]-m[c],sg=sqrt(gv);
            hinge::Window window;
            if(hinge::window>0)window.init(mg,sg);''')
put('''                double v=cost?gain/cost:1.e6+gain;''','''                if(hinge::window>0&&cost)
                    gain=window.price(gain,mt,mc,tv,cv,gv,gxt,prior,s,t,hinge::window);
                double v=cost?gain/cost:1.e6+gain;''')
put('''                p.value=.75*v+.25*p.value;''','''                if(hinge::window==-1||hinge::window==2||hinge::window==4)p.value=v;
                else p.value=.75*v+.25*p.value;''')
