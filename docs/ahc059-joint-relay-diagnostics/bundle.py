from pathlib import Path
p=Path(__file__).parent
s=(p/"incumbent.cpp").read_text()
s=s.replace("accepts[5]{}","accepts[6]{}")
s=s.replace("    SMALL void step(int stage){",(p/"twist.part").read_text()+"\n    SMALL void step(int stage){")
s=s.replace("        if(stage>=8&&k<2)exchange(u);","""        if(stage>=12&&k==(stage>=13?5:6))twist(u,stage);
        else if(stage>=8&&k<2)exchange(u);""")
s=s.replace("struct Event{int x,id;bool put;};","struct Event{int x,id;bool put;int card=-1;};")
s=s.replace("a[i]={x,tag[x],false};","a[i]={x,tag[x],false,x};")
s=s.replace("if(!a[i].put&&a[i].id==tag[a[i].x])at[a[i].x]=i;","if(!a[i].put&&a[i].id<C/2)at[a[i].card]=i;")
s=s.replace("int id=C/2+count;","int id=C/2+tag[p];")
s=s.replace("void add(int p,Choice t){","void add(int p,Choice t,bool timed=false){")
s=s.replace("assert(t.saving>=0&&g<=h&&h<k-1&&cls[h]!=tag[p]+1&&last[x]<=h&&cls[h]==cls[g]);", "assert((timed||t.saving>=0)&&g<=h&&h<k-1&&cls[h]!=tag[p]+1&&(timed||last[x]<=h)&&cls[h]==cls[g]);")
s=s.replace("a[g+1]={p,id,false};a[h+2]={x,id,true};","a[g+1]={p,id,false,p};a[h+2]={x,id,true,p};")
marker="#ifndef DIFFERENTIAL\nint main"
assert marker in s
s=s.replace(marker,(p/"station.part").read_text()+"\n"+(p/"repair.part").read_text()+"\n"+(p/"timed.part").read_text()+"\n"+(p/"timed_repair.part").read_text()+"\n"+(p/"global.part").read_text()+"\n"+(p/"two_carry.part").read_text()+"\n"+(p/"event_twist.part").read_text()+"\n"+(p/"repair_twist.part").read_text()+"\n"+marker)
s=s.replace("    int stage=11,deadline=1550000,fixed=0;","""#ifndef REPAIR_BUDGET
#define REPAIR_BUDGET 1720
#endif
#ifndef REPAIR_MODE
#define REPAIR_MODE 3
#endif
#ifndef REPAIR_RESERVE
#define REPAIR_RESERVE 55
#endif
    int stage=11,deadline=REPAIR_BUDGET*1000,fixed=0;
    int mode=REPAIR_MODE,reserve=REPAIR_RESERVE;""")
s=s.replace("    if(argc>4)seed=std::strtoul(argv[4],nullptr,10);","""    if(argc>4)seed=std::strtoul(argv[4],nullptr,10);
    if(argc>5)mode=std::atoi(argv[5]);
    if(argc>6)reserve=std::atoi(argv[6]);""")
s=s.replace("    if(!read_input())return 0;","""    int end=deadline;
    if(mode)deadline-=reserve*1000;
    if(!read_input())return 0;""")
s=s.replace("    int stop=micros();relay.emit();", """    station::Measure metrics;
    greedy::Meta global;
    carry::Stats convoy;
    rotate_tape::Stats rotated;
    repair_twist::Metrics rescue;
    int prior_repair=relay.cost();
    if(mode){
        Rng after{seed^2153617011u};
        int start=micros();
        if(mode>=12){
            repair_twist::optimize(relay,p,end,after,rescue);
            path=objective(p.a);
        }else if(mode>=9){
            rotate_tape::optimize(relay,p,end,after,rotated,mode-8);
            path=objective(p.a);
        }else if(mode>=7){
            if(mode==8)greedy::maximize(relay,p,start+(end-start)/2,after,global);
            carry::optimize(relay,path,end,after,convoy);
        }else if(mode>=5){
            const int cut=mode==6?end:std::min(end,start+(end-start)/2);
            greedy::maximize(relay,p,cut,after,global);
            if(mode==5&&micros()<end)repair::evaluate(relay,path,end,after,metrics,3);
        }else if(mode==4){
            repair::evaluate(relay,path,end,after,metrics,2);
            timed::optimize(relay,path,end,after,metrics);
        }else repair::evaluate(relay,path,end,after,metrics,mode);
        metrics.spent=micros()-start;
    }
    int stop=micros();relay.emit();""")
s=s.replace('<<"samples="<<samples', '<<"samples="<<samples')
s=s.replace('<<" reused="<<relay.reuses', '''<<" twists="<<walk.accepts[5]<<" before_repair="<<prior_repair<<" station_gain="<<metrics.gain
      <<" station_pairs="<<metrics.test<<" joint_accepts="<<metrics.pair<<" solo_accepts="<<metrics.single
      <<" repair_proposal="<<metrics.repair_test<<" repair_legal="<<metrics.repair_legal<<" repair_accept="<<metrics.repair_accept
      <<" rescue_trials="<<rescue.tested<<" rescue_accept="<<rescue.accepted<<" rescue_gain="<<rescue.gain
      <<" rescue_shape="<<rescue.shape<<" rescue_slot="<<rescue.slot<<" rescue_stack="<<rescue.stack<<" rescued="<<rescue.repairs
      <<" tape_gain="<<rotated.gain<<" tape_tries="<<rotated.offers<<" tape_invalid="<<rotated.invalid
      <<" tape_accept="<<rotated.accepts<<" tape_relay="<<rotated.relay_span<<" carry_tests="<<convoy.tested<<" carry_accepted="<<convoy.accepted<<" carry_gain="<<convoy.change<<" transforms="<<convoy.transforms
      <<" max_gain="<<global.gain<<" global_tries="<<global.tries<<" global_count="<<global.count<<" global_uses="<<global.applied<<" global_best="<<global.score
      <<" beam_evals="<<metrics.opt<<" repair_two="<<metrics.repair_two<<" repair_gain="<<metrics.repair_gain<<" repair_us="<<metrics.spent
      <<" reused="<<relay.reuses''')
(p/"research_core.cpp").write_text(s)
