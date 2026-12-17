static Program load_program(const Problem& p,const string& path) {
    ifstream f(path);assert(f);
    Program x;int M;f>>x.C>>x.Q>>M;
    assert(x.C>0&&x.Q>0&&0<=M&&M<=p.t);
    x.initial.resize(p.adj.size());
    for(auto& c:x.initial)f>>c;
    x.rules.resize(M);
    for(auto& r:x.rules){
        char d;f>>r.c>>r.q>>r.a>>r.s>>d;assert(f);
        const size_t i=string_view("UDLRS").find(d);
        assert(i<5);r.d=int(i);
    }
    string tail;f>>tail;assert(!f);
    return x;
}
