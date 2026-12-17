enum class QPhase { Setup, Three, Four, Accounts, Render, OldCert, NewCert, Output };
using QClock=std::chrono::steady_clock;
struct StopClock { QPhase phase; };
inline const char* phase_name(QPhase p){
    switch(p){
        case QPhase::Setup:return "setup";
        case QPhase::Three:return "search3";
        case QPhase::Four:return "search4";
        case QPhase::Accounts:return "accounts";
        case QPhase::Render:return "physical-render";
        case QPhase::OldCert:return "old-score-proof";
        case QPhase::NewCert:return "new-score-proof";
        case QPhase::Output:return "output-commit";
    }
    return "invalid";
}
struct TimeGate {
    QClock::time_point stop;
    bool live=true;
    QPhase phase=QPhase::Setup;
    std::optional<QPhase> synthetic;
    int synthetic_after=0;
    U64 polls=0,hits=0;
    void poll(){
        ++polls;
        if(synthetic && *synthetic==phase && ++hits>=static_cast<U64>(std::max(1,synthetic_after)))
            throw StopClock{phase};
        if(live&&QClock::now()>=stop)throw StopClock{phase};
    }
    void enter(QPhase p){phase=p;poll();}
};
