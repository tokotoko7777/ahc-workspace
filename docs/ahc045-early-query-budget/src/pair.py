from pathlib import Path
def inject(base):
    def f(x,y):
        nonlocal base
        assert base.count(x)==1,x
        base=base.replace(x,y)
    f("    Panel prior()const{","    Panel conditioned;\n    Panel prior()const{")
    # Transfer ownership of the already-fitted panel; after all reads.
    f('''#ifdef AHC045_DIAGNOSTIC
        std::cerr<<"BOUNDARY "<<baseline_count<<' '<<coal<<' '<<launched<<' '<<warmed<<' '
                 <<panels''','''        conditioned=std::move(q);
#ifdef AHC045_DIAGNOSTIC
        std::cerr<<"BOUNDARY "<<baseline_count<<' '<<coal<<' '<<launched<<' '<<warmed<<' '
                 <<panels''')
    f('static void terminal_reuse_cuts(',(Path(__file__).resolve().parent/'pair.inc').read_text()+'\nstatic void terminal_reuse_cuts(')
    f('if constexpr(SWAP_MODE>=0)Boundary045(model,group,known,prior_costs).run();','''if constexpr(SWAP_MODE>=0){
        Boundary045 fitter(model,group,known,prior_costs);
        fitter.run();
        iq_reask::apply(model,group,known,fitter.conditioned,prior_costs);
    }''')
    return base
