namespace j25query {
struct Arm {
    int a,c,prior,cost;
    double positive,negative,probPositive;
    double total() const{return positive+negative;}
};
struct Counters{
    int rounds=0,proposed=0,chosen=0,changed=0,interp=0,scored=0,branchflips=0;
    double value=0.;
} stat;
struct Info{int a=-1,c=-1;double gain=0.;};
}
