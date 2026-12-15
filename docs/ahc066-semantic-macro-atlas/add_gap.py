from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'candidate.cpp').read_text()
def edit(a,b):
    global s
    assert s.count(a)==1,(a[:110],s.count(a))
    s=s.replace(a,b)
edit('''int window_hill(int iterations''',(p/'gap_window.inc').read_text()+'''int window_hill(int iterations''')
edit('''       const C now=window_exact(order,begin,begin+len,&change);''','''       C now;
       if(AHC066_WINDOW>=3 && m>=8 && (AHC066_WINDOW==4||j%3==1)){
          const int x=random_window(seed)%(m-6),lo=x+4;
          const int tail=lo+random_window(seed)%(m-2-lo);
          const array<int,6> slots{x,x+1,x+2,tail,tail+1,tail+2};
          assert(slots.back()<m);
          now=gap_exact(order,slots,&change);
       }else now=window_exact(order,begin,begin+len,&change);''')
(p/'candidate.cpp').write_text(s)
