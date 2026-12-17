#include <bits/stdc++.h>
#define AHC063_TEST
#include "incumbent.cpp"
#include "reverse3.inc"
using namespace std;
static string read_ops(const string& file){
    ifstream f(file);assert(f);
    string out;
    for(char c;f>>c;){
        const auto x=string_view("UDLR").find(c);assert(x<4);out.push_back(char(x));
    }
    return out;
}
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);assert(argc>=3);
    Problem p;assert(p.read());
    const auto original=read_ops(argv[1]);const string arm=argv[2];
    const long long work=argc>=4?atoll(argv[3]):24000;
    reverse3_63::Limit lim{0,work,Clock::time_point::max(),true};
    const int each=argc>=5?atoi(argv[4]):24;
    const auto start=Clock::now();
    int mode=0;
    if(arm=="stable")mode=1;
    if(arm=="neck")mode=2;
    if(arm=="both")mode=3;
    if(arm=="look")mode=7;
    if(arm=="late")mode=15;
    if(arm=="long_win")mode=8;
    if(arm=="long_neck")mode=10;
    if(arm=="long_nostable")mode=14;
    if(arm=="long_nolook")mode=11;
    if(arm=="long_plainlook")mode=12;
    auto a=reverse3_63::solve(p,original,true,lim,each,13,17,15,2,mode);
    const auto s=a.c;
    const string& out=arm=="shadow"?original:a.op;
    const int cost=reverse3_63::truth(p,out);
    assert(cost==a.cost||arm=="shadow");
    for(unsigned d:out)cout<<Problem::letters[d]<<'\n';
    cerr<<"old "<<reverse3_63::truth(p,original)<<" new "<<cost<<" proposed "<<a.cost
        <<" beforeE "<<a.E0<<" afterE "<<a.E1<<" beforeMissing "<<a.M0<<" afterMissing "<<a.M1
        <<" windows "<<s.windows<<" chosen "<<s.chosen<<" targets "<<s.targets<<" cuts "<<s.emptyCuts
        <<" restored "<<s.restored<<" exactFood "<<s.oldFoodExact<<" localFix "<<s.cutGain
        <<" terminal "<<s.terminal<<" anchors "<<s.anchors<<" rejoin "<<s.rejoined
        <<" sameNeck "<<s.sameNeck<<" sameBody "<<s.sameBody<<" suffixOK "<<s.suffixValid
        <<" suffixFail "<<s.suffixFailed<<" suffixSteps "<<s.suffixSteps<<" improvements "<<s.improvements
        <<" allDrop "<<s.drop<<" allCutTurns "<<s.cutTurns<<" allPickupTurns "<<s.receiveTurns
        <<" allReturnTurns "<<s.returnTurns<<" chosenStep "<<a.step<<" chosenCut "<<a.cut
        <<" chosenPick "<<a.pickup<<" chosenHome "<<a.home<<" chosenAnchor "<<a.anchor
        <<" transient "<<s.onlyTransient<<" durable "<<s.positiveSurvival
        <<" survives "<<s.liveAfter<<" lostLength "<<s.lostLength<<" keptErrors "<<s.keptErrors
        <<" neckDiff "<<s.neckDiff<<" foodDiff "<<s.foodDiff<<" cutDiff "<<s.cutDiff
        <<" neutralSuffix "<<s.neutralResult<<" otherDiff "<<s.trueDiff<<" terminalNeck "<<s.forecastNeck
        <<" terminalFood "<<s.forecastFood<<" terminalCut "<<s.forecastCut<<" terminalOther "<<s.forecastOther
        <<" returnWork "<<s.returnWork<<" returnLeaf "<<s.returnLeaf
        <<" forecastReject "<<s.forecastReject<<" nodes "<<lim.work<<" us "<<chrono::duration_cast<chrono::microseconds>(Clock::now()-start).count()<<'\n';
}
